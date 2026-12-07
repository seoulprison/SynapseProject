// 파일 역할: 기억한 단서를 중심으로 수색 후보를 평가하고 이동과 관찰을 반복한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Engine/World.h"

// 기능: 마지막 단서를 수색 중심으로 고정하고 후보 이력·관찰 방향·다음 시각을 초기화한다.
void ASynapseHumanEnemyAIController::BeginSearch()
{
	// 판단 가능한 상태인지 먼저 확인한다.
	if (!bRunning || !HumanCharacter.IsValid() || !GetWorld() || CurrentState == ESynapseHumanAIState::Dead)
	{
		return;
	}

	// 상태 전환은 기존 이동과 초점을 정리한다.
	SetHumanState(ESynapseHumanAIState::Search);

	const double Now = GetWorld()->GetTimeSeconds();
	SearchStartedAt = Now;
	CheckedSearchLocations.Reset();

	// 단서가 있으면 마지막 목격| 발소리 위치를 중심으로 삼는다.
	// 단서가 없다면 적의 현재 위치를 사용한다.
	// 숨은 플레이어의 현재 위치를 읽지는 않는다.
	SearchOrigin = bHasKnownLocation ? LastKnownLocation : HumanCharacter->GetActorLocation();

	// 처음에는 대기 없이 수색 지점을 고를 수 있게 한다.
	NextSearchPointTime = Now;

	// 멈춰서 주변을 살필 때 기준으로 사용할 방향이다.
	SearchFacingYaw = HumanCharacter->GetActorRotation().Yaw;
}

// 기능: 도달 가능성·높이·검사 이력·가림·마지막 이동 방향으로 수색 후보를 평가한다.
bool ASynapseHumanEnemyAIController::ChooseSearchLocation(FVector& OutLocation)
{
	// 적이나 월드가 없으면 지점을 선택할 수 없다.
	if (!HumanCharacter.IsValid() || !GetWorld() || SearchOrigin.ContainsNaN())
	{
		return false;
	}

	// 현재 월드의 길찾기 시스템을 가져온다.
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());

	if (!Navigation)
	{
		return false;
	}

	// 단서 위치가 수색 영역의 중심이고,
	// 적의 현재 위치는 너무 가까운 후보를 제외하는 기준이다.
	const FVector CurrentLocation = HumanCharacter->GetActorLocation();
	const float Radius = FMath::Max(100.0f, bHasConfirmedTargetMemory ? AlertSearchRadius : SearchRadius);

	// 기본값에서는 현재 위치로부터 최소 150cm 떨어진 후보를 고른다.
	const float MinDistance = FMath::Max(150.0f, ArrivalRadius * 2.0f);

	// 후보를 비교해 마지막 이동 방향과 엄폐물 뒤를 우선한다. 시도 횟수는 제한한다.
	bool bFoundBest = false;
	float BestScore = -FLT_MAX;
	for (int32 Attempt = 0; Attempt < 12; ++Attempt)
	{
		FNavLocation Candidate;
		const bool bFound = Navigation->GetRandomReachablePointInRadius(SearchOrigin, Radius, Candidate);

		if (!bFound || Candidate.Location.ContainsNaN())
		{
			continue; // 이번 후보를 버리고 다음시도로 넘어간다.
		}

		// 높이 차이를 제외한 수평 거리를 비교한다.
		// 제곱 거리끼리 비교하므로 제곱근 계산이 필요없다.
		const double DistanceSquared = FVector::DistSquared2D(CurrentLocation, Candidate.Location);

		if (DistanceSquared < FMath::Square(MinDistance))
		{
			continue;
		}

		// 이미 확인한 곳과 다른 층, 지나치게 먼 우회 경로는 후보에서 제외한다.
		if (FMath::Abs(Candidate.Location.Z - SearchOrigin.Z) > 250.0f ||
		    CheckedSearchLocations.ContainsByPredicate(
		        [&Candidate](const FVector& Checked)
		        { return FVector::DistSquared2D(Checked, Candidate.Location) < FMath::Square(200.0f); }))
			continue;
		const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
		    GetWorld(), CurrentLocation, Candidate.Location, HumanCharacter.Get());
		if (!Path || !Path->IsValid() || Path->IsPartial() || Path->GetPathLength() > Radius * 4.0f)
			continue;

		// 마지막 목격 지점에서 가려지는 곳은 벽이나 모퉁이 뒤에 숨었을 가능성이 있다.
		FHitResult CoverHit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(HumanSearchCover), false, GetPawn());
		const bool bBehindCover =
		    GetWorld()->LineTraceSingleByChannel(CoverHit, SearchOrigin + FVector(0, 0, 60),
		                                         Candidate.Location + FVector(0, 0, 150), ECC_Visibility, Params) &&
		    CoverHit.GetActor() && !CoverHit.GetActor()->IsA<APawn>();
		const FVector Offset = Candidate.Location - SearchOrigin;
		const float Score = FVector::DotProduct(Offset.GetSafeNormal2D(), LastSeenTravelDirection) *
		                        (bHasConfirmedTargetMemory ? 2.0f : 0.0f) +
		                    (bBehindCover ? 2.5f : 0.0f) - Path->GetPathLength() / FMath::Max(100.0f, Radius) * 0.3f;
		if (!bFoundBest || Score > BestScore)
		{
			BestScore = Score;
			OutLocation = Candidate.Location;
			bFoundBest = true;
		}
	}

	// 적절한 후보가 없으면 UpdateSearch가 잠시 기다렸다가 다시 시도한다.
	return bFoundBest;
}

