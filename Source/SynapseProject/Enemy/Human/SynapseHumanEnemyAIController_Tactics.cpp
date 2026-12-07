// 파일 역할: 인간 적의 아군 사선 검사와 후퇴·엄폐·재장전 중 재배치 판단을 수행한다.
// 읽는 순서: UpdateChase → UpdateRifleTactics → BeginRifleReposition → ChooseRiflePosition.
// AI는 이동/사격을 '결정'한다. 탄약 소비·피해·재장전 실행은 HumanEnemyCharacter의 책임이다.
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Navigation/PathFollowingComponent.h"
#include "Engine/World.h"

// 기능: 후퇴·엄폐 이동·사선 대기와 재배치 타이밍을 초기화한다.
void ASynapseHumanEnemyAIController::ResetRifleTactics()
{
	bRifleRetreating = false;
	bRifleTacticalMoving = false;
	bRifleTacticalRetreat = false;
	bRifleReloadMoveAttempted = false;
	RifleTacticalDeadline = 0.0;
	NextRifleRepositionAt = 0.0;
	RifleLaneBlockedSince = 0.0;
}

// 기능: 후보 눈높이에서 환경과 아군을 검사해 안전한 사격 위치인지 판단한다.
bool ASynapseHumanEnemyAIController::HasClearRifleLane(const FVector& Location, AActor* Target) const
{
	if (!HumanCharacter.IsValid() || !IsValid(Target))
		return false;
	// 후보 위치는 NavMesh 바닥 좌표다. 캡슐 중심과 눈 높이를 더해 시선을 검사한다.
	const FVector Eye = Location + FVector(0, 0,
	                                       HumanCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() +
	                                           HumanCharacter->BaseEyeHeight);
	FVector Aim = Target->GetActorLocation();
	if (const auto* TargetCharacter = Cast<ACharacter>(Target))
		Aim.Z += TargetCharacter->BaseEyeHeight * 0.35f;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HumanRifleLane), false, HumanCharacter.Get());
	Params.AddIgnoredActor(Target);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, Aim, ECC_Visibility, Params))
		return false;
	// 플레이어는 Pawn, 인간 적은 프로젝트 Enemy 채널이다. 둘 다 검사해야 아군을 피한다.
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_GameTraceChannel2);
	return !GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Aim, Objects, Params);
}

