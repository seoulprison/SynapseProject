// 파일 역할: 전투 예제 StateTree의 지상·위험 감지 조건.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 StateTree의 조건·작업과 각 실행 인스턴스 데이터를 정의한다.
// 연결해서 읽기: AI 작업은 적의 공격/착지 delegate를 기다리고, 초점·속도·플레이어 조회 작업은 Context의 데이터를 사용한다.
// 구분할 점: 노드 정의 this와 실행마다 달라지는 InstanceData를 구분한다. 실제 상태 배치와 데이터 바인딩은 자산 영역이다.
// 참조 읽기: Context.GetInstanceData(*this)의 *this는 노드 객체를 역참조하여 넘기고, 결과 &는 실행 데이터 원본을 가리킨다.

#include "CombatStateTreeUtility.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeExecutionTypes.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AIController.h"
#include "CombatEnemy.h"
#include "Kismet/GameplayStatics.h"
#include "StateTreeAsyncExecutionContext.h"

// ==================================================
// 접지·위험 조건과 실행 데이터
// AI 작업은 적의 공격/착지 delegate를 기다리고, 초점·속도·플레이어 조회 작업은 Context의 데이터를 사용한다.
// ==================================================
// 기능: 상태 트리 조건을 평가한다.
bool FStateTreeCharacterGroundedCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	// 캐릭터가 현재 지상에 있는지 확인한다.
	bool bCondition = InstanceData.Character->GetMovementComponent()->IsMovingOnGround();

	return InstanceData.bMustBeOnAir ? !bCondition : bCondition;
}

#if WITH_EDITOR
// 기능: 에디터에 표시할 설명 문자열을 제공한다.
FText FStateTreeCharacterGroundedCondition::GetDescription(const FGuid& ID,
                                                           FStateTreeDataView InstanceDataView,
                                                           const IStateTreeBindingLookup& BindingLookup,
                                                           EStateTreeNodeFormatting Formatting
                                                           /** 기본 형식 참고: EStateTreeNodeFormatting::Text */) const
{
	return FText::FromString("<b>Is Character Grounded</b>");
}
#endif // 에디터 전용 코드 끝.

////////////////////////////////////////////////////////////////////

// ==================================================
// 최근 위험과 시야각 조건
// 마지막 위험 시각의 허용 범위와 전방 내적을 검사하고 에디터 설명을 제공한다.
// ==================================================
// 기능: 상태 트리 조건을 평가한다.
bool FStateTreeIsInDangerCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	// 유효한 적 캐릭터가 있는지 확인한다.
	if (InstanceData.Character)
	{
		// 마지막 위험 감지가 반응 가능한 시간 범위 안인지 확인한다.
		const float ReactionDelta = InstanceData.Character->GetWorld()->GetTimeSeconds() -
			InstanceData.Character->GetLastDangerTime();

		if (ReactionDelta < InstanceData.MaxReactionTime && ReactionDelta > InstanceData.MinReactionTime)
		{
			// 방향 내적으로 위험 위치가 캐릭터의 감지 원뿔 안에 있는지 판단한다.
			const FVector DangerDir =
				(InstanceData.Character->GetLastDangerLocation() - InstanceData.Character->GetActorLocation())
				.GetSafeNormal2D();

			const float DangerDot =
				FVector::DotProduct(DangerDir, InstanceData.Character->GetActorForwardVector());
			const float ConeAngleCos = FMath::Cos(FMath::DegreesToRadians(InstanceData.DangerSightConeAngle));

			return DangerDot > ConeAngleCos;
		}
	}

	return false;
}

#if WITH_EDITOR
// 기능: 에디터에 표시할 설명 문자열을 제공한다.
FText FStateTreeIsInDangerCondition::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
                                                    const IStateTreeBindingLookup& BindingLookup,
                                                    EStateTreeNodeFormatting Formatting
                                                    /** 기본 형식 참고: EStateTreeNodeFormatting::Text */) const
{
	return FText::FromString("<b>Is Character In Danger</b>");
}
#endif // 에디터 전용 코드 끝.
