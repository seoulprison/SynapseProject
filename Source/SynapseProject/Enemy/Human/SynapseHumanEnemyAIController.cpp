// 파일 역할: 인간 AI의 빙의/종료, 상태 전환과 반복 판단 실행 순서를 관리한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/SynapseHealthComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "TimerManager.h"
#include "Engine/World.h"

// 기능: 시야·청각 감지 컴포넌트를 구성하고 반복 판단의 기본 상태를 준비한다.
ASynapseHumanEnemyAIController::ASynapseHumanEnemyAIController()
{
	HumanPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("HumanPerception"));
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	SetPerceptionComponent(*HumanPerception);
	ConfigurePerception();
}

// 기능: 빙의한 몸의 체력·감지 이벤트를 등록하고 맵 정책과 판단 타이머를 시작한다.
void ASynapseHumanEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	StopBehaviour();
	HumanCharacter = Cast<ASynapseHumanEnemyCharacter>(InPawn);
	if (!HumanCharacter.IsValid())
	{
		return;
	}

	CurrentState = ESynapseHumanAIState::Patrol;
	bPersistentSuspicion = UGameplayStatics::GetCurrentLevelName(this, true) == TEXT("Lvl_HumanFight");
	if (bPersistentSuspicion)
	{
		// 플레이 가능한 HumanFight에서는 기존 BP 디버그 설정 대신 이 맵의 전투 정책을 적용한다.
		bDrawPerceptionDebug = false;
		SuspicionGainPerSecond = 0.2f;
		SearchRadius = 1200.0f;
		AlertSearchRadius = 3000.0f;
	}
	NextMeleeAttackTime = 0.0;
	// 새로 조종하기 시작했으므로 이전 의심을 지운다.
	SuspicionLevel = 0.0f;

	// 첫 판단 때 이 시각부터 흐른 시간을 계산한다.
	LastSuspicionUpdateTime = GetWorld()->GetTimeSeconds();
	HumanCharacter->GetCharacterMovement()->MaxWalkSpeed = HumanCharacter->GetPatrolSpeed();
	PatrolOrigin = InPawn->GetActorLocation();
	PatrolIndex = 0;
	LastKnownLocation = FVector::ZeroVector;
	bHasKnownLocation = false;
	NextPatrolTime = 0.0;
	NextMoveRequestTime = 0.0;
	ControlledHealth = InPawn->FindComponentByClass<USynapseHealthComponent>();
	if (ControlledHealth.IsValid())
	{
		ControlledHealth->OnDied.AddUniqueDynamic(this, &ASynapseHumanEnemyAIController::HandleControlledDeath);
	}

	ConfigurePerception();
	HumanPerception->OnTargetPerceptionUpdated.AddUniqueDynamic(
	    this, &ASynapseHumanEnemyAIController::HandlePerceptionUpdated);
	HumanPerception->SetSenseEnabled(UAISense_Sight::StaticClass(), true);
	HumanPerception->SetSenseEnabled(UAISense_Hearing::StaticClass(), true);
	bRunning = true;
	// Pawn과 체력 컴포넌트의 BeginPlay가 끝난 뒤 첫 판단을 수행한다.
	GetWorldTimerManager().SetTimer(DecisionTimer, this, &ASynapseHumanEnemyAIController::UpdateBehaviour,
	                                FMath::Max(0.05f, DecisionInterval), true);
}

// 기능: 판단·감지·이동을 정리한 뒤 이전 몸의 약한 참조를 해제한다.
void ASynapseHumanEnemyAIController::OnUnPossess()
{
	StopBehaviour();
	HumanCharacter.Reset();
	Super::OnUnPossess();
}

// 기능: 월드 종료나 액터 제거 시 타이머와 외부 이벤트 연결을 해제한다.
void ASynapseHumanEnemyAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopBehaviour();
	Super::EndPlay(EndPlayReason);
}

// 기능: 판단·이동·조준·공격 기억을 정리하고 감지 및 사망 이벤트를 해제한다.
void ASynapseHumanEnemyAIController::StopBehaviour()
{
	bRunning = false;
	bPursuingLastSeenLocation = false;
	bHasConfirmedTargetMemory = false;
	CheckedSearchLocations.Reset();
	LastSeenTravelDirection = FVector::ForwardVector;
	ResetRifleTactics();
	RifleAimReadyAt = 0.0;
	if (HumanCharacter.IsValid())
		HumanCharacter->SetRifleAiming(false);
	MeleeTarget.Reset();
	MeleePhaseEndsAt = 0.0;
	NextMeleeAttackTime = 0.0;
	// 판단이 끝났으므로 의심도와 시간 기록도 정리한다.
	// 빙의 해제와 사망에서도 이 함수가 호출된다.
	SuspicionLevel = 0.0f;
	LastSuspicionUpdateTime = 0.0;
	GetWorldTimerManager().ClearTimer(DecisionTimer);
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);
	bMovementRequested = false;
	bHasVisualContact = false;
	bHasKnownLocation = false;
	ObservedTarget.Reset();
	if (ControlledHealth.IsValid())
	{
		ControlledHealth->OnDied.RemoveDynamic(this, &ASynapseHumanEnemyAIController::HandleControlledDeath);
	}
	ControlledHealth.Reset();
	if (IsValid(HumanPerception))
	{
		HumanPerception->OnTargetPerceptionUpdated.RemoveDynamic(
		    this, &ASynapseHumanEnemyAIController::HandlePerceptionUpdated);
		HumanPerception->SetSenseEnabled(UAISense_Sight::StaticClass(), false);
		HumanPerception->SetSenseEnabled(UAISense_Hearing::StaticClass(), false);
		HumanPerception->ForgetAll();
	}
}

