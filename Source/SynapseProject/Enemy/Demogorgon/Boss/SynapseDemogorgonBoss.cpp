// 파일 역할: 설정 부모를 상속하는 보스의 생명주기·대상·공통 실행 상태. 공격 선택 조건은 StateTree 노드에 연결한다.
// 학습 안내: 설정 부모를 상속하는 보스의 생명주기·대상·공통 실행 상태. 공격 선택 조건은 StateTree 노드에 연결한다.
// 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제).
// Responsibility: Core. Existing boss class and method signatures are preserved.
// 학습 순서: Tick → SetState → BeginCharge → TickCharge → TryChargeHit → Landed.
// 기본 흐름: 대기 → 추적 → 준비 → 도약 → 회복 → 추적. 가까운 대상은 근접 공격으로 분기한다.
// 전투 상태와 물리 이동 모드는 별개다. 명중 후 Recovering 상태여도 Falling 이동 모드로 착지까지 내려온다.
// 헤더(.h)는 사용할 변수·함수의 선언, 이 파일(.cpp)은 그 함수가 실제로 하는 일을 담는다.
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"

#include "AIController.h"
#include "Audio/AudioManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Enemy/Demogorgon/Portal/SynapseBurrowPortal.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Components/DecalComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/StateTreeComponent.h"
#include "StateTree.h"

// ==================================================
// 플레이 시작·종료와 풀/이벤트 수명
// 데이터 적용과 시각 풀 준비, 트리 시작 및 최종 객체/구독 정리를 수행한다.
// ==================================================
// 게임 시작: 충돌과 사망 이벤트에 처리 함수를 연결하고 대기 애니메이션을 재생한다.
// 호출: 보스 플레이 시작. 표 수치 적용 → 가시/포탈/데칼 풀 준비 → delegate 연결 → StateTree 로드·시작.
// NewObject는 데칼 컴포넌트를, SpawnActor는 월드 액터를 만든다. 해당 참조는 보스의 reflected 필드에 보관한다.
void ASynapseDemogorgonBoss::BeginPlay()
{
	Super::BeginPlay();
	ApplyBalanceData();
	// 전투 전에 외형을 준비하고, 동시 사용량이 늘어날 때만 풀을 확장한다.
	for (int32 Index = 0; Index < FMath::Clamp(GroundSlamSpikeCount + GroundBurstCount, 1, 64); ++Index)
	{
		if (AStaticMeshActor* Spike = AcquireSpike())
			Spike->SetActorHiddenInGame(false);
	}
	for (AStaticMeshActor* Spike : SpikePool)
		Spike->SetActorHiddenInGame(true);
	for (int32 Index = 0; Index < 3; ++Index)
		SpawnBurrowPortal(GetActorLocation());
	for (ASynapseBurrowPortal* Portal : PortalPool)
		Portal->ReturnToPool();
	DecalPoolOwner = GetWorld()->SpawnActor<AActor>();
	for (int32 Index = 0;
	     IsValid(DecalPoolOwner) && Index < FMath::Clamp(GroundSlamSpikeCount + GroundBurstCount + 4, 4, 80); ++Index)
	{
		auto* Decal = NewObject<UDecalComponent>(DecalPoolOwner);
		DecalPoolOwner->AddInstanceComponent(Decal);
		Decal->SetVisibility(false);
		Decal->RegisterComponent();
		DecalPool.Add(Decal);
		DecalExpiry.Add(0.0);
	}
	GetCapsuleComponent()->OnComponentHit.AddDynamic(this, &ASynapseDemogorgonBoss::HandleCapsuleHit);
	GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &ASynapseDemogorgonBoss::HandleCapsuleOverlap);
	// AddDynamic은 이벤트 발생 시 호출할 멤버 함수를 등록한다. EndPlay에서 반대로 해제한다.
	HealthComponent->OnDied.AddDynamic(this, &ASynapseDemogorgonBoss::HandleDeath);
	// 화면 밖에서도 뼈 포즈를 갱신한다. 캐릭터 수가 많아지면 비용을 검토할 설정이다.
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	PlayClip(IdleAnimation, true);
	BossStateTree->AddTickPrerequisiteActor(this);
	if (UStateTree* Tree = CombatStateTree.LoadSynchronous(); Tree && Tree->IsReadyToRun())
	{
		BossStateTree->SetStateTree(Tree);
		BossStateTree->StartLogic();
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%s: missing or uncompiled Demogorgon StateTree %s"), *GetName(),
		       *CombatStateTree.ToString());
	}
}

