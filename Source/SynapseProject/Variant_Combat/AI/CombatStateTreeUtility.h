// 파일 역할: 전투 예제의 상태 트리 조건·작업 모음. 진입 시 이벤트를 연결하고 종료 시 해제하며, 비동기 공격과 착지를 상태 트리 결과로 연결한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 StateTree의 조건·작업과 각 실행 인스턴스 데이터를 정의한다.
// 연결해서 읽기: AI 작업은 적의 공격/착지 delegate를 기다리고, 초점·속도·플레이어 조회 작업은 Context의 데이터를 사용한다.
// 구분할 점: 노드 정의 this와 실행마다 달라지는 InstanceData를 구분한다. 실제 상태 배치와 데이터 바인딩은 자산 영역이다.
// UE 구조체 선언: USTRUCT/GENERATED_BODY는 StateTree가 구조체 타입과 반영된 실행 데이터를 다룰 수 있게 한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// 포인터 읽기: TObjectPtr<T>는 객체 참조를 감싼 타입이다. UPROPERTY와 함께 추적되며 .Get()은 T* 접근을 제공한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "StateTreeConditionBase.h"

#include "CombatStateTreeUtility.generated.h"

class ACharacter;
class AAIController;
class ACombatEnemy;

// ==================================================
// 접지·위험 조건과 실행 데이터
// AI 작업은 적의 공격/착지 delegate를 기다리고, 초점·속도·플레이어 조회 작업은 Context의 데이터를 사용한다.
// ==================================================
/** 캐릭터 지상 여부 조건에 사용하는 상태 트리 인스턴스 데이터. */
USTRUCT()
struct FStateTreeCharacterGroundedConditionInstanceData
{
	GENERATED_BODY()

	/** 지상 여부를 확인할 캐릭터. */
	UPROPERTY(EditAnywhere, Category = "Context")
	ACharacter* Character;

	/** 참이면 지상에 없을 때 조건이 성립하도록 결과를 반전한다. */
	UPROPERTY(EditAnywhere, Category = "Condition")
	bool bMustBeOnAir = false;
};

// 학습 포인트: StateTree에 이 실행 데이터의 초기화·복사·소멸 특성을 알리는 선언이다. 실제 노드 바인딩이나 실행 함수를 대신하지 않는다.
UE_STATETREE_ZEROED_TRIVIALLY_COPIED_NO_DESTRUCTOR_INSTANCEDATA(
	FStateTreeCharacterGroundedConditionInstanceData);

/** 캐릭터가 지상에 있는지 확인하는 상태 트리 조건. */
USTRUCT(DisplayName = "Character is Grounded")
struct FStateTreeCharacterGroundedCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	/** 인스턴스 데이터 타입을 지정한다. */
	using FInstanceDataType = FStateTreeCharacterGroundedConditionInstanceData;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FInstanceDataType::StaticStruct();
	}

	/** 기본 생성자. */
	FStateTreeCharacterGroundedCondition() = default;

	/** 상태 트리 조건을 평가한다. */
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;

#if WITH_EDITOR

	/** 에디터에 표시할 설명 문자열을 제공한다. */
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	                             const IStateTreeBindingLookup& BindingLookup,
	                             EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};

////////////////////////////////////////////////////////////////////

/** 위험 감지 조건에 사용하는 상태 트리 인스턴스 데이터. */
USTRUCT()
struct FStateTreeIsInDangerConditionInstanceData
{
	GENERATED_BODY()

	/** 위험 여부를 확인할 캐릭터. */
	UPROPERTY(EditAnywhere, Category = "Context")
	ACombatEnemy* Character;

	/** 위험 이벤트에 반응하기 전 최소 대기 시간. */
	UPROPERTY(EditAnywhere, Category = "Parameters", meta = (Units = "s"))
	float MinReactionTime = 0.35f;

	/** 이 시간이 지나면 오래된 위험 이벤트로 보고 무시한다. */
	UPROPERTY(EditAnywhere, Category = "Parameters", meta = (Units = "s"))
	float MaxReactionTime = 0.75f;

	/** 다가오는 위험의 시야 감지 반각. 단위는 도다. */
	UPROPERTY(EditAnywhere, Category = "Parameters", meta = (Units = "degrees"))
	float DangerSightConeAngle = 120.0f;
};

UE_STATETREE_ZEROED_TRIVIALLY_COPIED_NO_DESTRUCTOR_INSTANCEDATA(FStateTreeIsInDangerConditionInstanceData);