// 기능: NavMesh 후보의 거리·높이·우회 경로·아군 사선을 평가해 후퇴/엄폐 지점을 고른다.
bool ASynapseHumanEnemyAIController::ChooseRiflePosition(AActor* Target, bool bRetreat, bool bPreferCover,
                                                         FVector& OutLocation) const
{
	if (!HumanCharacter.IsValid() || !IsValid(Target) || !GetWorld())
		return false;
	auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav)
		return false;
	const FVector Origin = HumanCharacter->GetActorLocation();
	const FVector TargetLocation = Target->GetActorLocation();
	FVector Away = (Origin - TargetLocation).GetSafeNormal2D();
	if (Away.IsNearlyZero())
		Away = -HumanCharacter->GetActorForwardVector();
	const float CurrentDistance = FVector::Dist2D(Origin, TargetLocation);
	const float Start = FMath::Max(100.0f, RifleRetreatStartDistance);
	const float End = FMath::Max(Start + 100.0f, RifleRetreatEndDistance);
	const float Angles[] = {0, -35, 35, -70, 70, -110, 110};
	float BestScore = -TNumericLimits<float>::Max();
	bool bFound = false;
	for (const float Angle : Angles)
	{
		if (bRetreat && FMath::Abs(Angle) > 70)
			continue;
		const FVector Direction = Away.RotateAngleAxis(Angle, FVector::UpVector);
		const FVector Desired = bRetreat ? TargetLocation + Direction * (End + 50.0f)
		                                 : Origin + Direction * (bPreferCover ? 450.0f : 350.0f);
		FNavLocation Projected;
		if (!Nav->ProjectPointToNavigation(Desired, Projected, FVector(90, 90, 200),
		                                   &HumanCharacter->GetNavAgentPropertiesRef()))
			continue;
		// 좁은 통로 반대편 등으로 크게 투영된 후보는 사용하지 않는다.
		// 투영 후에도 거리와 단차를 확인하여 벽 너머나 다른 층으로 이동하지 않는다.
		if (FVector::Dist2D(Desired, Projected.Location) > 120 ||
		    FMath::Abs(Projected.Location.Z -
		               (Origin.Z - HumanCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())) > 120 ||
		    FVector::Dist2D(Origin, Projected.Location) < 100)
			continue;
		const float Distance = FVector::Dist2D(Projected.Location, TargetLocation);
		if (Distance > RifleAttackRange * 0.9f || (bRetreat && Distance < CurrentDistance + 100) ||
		    (!bRetreat && Distance < FMath::Min(Start, CurrentDistance - 50.0f)))
			continue;
		UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
		    GetWorld(), Origin, Projected.Location, HumanCharacter.Get());
		if (!Path || !Path->IsValid() || Path->IsPartial() || Path->PathPoints.Num() < 2 ||
		    Path->GetPathLength() > 1600)
			continue;
		bool bSafePath = true;
		// 목적지가 멀어도 경로가 플레이어 앞을 가로지르면 후퇴가 아니다.
		// 각 경로 선분의 가장 가까운 점까지 검사한다(끝점만 보면 우회 경로를 놓친다).
		if (bRetreat)
		{
			for (int32 i = 1; i < Path->PathPoints.Num(); ++i)
			{
				const FVector Closest =
				    FMath::ClosestPointOnSegment(TargetLocation, Path->PathPoints[i - 1], Path->PathPoints[i]);
				if (FVector::Dist2D(Closest, TargetLocation) < CurrentDistance - 50.0f)
				{
					bSafePath = false;
					break;
				}
			}
		}
		if (!bSafePath)
			continue;
		const bool bClear = HasClearRifleLane(Projected.Location, Target);
		if (!bPreferCover && !bClear)
			continue;
		// 재장전 엄폐는 아군 몸이 아닌 실제 환경 가림으로 판정한다.
		FHitResult CoverHit;
		FCollisionQueryParams CoverParams(SCENE_QUERY_STAT(HumanReloadCover), false, HumanCharacter.Get());
		CoverParams.AddIgnoredActor(Target);
		const FVector Eye = Projected.Location + FVector(0, 0, 150);
		const bool bEnvironmentCover =
		    GetWorld()->LineTraceSingleByChannel(CoverHit, Eye, TargetLocation + FVector(0, 0, 35), ECC_Visibility,
		                                         CoverParams) &&
		    !Cast<APawn>(CoverHit.GetActor());
		const float Score = (bPreferCover && bEnvironmentCover ? 1400.0f : 0.0f) + (bClear ? 100.0f : 0.0f) -
		                    FMath::Abs(Distance - End) * 0.4f - static_cast<float>(Path->GetPathLength()) * 0.25f;
		if (Score > BestScore)
		{
			BestScore = Score;
			OutLocation = Projected.Location;
			bFound = true;
		}
	}
	return bFound;
}

// 기능: 선택한 전술 지점으로 이동을 요청하고 재시도/시간 제한을 설정한다.
bool ASynapseHumanEnemyAIController::BeginRifleReposition(AActor* Target, bool bRetreat, bool bPreferCover, double Now)
{
	// 성공/실패 모두 재시도 간격을 둔다. 막힌 곳에서 매 판단마다 경로 7개를 만들지 않는다.
	NextRifleRepositionAt = Now + FMath::Max(0.2f, RifleRepositionInterval);
	FVector Destination;
	if (!ChooseRiflePosition(Target, bRetreat, bPreferCover, Destination) || !RequestLocationMove(Destination, 25.0f))
		return false;
	bRifleTacticalMoving = true;
	bRifleTacticalRetreat = bRetreat;
	HumanCharacter->SetRifleAiming(false);
	RifleAimReadyAt = 0.0;
	HumanCharacter->GetCharacterMovement()->MaxWalkSpeed = FMath::Min(230.0f, HumanCharacter->GetChaseSpeed());
	// 멈춘 경로나 동적 장애물에도 영원히 매달리지 않는다.
	RifleTacticalDeadline =
	    Now +
	    FMath::Clamp(FVector::Dist2D(HumanCharacter->GetActorLocation(), Destination) / 180.0f + 1.0f, 2.0f, 6.0f);
	UE_LOG(LogTemp, Log, TEXT("[HumanTactics] %s %s Destination=%s"), *GetName(),
	       bPreferCover ? TEXT("ReloadMove")
	       : bRetreat   ? TEXT("Retreat")
	                    : TEXT("ClearLane"),
	       *Destination.ToString());
	return true;
}