// 게임 종료 또는 액터 제거: 시작할 때 연결한 이벤트를 해제하고 대상 참조를 정리한다.
// 호출: 보스 플레이 종료. 트리/음향을 중지하고 풀 액터를 Destroy한 뒤 참조·delegate를 정리한다.
void ASynapseDemogorgonBoss::EndPlay(const EEndPlayReason::Type Reason)
{
	BossStateTree->StopLogic(TEXT("Boss EndPlay"));
	StopStalkingVoice();
	ClearGroundBurstSpikes();
	for (AStaticMeshActor* Spike : SpikePool)
		if (IsValid(Spike))
			Spike->Destroy();
	for (ASynapseBurrowPortal* Portal : PortalPool)
		if (IsValid(Portal))
			Portal->Destroy();
	SpikePool.Reset();
	PortalPool.Reset();
	BurrowWarningActor = nullptr;
	BurrowEntryPortal = nullptr;
	EscapePortal = nullptr;
	if (IsValid(DecalPoolOwner))
		DecalPoolOwner->Destroy();
	DecalPoolOwner = nullptr;
	DecalPool.Reset();
	DecalExpiry.Reset();
	HealthComponent->OnDied.RemoveDynamic(this, &ASynapseDemogorgonBoss::HandleDeath);
	GetCapsuleComponent()->OnComponentHit.RemoveDynamic(this, &ASynapseDemogorgonBoss::HandleCapsuleHit);
	GetCapsuleComponent()->OnComponentBeginOverlap.RemoveDynamic(this, &ASynapseDemogorgonBoss::HandleCapsuleOverlap);
	CombatTarget.Reset();
	Super::EndPlay(Reason);
}

// ==================================================
// 대상 검사·전투 요청·이동 정리
// 기존 대상을 검사하고 전투 시작/중단 요청과 공통 이동을 처리한다.
// ==================================================
// 대상 검사: 유효한 액터인지, 피해를 받을 수 있는지, 공용 체력 컴포넌트의 체력이 남았는지 확인한다.
// 호출: 전투 시작·공격 조건·피해 검사. 기존 Actor의 유효성/피해 가능 상태/공용 체력 컴포넌트를 확인한다.
bool ASynapseDemogorgonBoss::IsTargetAlive(AActor* Target) const
{
	if (!IsValid(Target) || Target == this || !Target->CanBeDamaged())
	{
		return false;
	}
	const auto* Health = Target->FindComponentByClass<USynapseHealthComponent>();
	return Health && Health->GetCurrentHealth() > 0.f;
}

// 시야 검사: 보스 중심에서 대상 중심까지 선을 쏜다. 아무것도 막지 않거나 대상 자신이 맞으면 보인다고 판단한다.
// 호출: 감지·공격 조건. 자신을 제외한 Visibility trace가 비었거나 대상을 맞히면 가시선이 있다고 판단한다.
bool ASynapseDemogorgonBoss::HasClearSight(AActor* Target) const
{
	if (!IsValid(Target))
	{
		return false;
	}
	// this를 제외하므로 보스 자신의 캡슐이 시야를 가리지 않는다.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BossSight), false, this);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), Target->GetActorLocation(), ECC_Visibility,
	                                             Params) ||
	       Hit.GetActor() == Target;
}

// 전투 시작 요청: 대기 중인 살아 있는 보스에 대상을 지정한다. 다음 StateTree 업데이트에서 추적에 진입한다.
// 호출: Idle 자동 감지 또는 외부 BlueprintCallable 요청. 준비 조건을 확인하고 기존 대상을 약한 참조로 기록한다.
// 다음 단계 선택은 트리에 맡긴다. Target 포인터를 받는 일이 대상 Actor를 생성하는 것은 아니다.
bool ASynapseDemogorgonBoss::StartEncounter(AActor* Target)
{
	if (State != ESynapseDemogorgonState::Idle || CombatTarget.IsValid() || !BossStateTree->IsRunning() ||
	    HealthComponent->GetCurrentHealth() <= 0.f || !IsTargetAlive(Target))
	{
		return false;
	}
	CombatTarget = Target;
	// 전투 시작 즉시 숨지 않고 다른 공격을 한 뒤 포탈 패턴을 사용한다.
	BurrowCooldownRemaining = FMath::Max(BurrowCooldown, 0.f);
	PathRefreshRemaining = 0.f;
	bEncounterStopRequested = false;
	return true;
}

