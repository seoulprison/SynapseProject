// 파일 역할: StateTree 작업/조건 구조체. 실행 컨텍스트의 Owner를 보스로 확인한 뒤 보스 멤버 함수를 호출한다.
// 학습 안내: StateTree 작업/조건 구조체. 실행 컨텍스트의 Owner를 보스로 확인한 뒤 보스 멤버 함수를 호출한다.
// 함께 읽기: Docs/Study/07_Boss_StateTree_KO.md (실제 호출 흐름과 확인 문제).
#include "Enemy/Demogorgon/AI/SynapseBossStateTreeNodes.h"
#include "StateTreeExecutionContext.h"

// ==================================================
// 트리 작업과 조건의 보스 연결
// 실행 Owner를 확인하고 보스 단계 함수의 결과를 StateTree에 돌려준다.
// ==================================================
// 호출: StateTree 작업 진입. 컨텍스트 Owner를 보스로 Cast하고 EnterTreePhase의 성공 여부를 트리 실행 결과로 바꾼다.
EStateTreeRunStatus FSynapseBossPhaseTask::EnterState(FStateTreeExecutionContext& Context,
                                                      const FStateTreeTransitionResult& Transition) const
{
	auto* Boss = Cast<ASynapseDemogorgonBoss>(Context.GetOwner());
	// auto*의 실제 타입은 ASynapseDemogorgonBoss*. Cast는 기존 Owner의 타입 확인이며 객체 생성이 아니다.
	// Boss &&의 단락 평가로 nullptr일 때 Boss->EnterTreePhase에 접근하지 않는다.
	return Boss && Boss->EnterTreePhase(Phase) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

// 호출: 활성 StateTree 작업 Tick. 기존 컨텍스트를 참조로 받아 같은 보스의 단계 진행 결과를 돌려준다.
EStateTreeRunStatus FSynapseBossPhaseTask::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	auto* Boss = Cast<ASynapseDemogorgonBoss>(Context.GetOwner());
	return Boss ? Boss->TickTreePhase(Phase, DeltaTime) : EStateTreeRunStatus::Failed;
}

// 호출: StateTree 작업 이탈. Stopped일 때만 보스 StopEncounter를 요청하며 일반 상태 전이는 유지한다.
void FSynapseBossPhaseTask::ExitState(FStateTreeExecutionContext& Context,
                                      const FStateTreeTransitionResult& Transition) const
{
	// A stopped tree must not leave a hidden, invulnerable boss or an active path request.
	if (Transition.CurrentRunStatus == EStateTreeRunStatus::Stopped)
	{
		if (auto* Boss = Cast<ASynapseDemogorgonBoss>(Context.GetOwner()))
			Boss->StopEncounter();
	}
}

// 호출: StateTree 조건 평가. Owner가 보스인지 확인한 뒤 설정된 Check 종류에 맞는 보스 조건을 조회한다.
bool FSynapseBossCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const auto* Boss = Cast<ASynapseDemogorgonBoss>(Context.GetOwner());
	// const ASynapseDemogorgonBoss*는 이 경로로 보스의 일반 멤버를 수정하지 않는다는 뜻이다. 포인터 변수 자체는 const가
	// 아니다.
	if (!Boss)
		return false;
	switch (Check)
	{
	case ESynapseBossTreeCheck::EncounterReady:
		return Boss->IsTreeEncounterReady();
	case ESynapseBossTreeCheck::ShouldStop:
		return Boss->ShouldTreeStop();
	case ESynapseBossTreeCheck::Defeated:
		return Boss->bDeathRequested && !Boss->IsDefeatSequence();
	case ESynapseBossTreeCheck::AttackReady:
		return Boss->CanStartTreeAttack(Attack);
	default:
		return false;
	}
}