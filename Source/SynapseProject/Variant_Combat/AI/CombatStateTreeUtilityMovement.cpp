// 파일 역할: 전투 예제 StateTree의 착지 대기·주시 방향·이동 속도 작업.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 StateTree의 조건·작업과 각 실행 인스턴스 데이터를 정의한다.
// 연결해서 읽기: AI 작업은 적의 공격/착지 delegate를 기다리고, 초점·속도·플레이어 조회 작업은 Context의 데이터를 사용한다.
// 구분할 점: 노드 정의 this와 실행마다 달라지는 InstanceData를 구분한다. 실제 상태 배치와 데이터 바인딩은 자산 영역이다.
// 구현 읽기: 이동/주시 작업 전용 cpp: 착지 이벤트 대기, 액터/위치 초점 설정·해제, 최대 이동 속도 설정을 수행한다.
// 구현 읽기: GetInstanceData가 반환한 참조는 실행 데이터다. Controller/Character 포인터와 FaceLocation 값의 역할을 구분한다.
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
// 착지 작업과 완료 대기
// AI 작업은 적의 공격/착지 delegate를 기다리고, 초점·속도·플레이어 조회 작업은 Context의 데이터를 사용한다.
// ==================================================
// 기능: 소유 상태에 진입할 때 실행된다.
EStateTreeRunStatus FStateTreeWaitForLandingTask::EnterState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태에서 새로 진입했는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// 적의 착지 알림에 연결한다.
		InstanceData.Character->OnEnemyLanded.BindLambda([WeakContext = Context.MakeWeakExecutionContext()]()
		{
			WeakContext.FinishTask(EStateTreeFinishTaskType::Succeeded);
		});
	}

	return EStateTreeRunStatus::Running;
}

// 기능: 소유 상태를 종료할 때 실행된다.
void FStateTreeWaitForLandingTask::ExitState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태에서 새로 진입했는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// 적의 착지 알림 연결을 해제한다.
		InstanceData.Character->OnEnemyLanded.Unbind();
	}
}

#if WITH_EDITOR
// 기능: 에디터에 표시할 설명 문자열을 제공한다.
FText FStateTreeWaitForLandingTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
                                                   const IStateTreeBindingLookup& BindingLookup,
                                                   EStateTreeNodeFormatting Formatting
                                                   /** 기본 형식 참고: EStateTreeNodeFormatting::Text */) const
{
	return FText::FromString("<b>Wait for Landing</b>");
}
#endif // 에디터 전용 코드 끝.

////////////////////////////////////////////////////////////////////

// ==================================================
// 액터·위치 초점 설정과 해제
// 상태 진입에서 AI 초점을 지정하고 상태 종료 시 초점을 정리한다.
// ==================================================
// 기능: 소유 상태에 진입할 때 실행된다.
EStateTreeRunStatus FStateTreeFaceActorTask::EnterState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태에서 새로 진입했는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// AI 컨트롤러의 주시 대상을 설정한다.
		InstanceData.Controller->SetFocus(InstanceData.ActorToFaceTowards);
	}

	return EStateTreeRunStatus::Running;
}

// 기능: 소유 상태를 종료할 때 실행된다.
void FStateTreeFaceActorTask::ExitState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태로 전환되어 나가는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// AI 컨트롤러의 주시 대상을 해제한다.
		InstanceData.Controller->ClearFocus(EAIFocusPriority::Gameplay);
	}
}

#if WITH_EDITOR
// 기능: 에디터에 표시할 설명 문자열을 제공한다.
FText FStateTreeFaceActorTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
                                              const IStateTreeBindingLookup& BindingLookup,
                                              EStateTreeNodeFormatting Formatting
                                              /** 기본 형식 참고: EStateTreeNodeFormatting::Text */) const
{
	return FText::FromString("<b>Face Towards Actor</b>");
}
#endif // 에디터 전용 코드 끝.

////////////////////////////////////////////////////////////////////

// 기능: 소유 상태에 진입할 때 실행된다.
EStateTreeRunStatus FStateTreeFaceLocationTask::EnterState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태에서 새로 진입했는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// AI 컨트롤러의 주시 대상을 설정한다.
		InstanceData.Controller->SetFocalPoint(InstanceData.FaceLocation);
	}

	return EStateTreeRunStatus::Running;
}

// 기능: 소유 상태를 종료할 때 실행된다.
void FStateTreeFaceLocationTask::ExitState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태로 전환되어 나가는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// AI 컨트롤러의 주시 대상을 해제한다.
		InstanceData.Controller->ClearFocus(EAIFocusPriority::Gameplay);
	}
}

#if WITH_EDITOR
// 기능: 에디터에 표시할 설명 문자열을 제공한다.
FText FStateTreeFaceLocationTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
                                                 const IStateTreeBindingLookup& BindingLookup,
                                                 EStateTreeNodeFormatting Formatting
                                                 /** 기본 형식 참고: EStateTreeNodeFormatting::Text */) const
{
	return FText::FromString("<b>Face Towards Location</b>");
}
#endif // 에디터 전용 코드 끝.

////////////////////////////////////////////////////////////////////

// ==================================================
// 캐릭터 최대 속도 설정
// 작업 입력 속도를 CharacterMovement의 MaxWalkSpeed에 기록한다.
// ==================================================
// 기능: 소유 상태에 진입할 때 실행된다.
EStateTreeRunStatus FStateTreeSetCharacterSpeedTask::EnterState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// 다른 상태에서 새로 진입했는지 확인한다.
	if (Transition.ChangeType == EStateTreeStateChangeType::Changed)
	{
		// 이 실행 인스턴스의 데이터를 가져온다.
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

		// 캐릭터의 최대 지상 이동 속도를 설정한다.
		InstanceData.Character->GetCharacterMovement()->MaxWalkSpeed = InstanceData.Speed;
	}

	return EStateTreeRunStatus::Running;
}

#if WITH_EDITOR
// 기능: 에디터에 표시할 설명 문자열을 제공한다.
FText FStateTreeSetCharacterSpeedTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
                                                      const IStateTreeBindingLookup& BindingLookup,
                                                      EStateTreeNodeFormatting Formatting
                                                      /** 기본 형식 참고: EStateTreeNodeFormatting::Text */) const
{
	return FText::FromString("<b>Set Character Speed</b>");
}
#endif // 에디터 전용 코드 끝.
