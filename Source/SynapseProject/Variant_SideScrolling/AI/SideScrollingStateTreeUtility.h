// 파일 역할: 횡스크롤 상태 트리에서 플레이어를 찾고 거리가 충분히 가까운지 갱신하는 작업이다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 StateTree에서 플레이어 조회와 거리 판정을 갱신한다.
// 연결해서 읽기: Context.GetInstanceData로 실행 데이터를 참조하고 인덱스 0의 Pawn을 TargetPlayer에 기록한다.
// 구분할 점: NPC/Controller/TargetPlayer는 UPROPERTY의 TObjectPtr다. 참조 데이터 갱신은 같은 실행 인스턴스에 남는다.
// UE 구조체 선언: USTRUCT/GENERATED_BODY는 StateTree가 구조체 타입과 반영된 실행 데이터를 다룰 수 있게 한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// 포인터 읽기: TObjectPtr<T>는 객체 참조를 감싼 타입이다. UPROPERTY와 함께 추적되며 .Get()은 T* 접근을 제공한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"

#include "SideScrollingStateTreeUtility.generated.h"

class AAIController;

// ==================================================
// StateTree 플레이어 조회와 거리 판정
// Context.GetInstanceData로 실행 데이터를 참조하고 인덱스 0의 Pawn을 TargetPlayer에 기록한다.
// ==================================================
/** 플레이어 조회 작업의 상태 트리 인스턴스 데이터. */
USTRUCT()
struct FStateTreeGetPlayerInstanceData
{
	GENERATED_BODY()

	/** 이 작업을 소유한 NPC. */
	UPROPERTY(VisibleAnywhere, Category = "Context")
	TObjectPtr<APawn> NPC;

	/** 찾은 플레이어 폰을 보관한다. */
	UPROPERTY(VisibleAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	/** 찾은 플레이어 폰을 보관한다. */
	UPROPERTY(VisibleAnywhere, Category = "Output")
	TObjectPtr<APawn> TargetPlayer;

	/** 대상이 유효하다고 볼 만큼 가까운지 나타낸다. */
	UPROPERTY(VisibleAnywhere, Category = "Output")
	bool bValidTarget = false;

	/** 유효 대상으로 간주할 최대 거리. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = 0, ClampMax = 10000, Units = "cm"))
	float RangeMax = 1000.0f;
};

/** 플레이어가 조종하는 캐릭터를 얻는 상태 트리 작업. */
USTRUCT(meta = (DisplayName = "Get Player", Category = "Side Scrolling"))
struct FStateTreeGetPlayerTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** 올바른 인스턴스 데이터 구조체를 사용하도록 지정한다. */
	using FInstanceDataType = FStateTreeGetPlayerInstanceData;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FInstanceDataType::StaticStruct();
	}

	/** 소유 상태가 활성 상태인 동안 실행된다. */
	virtual EStateTreeRunStatus Tick(
		FStateTreeExecutionContext& Context, const float DeltaTime) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	                             const IStateTreeBindingLookup& BindingLookup,
	                             EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // 에디터 전용 코드 끝.
};