// 기능: 근거리 후퇴·이동 완료·재장전 엄폐를 처리하며 사격보다 우선할 이동인지 반환한다.
bool ASynapseHumanEnemyAIController::UpdateRifleTactics(AActor* Target, float Distance, double Now)
{
	const float Start = FMath::Max(100.0f, RifleRetreatStartDistance);
	const float End = FMath::Max(Start + 100.0f, RifleRetreatEndDistance);
	if (Distance < Start)
		bRifleRetreating = true;
	if (Distance >= End)
		bRifleRetreating = false;
	const bool bReloading = HumanCharacter->bRifleReloading;
	if (!bReloading)
		bRifleReloadMoveAttempted = false;
	if (bRifleTacticalMoving)
	{
		// 거리 확보, 이동 완료, 시간 초과 때 이동을 끝낸다. 옆 이동은 거리만으로 취소하지 않는다.
		const bool bDistanceEnough = bRifleTacticalRetreat && !bReloading && Distance >= End;
		if (!bDistanceEnough && Now < RifleTacticalDeadline && GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			HumanCharacter->SetRifleAiming(false);
			return true;
		}
		StopMovement();
		bMovementRequested = false;
		bRifleTacticalMoving = false;
		HumanCharacter->GetCharacterMovement()->MaxWalkSpeed = HumanCharacter->GetChaseSpeed();
		NextRifleRepositionAt = Now + FMath::Max(0.2f, RifleRepositionInterval);
	}
	if (bReloading)
	{
		HumanCharacter->SetRifleAiming(false);
		RifleAimReadyAt = 0.0;
		if (!bRifleReloadMoveAttempted && Now >= NextRifleRepositionAt)
		{
			bRifleReloadMoveAttempted = true;
			if (BeginRifleReposition(Target, bRifleRetreating, true, Now))
				return true;
		}
		// 엄폐 후보가 없는 경우도 재장전은 끝난다. 실패 때문에 재장전/AI를 멈추지 않는다.
		return true;
	}
	if (bRifleRetreating && Now >= NextRifleRepositionAt)
	{
		if (BeginRifleReposition(Target, true, false, Now))
			return true;
	}
	// 후퇴할 수 없는 좁은 곳에서는 현재 자리의 사격을 허용한다.
	return false;
}

// 기능: 피해 방향을 단서로 받고 시야 여부에 따라 추적 또는 위치 조사를 시작한다.
void ASynapseHumanEnemyAIController::NotifyIncomingDamage(AActor* Source)
{
	if (!bRunning || CurrentState == ESynapseHumanAIState::Dead || !IsLivingPlayer(Source))
		return;
	RefreshVisualContact();
	if (bHasVisualContact && ObservedTarget.Get() == Source)
	{
		// 실제로 본 공격자에게 맞았다면 의심 단계 없이 전투로 전환한다.
		SuspicionLevel = 1.0f;
		SetHumanState(ESynapseHumanAIState::Chase);
	}
	else
	{
		// 피격 때 전달된 위치 한 번만 기억한다. 숨은 공격자의 현재 위치를 반복 추적하지 않는다.
		BeginInvestigation(Source->GetActorLocation());
	}
}