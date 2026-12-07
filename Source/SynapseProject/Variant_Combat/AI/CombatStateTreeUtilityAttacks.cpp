// 파일 역할: 전투 예제 StateTree의 연속 공격·차지 공격 작업과 이벤트 수명 관리.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 StateTree의 조건·작업과 각 실행 인스턴스 데이터를 정의한다.
// 연결해서 읽기: AI 작업은 적의 공격/착지 delegate를 기다리고, 초점·속도·플레이어 조회 작업은 Context의 데이터를 사용한다.
// 구분할 점: 노드 정의 this와 실행마다 달라지는 InstanceData를 구분한다. 실제 상태 배치와 데이터 바인딩은 자산 영역이다.
// 구현 읽기: 공격 작업 전용 cpp: EnterState에서 적 완료 delegate를 연결하고 공격을 시작하며 ExitState에서 해제한다.
// 구현 읽기: lambda가 캡처하는 MakeWeakExecutionContext 결과는 실행 컨텍스트의 약한 참조다. Context의 지역 주소를 계속 보관하지 않는다.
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
// 콤보 공격 작업과 완료 대기
// AI 작업은 적의 공격/착지 delegate를 기다리고, 초점·속도·플레이어 조회 작업은 Context의 데이터를 사용한다.
// ==================================================
// 기능: 소유 상태에 진입할 때 실행된다.
EStateTreeRunStatus FStateTreeComboAttackTask::EnterState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태에서 새로 진입했는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// 공격 완료 알림에 연결한다.
		InstanceData.Character->OnAttackCompleted.BindLambda(
			// 학습 포인트: lambda 수명: 실행 컨텍스트의 약한 핸들을 값으로 캡처한다. 함수가 끝난 뒤의 지역 Context& 주소를 캡처하는 형태가 아니다.
			[WeakContext = Context.MakeWeakExecutionContext()]()
			{
				WeakContext.FinishTask(EStateTreeFinishTaskType::Succeeded);
			});

		// 캐릭터에 연속 공격을 요청한다.
		InstanceData.Character->DoAIComboAttack();
	}

	return EStateTreeRunStatus::Running;
}

// 기능: 소유 상태를 종료할 때 실행된다.
void FStateTreeComboAttackTask::ExitState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태에서 새로 진입했는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// 공격 완료 알림 연결을 해제한다.
		// 학습 포인트: 작업 종료: 상태가 바뀌면 콜백 연결을 해제하여 이미 끝난 작업의 완료 처리로 이어지지 않게 한다.
		InstanceData.Character->OnAttackCompleted.Unbind();
	}
}

#if WITH_EDITOR
// 기능: 에디터에 표시할 설명 문자열을 제공한다.
FText FStateTreeComboAttackTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
                                                const IStateTreeBindingLookup& BindingLookup,
                                                EStateTreeNodeFormatting Formatting
                                                /** 기본 형식 참고: EStateTreeNodeFormatting::Text */) const
{
	return FText::FromString("<b>Do Combo Attack</b>");
}
#endif // 에디터 전용 코드 끝.

////////////////////////////////////////////////////////////////////

// ==================================================
// 차지 공격 작업과 완료 대기
// 적 차지 공격의 delegate 연결·시작·상태 종료 해제를 처리한다.
// ==================================================
// 기능: 소유 상태에 진입할 때 실행된다.
EStateTreeRunStatus FStateTreeChargedAttackTask::EnterState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태에서 새로 진입했는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// 공격 완료 알림에 연결한다.
		InstanceData.Character->OnAttackCompleted.BindLambda(
			[WeakContext = Context.MakeWeakExecutionContext()]()
			{
				WeakContext.FinishTask(EStateTreeFinishTaskType::Succeeded);
			});

		// 캐릭터에 차지 공격을 요청한다.
		InstanceData.Character->DoAIChargedAttack();
	}

	return EStateTreeRunStatus::Running;
}

// 기능: 소유 상태를 종료할 때 실행된다.
void FStateTreeChargedAttackTask::ExitState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태에서 새로 진입했는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// 공격 완료 알림 연결을 해제한다.
		InstanceData.Character->OnAttackCompleted.Unbind();
	}
}

#if WITH_EDITOR
// 기능: 에디터에 표시할 설명 문자열을 제공한다.
FText FStateTreeChargedAttackTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
                                                  const IStateTreeBindingLookup& BindingLookup,
                                                  EStateTreeNodeFormatting Formatting
                                                  /** 기본 형식 참고: EStateTreeNodeFormatting::Text */) const
{
	return FText::FromString("<b>Do Charged Attack</b>");
}
#endif // 에디터 전용 코드 끝.
