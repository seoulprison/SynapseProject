// 파일 역할: 시야·청각을 관측 정보로 변환하고 총성 발생 위치를 단서로 전달한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/SynapseHealthComponent.h"
#include "GameFramework/Character.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "Engine/World.h"

// 기능: 시야 거리/각도와 청각 범위를 엔진 AI Perception 설정에 반영한다.
void ASynapseHumanEnemyAIController::ConfigurePerception()
{
	SightConfig->SightRadius = FMath::Max(100.0f, SightRadius);
	SightConfig->LoseSightRadius = FMath::Max(SightConfig->SightRadius, LoseSightRadius);
	SightConfig->PeripheralVisionAngleDegrees = FMath::Clamp(SightHalfAngle, 1.0f, 180.0f);
	SightConfig->SetMaxAge(1.0f);
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->HearingRange = FMath::Max(100.0f, HearingRange);
	HearingConfig->SetMaxAge(1.0f);
	HearingConfig->DetectionByAffiliation = SightConfig->DetectionByAffiliation;
	HumanPerception->ConfigureSense(*SightConfig);
	HumanPerception->ConfigureSense(*HearingConfig);
	HumanPerception->SetDominantSense(UAISense_Sight::StaticClass());
}

// 기능: 유효한 플레이어 조종 Pawn인지 확인하고 체력이 있으면 생존도 검사한다.
bool ASynapseHumanEnemyAIController::IsLivingPlayer(const AActor* Actor) const
{
	const APawn* Player = Cast<APawn>(Actor);
	if (!IsValid(Player) || !Player->IsPlayerControlled())
	{
		return false;
	}
	const USynapseHealthComponent* Health = Player->FindComponentByClass<USynapseHealthComponent>();
	return !Health || Health->GetCurrentHealth() > 0.0f;
}

// 기능: 발견 거리·웅크림·정면 각도·벽 가림을 통과한 플레이어만 관측으로 인정한다.
bool ASynapseHumanEnemyAIController::CanConfirmVisualContact(AActor* Actor) const
{
	if (!HumanCharacter.IsValid() || !IsLivingPlayer(Actor))
	{
		return false;
	}

	// 추적용 긴 감지 거리는 발견이 확정된 대상에게만 적용한다.
	// 잠깐 눈에 들어온 의심 대상은 기본 감지 거리로 판단한다.
	const bool bAlreadyTracking =
	    (CurrentState == ESynapseHumanAIState::Chase || CurrentState == ESynapseHumanAIState::MeleeWindup ||
	     CurrentState == ESynapseHumanAIState::MeleeRecovery) &&
	    bHasVisualContact && ObservedTarget.Get() == Actor;

	float AllowedRange = bAlreadyTracking ? FMath::Max(SightRadius, LoseSightRadius) : SightRadius;
	const ACharacter* TargetCharacter = Cast<ACharacter>(Actor);
	if (!bAlreadyTracking && TargetCharacter && TargetCharacter->bIsCrouched)
	{
		AllowedRange *= FMath::Clamp(CrouchedSightRangeMultiplier, 0.1f, 1.0f);
	}
	const FVector Offset = Actor->GetActorLocation() - HumanCharacter->GetActorLocation();
	if (Offset.SizeSquared() > FMath::Square(AllowedRange))
	{
		return false;
	}
	const FVector Forward = HumanCharacter->GetActorForwardVector().GetSafeNormal2D();
	const FVector Direction = Offset.GetSafeNormal2D();
	if (!Direction.IsNearlyZero() &&
	    FVector::DotProduct(Forward, Direction) <
	        FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(SightHalfAngle, 1.0f, 180.0f))))
	{
		return false;
	}
	// Perception의 갱신 사이에도 벽 뒤의 실제 위치를 기억에 덮어쓰지 않는다.
	return LineOfSightTo(Actor);
}