// 기능: 사망 상태를 확정한 뒤 이동과 반복 판단을 종료한다.
void ASynapseHumanEnemyAIController::HandleControlledDeath()
{
	SetHumanState(ESynapseHumanAIState::Dead);
	StopBehaviour();
}

// 기능: 상태 전환 시 이동·초점·소총/근접 준비를 정리하고 상태별 이동 속도를 적용한다.
void ASynapseHumanEnemyAIController::SetHumanState(ESynapseHumanAIState NewState)
{
	if (CurrentState == NewState || CurrentState == ESynapseHumanAIState::Dead)
	{
		return;
	}
	CurrentState = NewState;
	bPursuingLastSeenLocation = false;
	if (NewState == ESynapseHumanAIState::Patrol || NewState == ESynapseHumanAIState::Dead)
	{
		bHasConfirmedTargetMemory = false;
		CheckedSearchLocations.Reset();
		SuspicionLevel = 0.0f;
	}
	ResetRifleTactics();
	RifleAimReadyAt = 0.0;
	bRiflePositionReached = false;
	if (HumanCharacter.IsValid())
		HumanCharacter->SetRifleAiming(false);
	if (NewState != ESynapseHumanAIState::MeleeWindup)
	{
		// 시야 상실/사망/수색 전환도 준비 중인 타격을 취소한다.
		MeleeTarget.Reset();
		MeleePhaseEndsAt = 0.0;
	}
	StopMovement();
	bMovementRequested = false;
	NextMoveRequestTime = 0.0;
	ClearFocus(EAIFocusPriority::Gameplay);
	if (HumanCharacter.IsValid())
	{
		HumanCharacter->GetCharacterMovement()->MaxWalkSpeed = NewState == ESynapseHumanAIState::Chase
		                                                           ? HumanCharacter->GetChaseSpeed()
		                                                           : HumanCharacter->GetPatrolSpeed();
	}
	UE_LOG(LogTemp, Log, TEXT("%s HumanAI: %s"), *GetName(), *UEnum::GetValueAsString(NewState));
}

// 기능: 시야 갱신 → 의심 계산 → 경직/재장전 대기 → 현재 상태 실행 순서를 관리한다.
void ASynapseHumanEnemyAIController::UpdateBehaviour()
{
	if (!bRunning || !HumanCharacter.IsValid())
	{
		StopBehaviour();
		return;
	}
	if (HumanCharacter->IsHumanDead() || (ControlledHealth.IsValid() && ControlledHealth->GetCurrentHealth() <= 0.0f))
	{
		HandleControlledDeath();
		return;
	}

	// 1. 현재 게임 시간을 읽는다.
	const double Now = GetWorld()->GetTimeSeconds();

	// 2. 마지막 판단 이후 실제로 흐른 시간을 구한다.
	// 시간 기록은 double 이고, UpdateSuspicion의 인자는 float이므로 변환한다.
	const float DeltaSeconds = static_cast<float>(FMath::Max(0.0, Now - LastSuspicionUpdateTime));

	// 3. 다음 판단이 이번 시각부터 시간을 계산하도록 기록한다.
	LastSuspicionUpdateTime = Now;

	// 4. 먼저 '현재 보이는가'를 갱신한다.
	RefreshVisualContact();

	// 5. 갱신된 시야 정보로 의심도를 한 번 계산한다.
	UpdateSuspicion(DeltaSeconds);

	// 시야 갱신은 계속하되 경직/안전한 재장전 중에는 이동 판단을 잠시 멈춘다.
	// Chase의 재장전은 아래 전술 코드가 엄폐 이동까지 담당한다.
	if (HumanCharacter->IsRifleStaggered())
	{
		StopMovement();
		bMovementRequested = false;
		HumanCharacter->SetRifleAiming(false);
		RifleAimReadyAt = 0.0;
		return;
	}
	if (CurrentState == ESynapseHumanAIState::Patrol || CurrentState == ESynapseHumanAIState::Investigate ||
	    CurrentState == ESynapseHumanAIState::Search)
	{
		if (HumanCharacter->RifleAmmo <= HumanCharacter->RifleMagazineSize / 3 ||
		    CurrentState == ESynapseHumanAIState::Patrol)
		{
			HumanCharacter->RequestRifleReload();
		}
		if (HumanCharacter->bRifleReloading)
		{
			StopMovement();
			bMovementRequested = false;
			return;
		}
	}

	switch (CurrentState)
	{
	case ESynapseHumanAIState::Patrol:
		UpdatePatrol(Now);
		break;
	case ESynapseHumanAIState::Investigate:
		UpdateInvestigation(Now);
		break;
	case ESynapseHumanAIState::Chase:
		UpdateChase(Now);
		break;
	case ESynapseHumanAIState::MeleeWindup:
	case ESynapseHumanAIState::MeleeRecovery:
		SetHumanState(ESynapseHumanAIState::Chase);
		break;
	case ESynapseHumanAIState::Search:
		UpdateSearch(Now);
		break;
	case ESynapseHumanAIState::Suspicious:
		// 이동은 상태 진입 때 이미 정지된다.
		// 초점을 바라보며 의심도 계산을 계속한다.
		break;
	default:
		break;
	}
	if (bDrawPerceptionDebug)
	{
		DrawPerceptionDebug();
	}
}