/** 캐릭터가 공격에 맞을 위험이 있는지 판단하는 상태 트리 조건. */
USTRUCT(DisplayName = "Character is in Danger")
struct FStateTreeIsInDangerCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	/** 인스턴스 데이터 타입을 지정한다. */
	using FInstanceDataType = FStateTreeIsInDangerConditionInstanceData;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FInstanceDataType::StaticStruct();
	}

	/** 기본 생성자. */
	FStateTreeIsInDangerCondition() = default;

	/** 상태 트리 조건을 평가한다. */
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;

#if WITH_EDITOR

	/** 에디터에 표시할 설명 문자열을 제공한다. */
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	                             const IStateTreeBindingLookup& BindingLookup,
	                             EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};

////////////////////////////////////////////////////////////////////

// ==================================================
// 공격·착지 작업과 완료 대기
// 공유 적 참조 데이터와 콤보·차지·착지 작업의 Enter/Exit 계약을 정의한다.
// ==================================================
/** 전투 상태 트리 작업에서 사용하는 인스턴스 데이터. */
USTRUCT()
struct FStateTreeAttackInstanceData
{
	GENERATED_BODY()

	/** 공격을 수행할 캐릭터. */
	UPROPERTY(EditAnywhere, Category = Context)
	// 학습 포인트: 실행 참조: 공격/착지 작업에 바인딩된 적 객체다. UPROPERTY로 추적하며 작업 struct가 적을 직접 생성하지 않는다.
	TObjectPtr<ACombatEnemy> Character;
};

/** 연속 공격을 수행하는 상태 트리 작업. */
USTRUCT(meta = (DisplayName = "Combo Attack", Category = "Combat"))
struct FStateTreeComboAttackTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** 올바른 인스턴스 데이터 구조체를 사용하도록 지정한다. */
	using FInstanceDataType = FStateTreeAttackInstanceData;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FInstanceDataType::StaticStruct();
	}

	/** 소유 상태에 진입할 때 실행된다. */
	virtual EStateTreeRunStatus EnterState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** 소유 상태를 종료할 때 실행된다. */
	virtual void ExitState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	                             const IStateTreeBindingLookup& BindingLookup,
	                             EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // 에디터 전용 코드 끝.
};

/** 차지 공격을 수행하는 상태 트리 작업. */
USTRUCT(meta = (DisplayName = "Charged Attack", Category = "Combat"))
struct FStateTreeChargedAttackTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** 올바른 인스턴스 데이터 구조체를 사용하도록 지정한다. */
	using FInstanceDataType = FStateTreeAttackInstanceData;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FInstanceDataType::StaticStruct();
	}

	/** 소유 상태에 진입할 때 실행된다. */
	virtual EStateTreeRunStatus EnterState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** 소유 상태를 종료할 때 실행된다. */
	virtual void ExitState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	                             const IStateTreeBindingLookup& BindingLookup,
	                             EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // 에디터 전용 코드 끝.
};

/** 캐릭터가 착지할 때까지 기다리는 상태 트리 작업. */
USTRUCT(meta = (DisplayName = "Wait for Landing", Category = "Combat"))
struct FStateTreeWaitForLandingTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** 올바른 인스턴스 데이터 구조체를 사용하도록 지정한다. */
	using FInstanceDataType = FStateTreeAttackInstanceData;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FInstanceDataType::StaticStruct();
	}

	/** 소유 상태에 진입할 때 실행된다. */
	virtual EStateTreeRunStatus EnterState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** 소유 상태를 종료할 때 실행된다. */
	virtual void ExitState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	                             const IStateTreeBindingLookup& BindingLookup,
	                             EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // 에디터 전용 코드 끝.
};

////////////////////////////////////////////////////////////////////

// ==================================================
// 초점·속도 작업과 입력 데이터
// AI 주시 대상/위치와 캐릭터 속도 데이터를 작업 타입에 연결한다.
// ==================================================
/** 액터를 바라보는 상태 트리 작업의 인스턴스 데이터. */
USTRUCT()
struct FStateTreeFaceActorInstanceData
{
	GENERATED_BODY()

	/** 주시할 액터를 설정하는 AI 컨트롤러. */
	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> Controller;

	/** 바라볼 액터. */
	UPROPERTY(EditAnywhere, Category = Input)
	TObjectPtr<AActor> ActorToFaceTowards;
};

