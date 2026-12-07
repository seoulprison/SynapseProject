// 파일 역할: 전투 예제 StateTree의 플레이어 대상 정보 갱신 작업.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 StateTree의 조건·작업과 각 실행 인스턴스 데이터를 정의한다.
// 연결해서 읽기: AI 작업은 적의 공격/착지 delegate를 기다리고, 초점·속도·플레이어 조회 작업은 Context의 데이터를 사용한다.
// 구분할 점: 노드 정의 this와 실행마다 달라지는 InstanceData를 구분한다. 실제 상태 배치와 데이터 바인딩은 자산 영역이다.
// 구현 읽기: 대상 조회 전용 cpp: 매 Tick 플레이어 캐릭터를 찾고 위치·거리를 실행 인스턴스 데이터에 기록한다.
// 구현 읽기: TargetPlayerCharacter는 기존 Pawn을 Cast한 참조다. 위치 FVector와 거리 float는 복사한 값이다.
// 참조 읽기: Context.GetInstanceData(*this)의 *this는 노드 객체를 역참조하여 넘기고, 결과 &는 실행 데이터 원본을 가리킨다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.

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
// 플레이어 위치·거리 출력 갱신
// AI 작업은 적의 공격/착지 delegate를 기다리고, 초점·속도·플레이어 조회 작업은 Context의 데이터를 사용한다.
// ==================================================
// 기능: 소유 상태가 활성 상태인 동안 실행된다.
EStateTreeRunStatus FStateTreeGetPlayerInfoTask::Tick(
	FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	// 이 실행 인스턴스의 데이터를 가져온다.
	// 학습 포인트: 역참조/참조: *this로 현재 작업 노드를 전달한다. 반환된 &를 수정하므로 같은 실행의 출력 데이터가 갱신된다.
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	// 첫 로컬 플레이어가 조종하는 캐릭터를 얻는다.
	InstanceData.TargetPlayerCharacter =
		Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(InstanceData.Character, 0));

	// 유효한 대상이 있는지 확인한다.
	if (InstanceData.TargetPlayerCharacter)
	{
		// 마지막으로 확인한 위치를 갱신한다.
		InstanceData.TargetPlayerLocation = InstanceData.TargetPlayerCharacter->GetActorLocation();
	}

	// 대상까지의 거리를 갱신한다.
	InstanceData.DistanceToTarget =
		FVector::Distance(InstanceData.TargetPlayerLocation, InstanceData.Character->GetActorLocation());

	return EStateTreeRunStatus::Running;
}

#if WITH_EDITOR
// 기능: 에디터에 표시할 설명 문자열을 제공한다.
FText FStateTreeGetPlayerInfoTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
                                                  const IStateTreeBindingLookup& BindingLookup,
                                                  EStateTreeNodeFormatting Formatting
                                                  /** 기본 형식 참고: EStateTreeNodeFormatting::Text */) const
{
	return FText::FromString("<b>Get Player Info</b>");
}
#endif // 에디터 전용 코드 끝.
