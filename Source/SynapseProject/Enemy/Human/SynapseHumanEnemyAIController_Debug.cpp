// 파일 역할: 개발자가 인간 AI의 상태·의심도·시야와 단서 위치를 확인하는 표시만 담당한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"

// 기능: 개발용 상태/의심 게이지와 시야/기억 위치를 표시한다. 감지 결과 자체는 바꾸지 않는다.
void ASynapseHumanEnemyAIController::DrawPerceptionDebug() const
{
	const FVector Origin = HumanCharacter->GetPawnViewLocation();
	FColor Color = FColor::Green;
	if (CurrentState == ESynapseHumanAIState::Chase)
		Color = FColor::Red;
	else if (CurrentState == ESynapseHumanAIState::Investigate)
		Color = FColor::Yellow;
	else if (CurrentState == ESynapseHumanAIState::Search)
		Color = FColor::Orange;
	else if (CurrentState == ESynapseHumanAIState::Suspicious)
	{
		Color = FColor::Cyan;
	}
	else if (CurrentState == ESynapseHumanAIState::MeleeWindup)
		Color = FColor::Magenta;
	else if (CurrentState == ESynapseHumanAIState::MeleeRecovery)
		Color = FColor::Silver;
	const float Lifetime = FMath::Max(0.05f, DecisionInterval) + 0.05f;

	// 행동 상태, 의심도, 실제 시야 접촉을 함께 표시한다.
	// 셋을 비교하면 왜 추적하거나 순찰로 돌아가는지 확인할 수 있다.
	// %.0f는 소수점 없는 숫자, %%는 실제 % 문자다. 0.4는 40%로 표시된다.
	const FString DebugText =
	    FString::Printf(TEXT("%s | Suspicion %.0f%% | Sight %s"), *UEnum::GetValueAsString(CurrentState),
	                    SuspicionLevel * 100.0f, bHasVisualContact ? TEXT("Yes") : TEXT("No"));

	// 적 머리 위에 개발용 정보를 표시한다. Lifetime 뒤에는 지워지고 다음 판단 때 갱신된다.
	DrawDebugString(GetWorld(), HumanCharacter->GetActorLocation() + FVector(0.0f, 0.0f, 130.0f), DebugText, nullptr,
	                Color, Lifetime, true);
	for (const float Sign : {-1.0f, 1.0f})
	{
		const FVector Edge =
		    HumanCharacter->GetActorForwardVector().RotateAngleAxis(Sign * SightHalfAngle, FVector::UpVector);
		DrawDebugLine(GetWorld(), Origin, Origin + Edge * SightRadius, Color, false, Lifetime);
	}
	if (bHasKnownLocation)
	{
		DrawDebugSphere(GetWorld(), LastKnownLocation, 35.0f, 12, Color, false, Lifetime);
		DrawDebugLine(GetWorld(), Origin, LastKnownLocation, Color, false, Lifetime);
	}
}