// 전투 중단: 이동과 포탈 설정을 즉시 정리하고 StateTree에 대기 전환을 요청한다.
// 호출: 트리 중단/대상 상실/땅굴 실패. 이동 정지·안전 복귀·대상/땅굴 설정 복원·진행 요청 정리.
void ASynapseDemogorgonBoss::StopEncounter()
{
	if (bDeathRequested || State == ESynapseDemogorgonState::Dead)
	{
		return;
	}
	const bool bWasBurrowing = IsBurrowing();
	HaltMovement();
	// 지하 중 중단은 이동 전 원래 위치 근처에서 안전한 바닥을 찾는다.
	if (bWasBurrowing && IsHidden())
	{
		FVector Ground;
		if (FindBurrowReturnLocation(Ground))
		{
			SetActorLocation(Ground + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f), false,
			                 nullptr, ETeleportType::TeleportPhysics);
		}
	}
	CombatTarget.Reset();
	RestoreBurrowSettings();
	if (bDeathRequested || State == ESynapseDemogorgonState::Dead)
	{
		return;
	}
	ChargeCooldownRemaining = FMath::Max(ChargeCooldown, 0.f);
	if (bWasBurrowing)
	{
		BurrowCooldownRemaining = FMath::Max(BurrowCooldown, 0.f);
	}
	GetCharacterMovement()->SetMovementMode(bWasBurrowing ? MOVE_Falling : MOVE_Walking);
	PathRefreshRemaining = 0.f;
	bEncounterStopRequested = true;
	bTreePhaseComplete = false;
	GroundBurstLocations.Reset();
	bGroundBurstSequenceStarted = false;
	StopStalkingVoice();
	bAttackSuccessRoarPending = false;
	if (IsValid(AttackSuccessRoarComponent))
		AttackSuccessRoarComponent->Stop();
}

// 이동 정지: AI의 길찾기 요청과 캐릭터의 현재 속도를 함께 멈춘다. 속도만 지우면 AI가 다시 이동시킬 수 있다.
// 호출: 공격 진입·중단·사망. 기존 AI 이동 요청과 캐릭터 이동 속도를 멈춘다.
void ASynapseDemogorgonBoss::HaltMovement()
{
	if (auto* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
}

// 대상 바라보기: 높이 차이를 제외한 수평 방향으로 몸을 돌린다. 도약 중에는 호출하지 않아 발사 방향을 유지한다.
// 호출: 준비/근접/땅굴 진입. 유효한 약한 대상 참조에서 위치를 읽어 수평 방향으로 회전한다.
void ASynapseDemogorgonBoss::FaceTarget()
{
	if (CombatTarget.IsValid())
	{
		const FVector Direction = (CombatTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (!Direction.IsNearlyZero())
		{
			SetActorRotation(Direction.Rotation());
		}
	}
}

// ==================================================
// 프레임 공통 갱신과 자동 감지
// 시각 풀·쿨다운을 갱신하고 Idle에서 자동 전투 시작을 검사한다.
// ==================================================
// 매 프레임 공통 유지 작업만 수행한다. 행동 선택과 전이는 BossStateTree가 담당한다.
// 호출: 엔진 Actor Tick. 시각 풀 갱신·쿨다운 감소·Idle 감지 담당이며 공격 우선순위 switch는 없다.
// 단계 시간/공격 실행의 진행은 StateTree Task가 TickTreePhase를 호출해 처리한다.
void ASynapseDemogorgonBoss::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TickGroundBurstSpikes(DeltaSeconds);
	for (int32 Index = 0; Index < DecalPool.Num(); ++Index)
	{
		if (DecalExpiry[Index] > 0.0 && GetWorld()->GetTimeSeconds() >= DecalExpiry[Index])
		{
			DecalPool[Index]->SetVisibility(false);
			DecalExpiry[Index] = 0.0;
		}
	}

	if (State == ESynapseDemogorgonState::Dead || DeltaSeconds <= 0.f)
	{
		return;
	}

	// 매 프레임 초 단위로 줄이고 음수가 되지 않게 제한한다.
	ChargeCooldownRemaining = FMath::Max(0.f, ChargeCooldownRemaining - DeltaSeconds);
	// 다음 강타까지 남은 시간을 줄인다.
	GroundSlamCooldownRemaining = FMath::Max(0.f, GroundSlamCooldownRemaining - DeltaSeconds);
	// 다음 전방 균열까지 남은 시간을 줄인다.
	GroundCrackCooldownRemaining = FMath::Max(0.f, GroundCrackCooldownRemaining - DeltaSeconds);
	GroundBurstCooldownRemaining = FMath::Max(0.f, GroundBurstCooldownRemaining - DeltaSeconds);
	if (!IsBurrowing())
	{
		BurrowCooldownRemaining = FMath::Max(0.f, BurrowCooldownRemaining - DeltaSeconds);
	}
	if (State != ESynapseDemogorgonState::Stalking)
	{
		BurrowFarTime = 0.f;
	}

	if (State == ESynapseDemogorgonState::Idle)
	{
		// 0번 로컬 플레이어를 찾는 단일 플레이어 기준의 자동 감지다.
		AActor* Player = UGameplayStatics::GetPlayerPawn(this, 0);

		if (bAutoEngage && IsTargetAlive(Player) && GetDistanceTo(Player) <= DetectionRange && HasClearSight(Player))
		{
			StartEncounter(Player);
		}
		return;
	}
}