// 기능: 수색 기간·지점 이동·도착 후 관찰·후보 재선택과 좌우 시선 탐색을 진행한다.
void ASynapseHumanEnemyAIController::UpdateSearch(double Now)
{
	// 1. 전체 수색 시간이 끝나면 이동 중이어도 순찰로 복귀한다.
	// SetHumanState 가 기존 이동과 초점을 정리한다.
	const float Duration = bHasConfirmedTargetMemory ? AlertSearchDuration : SearchDuration;
	if (Now - SearchStartedAt >= FMath::Max(0.1f, Duration))
	{
		if (bPersistentSuspicion && SuspicionLevel > 0.0f)
		{
			// 한 차례 확인한 지점도 다시 수색할 수 있게 새 수색 주기를 시작한다.
			SearchStartedAt = Now;
			CheckedSearchLocations.Reset();
		}
		else
		{
			bHasKnownLocation = false;
			SetHumanState(ESynapseHumanAIState::Patrol);
			NextPatrolTime = Now + 0.5;
			return;
		}
	}

	// 2. 이동 요청이 진행 중이라면 끝날 때까지 기다린다.
	if (bMovementRequested)
	{
		if (GetMoveStatus() != EPathFollowingStatus::Idle && Now < MoveDeadline)
		{
			return;
		}

		// 도착, 경로 중단 또는 이동 시간 초과를 정리한다.
		// Idle만으로 정상 도착이라고 단정하지 않는다.
		StopMovement();
		bMovementRequested = false;

		// 멈춘 방향을 기준으로 주변을 살핀다.
		const FVector Position = HumanCharacter->GetActorLocation();
		const float ReachedRadius =
		    ArrivalRadius + HumanCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius() + 20.0f;
		if (FVector::DistSquared2D(Position, LastMoveDestination) <= FMath::Square(ReachedRadius))
		{
			CheckedSearchLocations.Add(LastMoveDestination);
		}
		SearchFacingYaw = HumanCharacter->GetActorRotation().Yaw;
		NextSearchPointTime = Now + FMath::Max(0.1f, SearchPointWaitTime);
	}

	// 3. 관찰 시간이 끝났다면 다음 수색 지점을 고른다.
	if (Now >= NextSearchPointTime)
	{
		// 관찰용 초점을 지워 이동 방향으로 몸을 돌리게 한다.
		ClearFocus(EAIFocusPriority::Gameplay);

		FVector Destination;
		if (ChooseSearchLocation(Destination) && RequestLocationMove(Destination, ArrivalRadius))
		{
			// 경로가 막혀도 무한히 기다리지 않는다.
			const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
			    GetWorld(), HumanCharacter->GetActorLocation(), Destination, HumanCharacter.Get());
			const float Distance = Path && Path->IsValid()
			                           ? Path->GetPathLength()
			                           : FVector::Dist(HumanCharacter->GetActorLocation(), Destination);
			MoveDeadline = Now + FMath::Max(4.0f, Distance / FMath::Max(1.0f, HumanCharacter->GetPatrolSpeed()) + 3.0f);
			return;
		}

		// 후보 선택 이동 요청 실패 또는 이미 도착한 지점이면
		// 잠시 관찰한 뒤 다시 시도한다.
		// 판단할 때마다 길찾기를 요청하는 것을 막는다.
		SearchFacingYaw = HumanCharacter->GetActorRotation().Yaw;
		NextSearchPointTime = Now + FMath::Max(0.1f, SearchPointWaitTime);
	}

	// 4. 이동하지 않는 동안에는 기존처럼 좌우를 살핀다.
	// 시선 방향은 적의 위치와 기억한 방향으로 계산한다.
	const float Sweep = FMath::Sin(static_cast<float>(Now - SearchStartedAt) * 1.6f) * 65.0f;

	const FVector Direction = FRotator(0.0f, SearchFacingYaw + Sweep, 0.0f).Vector();

	SetFocalPoint(HumanCharacter->GetActorLocation() + Direction * 400.0f, EAIFocusPriority::Gameplay);
}