/** AI가 조종하는 폰을 특정 액터 쪽으로 향하게 하는 상태 트리 작업. */
USTRUCT(meta = (DisplayName = "Face Towards Actor", Category = "Combat"))
struct FStateTreeFaceActorTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** 올바른 인스턴스 데이터 구조체를 사용하도록 지정한다. */
	using FInstanceDataType = FStateTreeFaceActorInstanceData;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FInstanceDataType::StaticStruct();
	}

	/** 소유 상태에 진입할 때 실행된다. */
	virtual EStateTreeRunStatus EnterState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** 소유 상태를 종료할 때 실행된다. */
	virtual void ExitState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	                             const IStateTreeBindingLookup& BindingLookup,
	                             EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // 에디터 전용 코드 끝.
};

////////////////////////////////////////////////////////////////////

/** 위치를 바라보는 상태 트리 작업의 인스턴스 데이터. */
USTRUCT()
struct FStateTreeFaceLocationInstanceData
{
	GENERATED_BODY()

	/** 주시할 위치를 설정하는 AI 컨트롤러. */
	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> Controller;

	/** 바라볼 위치. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	FVector FaceLocation = FVector::ZeroVector;
};

/** AI가 조종하는 폰을 월드의 특정 위치 쪽으로 향하게 하는 상태 트리 작업. */
USTRUCT(meta = (DisplayName = "Face Towards Location", Category = "Combat"))
struct FStateTreeFaceLocationTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** 올바른 인스턴스 데이터 구조체를 사용하도록 지정한다. */
	using FInstanceDataType = FStateTreeFaceLocationInstanceData;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FInstanceDataType::StaticStruct();
	}

	/** 소유 상태에 진입할 때 실행된다. */
	virtual EStateTreeRunStatus EnterState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** 소유 상태를 종료할 때 실행된다. */
	virtual void ExitState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	                             const IStateTreeBindingLookup& BindingLookup,
	                             EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // 에디터 전용 코드 끝.
};

////////////////////////////////////////////////////////////////////

/** 이동 속도 설정 작업의 인스턴스 데이터. */
USTRUCT()
struct FStateTreeSetCharacterSpeedInstanceData
{
	GENERATED_BODY()

	/** 설정을 적용할 캐릭터. */
	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<ACharacter> Character;

	/** 설정할 최대 지상 이동 속도. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	float Speed = 600.0f;
};

/** 캐릭터의 지상 이동 속도를 변경하는 상태 트리 작업. */
USTRUCT(meta = (DisplayName = "Set Character Speed", Category = "Combat"))
struct FStateTreeSetCharacterSpeedTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** 올바른 인스턴스 데이터 구조체를 사용하도록 지정한다. */
	using FInstanceDataType = FStateTreeSetCharacterSpeedInstanceData;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FInstanceDataType::StaticStruct();
	}

	/** 소유 상태에 진입할 때 실행된다. */
	virtual EStateTreeRunStatus EnterState(
		FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	                             const IStateTreeBindingLookup& BindingLookup,
	                             EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // 에디터 전용 코드 끝.
};

////////////////////////////////////////////////////////////////////

// ==================================================
// 플레이어 조회와 위치·거리 출력
// 대상 조회 작업이 갱신하는 캐릭터 참조·위치·거리 실행 데이터를 정의한다.
// ==================================================
/** 플레이어 정보 조회 작업의 인스턴스 데이터. */
USTRUCT()
struct FStateTreeGetPlayerInfoInstanceData
{
	GENERATED_BODY()

	/** 이 작업의 소유 캐릭터. */
	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<ACharacter> Character;

	/** 이 작업의 소유 캐릭터. */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ACharacter> TargetPlayerCharacter;

	/** 대상의 마지막 확인 위치. */
	UPROPERTY(VisibleAnywhere)
	FVector TargetPlayerLocation = FVector::ZeroVector;

	/** 대상까지의 거리. */
	UPROPERTY(VisibleAnywhere)
	float DistanceToTarget = 0.0f;
};

/** 플레이어 캐릭터 정보를 조회하는 상태 트리 작업. */
USTRUCT(meta = (DisplayName = "GetPlayerInfo", Category = "Combat"))
struct FStateTreeGetPlayerInfoTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** 올바른 인스턴스 데이터 구조체를 사용하도록 지정한다. */
	using FInstanceDataType = FStateTreeGetPlayerInfoInstanceData;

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
