// 학습 안내: 같은 ASynapseEnemyAIController의 거리·수평 시야각·가시선 검사 구현.
// 함께 읽기: Docs/Study/06_Enemy_AI_KO.md (실제 호출 흐름과 확인 문제).
// 파일 역할: 일반 적의 거리·수평 시야각·장애물 기반 플레이어 감지 조건을 계산한다.
#include "Enemy/Common/AI/SynapseEnemyAIController.h"
#include "GameFramework/Pawn.h"

// ==================================================
// 첫 발견의 거리·시야·가시선 검사
// 기존 대상 Actor가 발견 범위와 수평 시야 및 엔진 가시선 조건을 만족하는지 검사한다.
// ==================================================
// 기능: 감지 조건: 거리 제곱으로 범위를 검사하고, 수평 방향의 내적으로 시야각을 검사한 뒤 장애물 시야 검사를 수행한다.
// 호출: 아직 추적 대상이 없는 UpdateChase. 거리 → 수평 방향 내적 → 엔진 LineOfSightTo 순서로 검사한다.
// Target은 빌린 Actor 포인터다. const 함수는 이 컨트롤러의 일반 멤버를 변경하지 않는다.
bool ASynapseEnemyAIController::CanSeeTarget(AActor* Target) const
{
	const APawn* ControlledPawn = GetPawn();

	if (!IsValid(ControlledPawn) || !IsValid(Target) || Target == ControlledPawn)
	{
		return false;
	}

	const FVector ToTarget = Target->GetActorLocation() - ControlledPawn->GetActorLocation();

	// 1. 감지거리 확인
	const float Radius = FMath::Max(SightRadius, 0.0f);

	if (ToTarget.SizeSquared() > FMath::Square(Radius))
	{
		return false;
	}

	// 2. 수평 방향의 시야각 확인
	const FVector DirectionToTarget = ToTarget.GetSafeNormal2D();

	const FVector ForwardDirection = ControlledPawn->GetActorForwardVector().GetSafeNormal2D();

	// 수평 위치가 같다면 각도 검사는 생략
	if (!DirectionToTarget.IsNearlyZero())
	{
		const float Dot = FVector::DotProduct(ForwardDirection, DirectionToTarget);

		const float HalfAngle = FMath::Clamp(SightHalfAngle, 0.0f, 180.0f);

		const float MinimumDot = FMath::Cos(FMath::DegreesToRadians(HalfAngle));

		if (Dot < MinimumDot)
		{
			return false;
		}
	}

	// 3. 장애물에 가려지는 지 확인
	return LineOfSightTo(Target);
}