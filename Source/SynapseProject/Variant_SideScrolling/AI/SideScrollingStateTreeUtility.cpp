// 파일 역할: 횡스크롤 상태 트리에서 플레이어를 찾고 거리가 충분히 가까운지 갱신하는 작업이다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 StateTree에서 플레이어 조회와 거리 판정을 갱신한다.
// 연결해서 읽기: Context.GetInstanceData로 실행 데이터를 참조하고 인덱스 0의 Pawn을 TargetPlayer에 기록한다.
// 구분할 점: NPC/Controller/TargetPlayer는 UPROPERTY의 TObjectPtr다. 참조 데이터 갱신은 같은 실행 인스턴스에 남는다.
// 참조 읽기: Context.GetInstanceData(*this)의 *this는 노드 객체를 역참조하여 넘기고, 결과 &는 실행 데이터 원본을 가리킨다.


#include "SideScrollingStateTreeUtility.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeExecutionTypes.h"
#include "AIController.h"
#include "Kismet/GameplayStatics.h"

// ==================================================
// StateTree 플레이어 조회와 거리 판정
// Context.GetInstanceData로 실행 데이터를 참조하고 인덱스 0의 Pawn을 TargetPlayer에 기록한다.
// ==================================================
// 기능: 소유 상태가 활성 상태인 동안 실행된다.
EStateTreeRunStatus FStateTreeGetPlayerTask::Tick(
	FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	// 이 실행 인스턴스의 데이터를 가져온다.
	// 학습 포인트: 원본 데이터: &로 실행 인스턴스를 받아 TargetPlayer와 bValidTarget 출력을 기록한다. 노드 정의의 멤버 값을 바꾸는 코드가 아니다.
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	// 플레이어 폰을 대상으로 지정한다.
	InstanceData.TargetPlayer = UGameplayStatics::GetPlayerPawn(InstanceData.Controller.Get(), 0);

	// NPC와 대상이 모두 유효한지 확인한다.
	if (IsValid(InstanceData.TargetPlayer) && IsValid(InstanceData.NPC))
	{
		InstanceData.bValidTarget =
			FVector::Distance(InstanceData.NPC->GetActorLocation(),
			                  InstanceData.TargetPlayer->GetActorLocation()) < InstanceData.RangeMax;
	}

	return EStateTreeRunStatus::Running;
}

#if WITH_EDITOR
// 기능: 에디터에 표시할 플레이어 조회 작업의 설명을 만든다. 게임 실행 판단과는 별개다.
FText FStateTreeGetPlayerTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
                                              const IStateTreeBindingLookup& BindingLookup,
                                              EStateTreeNodeFormatting Formatting
                                              /** 기본 형식 참고: EStateTreeNodeFormatting::Text */) const
{
	return FText::FromString("<b>Get Player</b>");
}
#endif // 에디터 전용 코드 끝.
