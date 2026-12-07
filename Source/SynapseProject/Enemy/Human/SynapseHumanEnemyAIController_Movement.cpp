// 파일 역할: 순찰과 마지막 단서/목격 지점까지의 이동·재시도·시간 제한을 관리한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Engine/World.h"

// 기능: 새 단서를 기억하고 조사 목적지·시간 제한·초점을 설정한다.
void ASynapseHumanEnemyAIController::BeginInvestigation(const FVector& Location)
{
	bPursuingLastSeenLocation = false;
	const bool bNewDestination =
	    !bHasKnownLocation || FVector::DistSquared(LastKnownLocation, Location) > FMath::Square(75.0f);
	LastKnownLocation = Location;
	bHasKnownLocation = true;
	SetHumanState(ESynapseHumanAIState::Investigate);
	if (bNewDestination)
	{
		bMovementRequested = false;
	}
	InvestigationDeadline = GetWorld()->GetTimeSeconds() + FMath::Max(1.0f, InvestigationTimeout);
	SetFocalPoint(LastKnownLocation, EAIFocusPriority::Gameplay);
}

// 기능: 발견 후 놓친 대상의 마지막 목격 위치로 달려가며 우회 경로에 맞춰 제한시간을 확보한다.
void ASynapseHumanEnemyAIController::BeginLastSeenPursuit()
{
	if (!HumanCharacter.IsValid() || !GetWorld() || !bHasKnownLocation)
		return;
	// 시야를 잃은 순간 저장한 위치만 사용한다. 숨은 플레이어의 현재 위치를 읽지 않는다.
	BeginInvestigation(LastKnownLocation);
	bPursuingLastSeenLocation = true;
	HumanCharacter->GetCharacterMovement()->MaxWalkSpeed = HumanCharacter->GetChaseSpeed();
	// 직선 거리보다 우회 경로가 길 수 있다. 경로 길이에 따라 추적 시간을 확보한다.
	const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
	    GetWorld(), HumanCharacter->GetActorLocation(), LastKnownLocation, HumanCharacter.Get());
	const float TravelDistance = Path && Path->IsValid() && !Path->IsPartial()
	                                 ? Path->GetPathLength()
	                                 : FVector::Dist(HumanCharacter->GetActorLocation(), LastKnownLocation);
	const double TravelTime = TravelDistance / FMath::Max(1.0f, HumanCharacter->GetChaseSpeed());
	InvestigationDeadline =
	    GetWorld()->GetTimeSeconds() + FMath::Max(static_cast<double>(InvestigationTimeout), TravelTime + 8.0);
	NextMoveRequestTime = 0.0;
}

// 기능: 배치된 순찰 좌표를 순서대로 사용하거나 시작점 주변의 도달 가능한 지점을 선택한다.
bool ASynapseHumanEnemyAIController::ChoosePatrolLocation(FVector& OutLocation)
{
	if (!HumanCharacter->PatrolLocations.IsEmpty())
	{
		PatrolIndex %= HumanCharacter->PatrolLocations.Num();
		OutLocation = HumanCharacter->PatrolLocations[PatrolIndex++];
		return !OutLocation.ContainsNaN();
	}
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Reachable;
	if (Navigation && Navigation->GetRandomReachablePointInRadius(
	                      PatrolOrigin, FMath::Max(100.0f, HumanCharacter->PatrolRadius), Reachable))
	{
		OutLocation = Reachable.Location;
		return true;
	}
	return false;
}

// 기능: 목적지와 이동 요청 결과를 기록하며 경로 탐색은 엔진에 맡긴다.
bool ASynapseHumanEnemyAIController::RequestLocationMove(const FVector& Location, float AcceptanceRadius)
{
	LastMoveDestination = Location;
	const EPathFollowingRequestResult::Type Result =
	    MoveToLocation(Location, AcceptanceRadius, true, true, true, false, nullptr, false);
	bMovementRequested = Result == EPathFollowingRequestResult::RequestSuccessful;
	return bMovementRequested;
}

// 기능: 이동 완료·대기·다음 순찰 목적지 요청을 처리하고 실패 시 재시도 간격을 둔다.
void ASynapseHumanEnemyAIController::UpdatePatrol(double Now)
{
	if (bMovementRequested)
	{
		if (GetMoveStatus() != EPathFollowingStatus::Idle && Now < MoveDeadline)
		{
			return;
		}
		StopMovement();
		bMovementRequested = false;
		NextPatrolTime = Now + FMath::Max(0.2f, HumanCharacter->PatrolWaitTime);
	}
	if (Now < NextPatrolTime)
	{
		return;
	}
	FVector Destination;
	if (ChoosePatrolLocation(Destination) && RequestLocationMove(Destination, ArrivalRadius))
	{
		MoveDeadline = Now + 20.0;
	}
	else
	{
		// NavMesh가 없거나 지점이 막혀 있어도 매 틱 새 길찾기를 요청하지 않는다.
		NextPatrolTime = Now + FMath::Max(1.0f, HumanCharacter->PatrolWaitTime);
	}
}

// 기능: 단서 도착/시간 초과를 판정하고 목격 위치 추적 실패는 재시도한 뒤 수색으로 넘긴다.
void ASynapseHumanEnemyAIController::UpdateInvestigation(double Now)
{
	if (!bHasKnownLocation || Now >= InvestigationDeadline)
	{
		BeginSearch();
		return;
	}
	if (bPursuingLastSeenLocation)
	{
		// 이동이 Idle이 됐다고 도착한 것은 아니다. 실제 거리도 확인한다.
		const FVector Position = HumanCharacter->GetActorLocation();
		const float Radius =
		    FMath::Max(10.0f, ArrivalRadius) + HumanCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius() + 20.0f;
		if (FVector::DistSquared2D(Position, LastKnownLocation) <= FMath::Square(Radius) &&
		    FMath::Abs(Position.Z - LastKnownLocation.Z) <= 120.0f)
		{
			BeginSearch();
			return;
		}
		if (GetMoveStatus() != EPathFollowingStatus::Idle && bMovementRequested)
			return;
		// 중단된 경로는 잠시 뒤 다시 요청한다. 사소한 이동 실패로 즉시 수색하지 않는다.
		if (Now >= NextMoveRequestTime)
		{
			RequestLocationMove(LastKnownLocation, ArrivalRadius);
			NextMoveRequestTime = Now + 0.8;
		}
		return;
	}
	if (bMovementRequested)
	{
		if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			BeginSearch();
		}
	}
	else if (!RequestLocationMove(LastKnownLocation, ArrivalRadius))
	{
		// 도착했거나 접근할 수 없는 단서이면 현재 자리에서 수색한다.
		BeginSearch();
	}
}