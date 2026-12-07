// 파일 역할: StateTree 작업/조건 구조체. 실행 컨텍스트의 Owner를 보스로 확인한 뒤 보스 멤버 함수를 호출한다.
// 학습 안내: StateTree 작업/조건 구조체. 실행 컨텍스트의 Owner를 보스로 확인한 뒤 보스 멤버 함수를 호출한다.
// 함께 읽기: Docs/Study/07_Boss_StateTree_KO.md (실제 호출 흐름과 확인 문제).
#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "StateTreeConditionBase.h"
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "SynapseBossStateTreeNodes.generated.h"

// ==================================================
// 트리 작업·조건 파라미터 타입
// 빈 인스턴스 데이터와 단계/조건 구조체의 반영 파라미터를 선언한다.
// ==================================================
// StateTree requires an instance value even for nodes whose runtime data lives on the owner.
// [반영 구조체] UObject 클래스가 아니다. 현재 실행 데이터는 보스에 있고 이 인스턴스 데이터는 비어 있다.
USTRUCT()
struct FSynapseBossNodeInstanceData
{
	GENERATED_BODY()
};

/** One action phase. The asset owns the next-state links and attack priority. */
USTRUCT(meta = (DisplayName = "Demogorgon: Execute Phase", Category = "Synapse|Boss"))
struct SYNAPSEPROJECT_API FSynapseBossPhaseTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()
	using FInstanceDataType = FSynapseBossNodeInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	// using은 타입 별칭, StaticStruct는 USTRUCT의 반영 정보 조회다. 새 보스 생성이 아니다.

	UPROPERTY(EditAnywhere, Category = "Parameter")
	ESynapseDemogorgonState Phase = ESynapseDemogorgonState::Idle;
	// Phase는 트리 작업에 저장한 enum 값. Context&로 받은 실행 컨텍스트의 Owner를 보스로 확인한다.

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
	                                       const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context,
	                       const FStateTreeTransitionResult& Transition) const override;
};

UENUM()
enum class ESynapseBossTreeCheck : uint8
{
	EncounterReady,
	ShouldStop,
	Defeated,
	AttackReady
};

/** Pure eligibility check; selection order is authored in the tree, not in this node. */
USTRUCT(meta = (DisplayName = "Demogorgon: Check", Category = "Synapse|Boss"))
struct SYNAPSEPROJECT_API FSynapseBossCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()
	using FInstanceDataType = FSynapseBossNodeInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	UPROPERTY(EditAnywhere, Category = "Condition")
	ESynapseBossTreeCheck Check = ESynapseBossTreeCheck::EncounterReady;

	UPROPERTY(EditAnywhere, Category = "Condition",
	          meta = (EditCondition = "Check == ESynapseBossTreeCheck::AttackReady"))
	ESynapseDemogorgonState Attack = ESynapseDemogorgonState::Windup;

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
	// const는 이 조건 구조체의 일반 멤버 변경을 제한한다. Context&는 별개의 실행 컨텍스트 참조다.
};