// 기능: 현재 시야와 마지막 목격 위치/이동 방향만 갱신하고 시야 상실을 처리한다.
void ASynapseHumanEnemyAIController::RefreshVisualContact()
{
	TArray<AActor*> SightCandidates;
	HumanPerception->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), SightCandidates);
	AActor* VisiblePlayer = nullptr;
	for (AActor* Candidate : SightCandidates)
	{
		if (CanConfirmVisualContact(Candidate))
		{
			VisiblePlayer = Candidate;
			break;
		}
	}

	if (VisiblePlayer)
	{
		// 여기서는 관측 정보만 갱신한다.
		// 추적 여부는 의심도를 계산한 뒤 결정한다.
		bHasVisualContact = true;
		ObservedTarget = VisiblePlayer;
		bHasKnownLocation = true;
		LastKnownLocation = VisiblePlayer->GetActorLocation();
		// 보이는 동안의 이동 방향만 기억한다. 수색 중 숨은 대상의 속도를 읽지 않는다.
		const FVector Travel = VisiblePlayer->GetVelocity().GetSafeNormal2D();
		LastSeenTravelDirection =
		    Travel.IsNearlyZero() ? VisiblePlayer->GetActorForwardVector().GetSafeNormal2D() : Travel;
	}
	else if (bHasVisualContact)
	{
		// 시야를 잃었으므로 현재 대상 참조를 비운다.
		// 마지막으로 본 위치는 기억에 남겨둔다.
		bHasVisualContact = false;
		ObservedTarget.Reset();

		// 이미 확실히 발견한 대상을 놓쳤다면 마지막 위치를 조사한다.
		// 의심 중이던 대상이라면 UpdateSuspicion 에서 의심감소를 기다린다.
		if (CurrentState == ESynapseHumanAIState::Chase || CurrentState == ESynapseHumanAIState::MeleeWindup ||
		    CurrentState == ESynapseHumanAIState::MeleeRecovery)
		{
			BeginLastSeenPursuit();
		}
	}
}

// 기능: 시각 자극은 관측을 갱신하고 청각 자극은 발생 당시 위치를 조사 단서로 전달한다.
void ASynapseHumanEnemyAIController::HandlePerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	// 아군 총성은 소리 위치를 조사하는 단서만 준다. 플레이어 발견/의심 확정은 주지 않는다.
	const bool bCombatNoise = Stimulus.Tag == TEXT("HumanCombat") && IsValid(Actor) && Actor != GetPawn() &&
	                          Actor->IsA<ASynapseHumanEnemyCharacter>();
	if (!bRunning || (!IsLivingPlayer(Actor) && !bCombatNoise))
	{
		return;
	}
	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>() && IsLivingPlayer(Actor))
	{
		RefreshVisualContact();
	}
	else if (Stimulus.Type == UAISense::GetSenseID<UAISense_Hearing>() && Stimulus.WasSuccessfullySensed() &&
	         !bHasVisualContact && !bPursuingLastSeenLocation && !Stimulus.StimulusLocation.ContainsNaN())
	{
		// 소리가 발생한 당시 위치만 사용한다. Actor의 현재 위치나 시각 발견 상태는 얻지 않는다.
#if !UE_BUILD_SHIPPING
		if (bDrawPerceptionDebug && HumanCharacter.IsValid())
		{
			// 들은 소리가 발생했던 위치까지의 거리다.
			// 숨은 플레이어의 현재 위치를 읽으면 안 된다.
			const float DistanceToSound = FVector::Dist(HumanCharacter->GetActorLocation(), Stimulus.StimulusLocation);

			UE_LOG(LogTemp, Log, TEXT("[HumanHearing] %s | Distance=%.2fm | SoundLocation=%s"), *GetName(),
			       DistanceToSound / 100.0f, *Stimulus.StimulusLocation.ToString());
		}
#endif
		BeginInvestigation(Stimulus.StimulusLocation);
	}
}

// 기능: 총성이 발생한 위치로 전투 경계를 시작하며 시각 발견과 구분한다.
void ASynapseHumanEnemyAIController::NotifyPlayerGunshot(AActor* Source, const FVector& Location)
{
	if (!bRunning || !HumanCharacter.IsValid() || HumanCharacter->IsHumanDead() ||
	    CurrentState == ESynapseHumanAIState::Dead || !IsLivingPlayer(Source) || Location.ContainsNaN())
		return;
	SuspicionLevel = 1.0f;
	bHasConfirmedTargetMemory = true;
	// 총성은 시각 정보를 주지 않는다. 보이지 않으면 발사 당시 지점으로 이동한다.
	if (!bHasVisualContact)
		BeginInvestigation(Location);
}