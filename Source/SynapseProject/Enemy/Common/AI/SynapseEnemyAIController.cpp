// 학습 안내: 일반 적 컨트롤러의 빙의·해제·종료와 반복 판단 타이머. AAIController를 상속한다.
// 함께 읽기: Docs/Study/06_Enemy_AI_KO.md (실제 호출 흐름과 확인 문제).
// 파일 역할: 일반 적 AI의 빙의·해제·종료 시 추적 타이머와 이동 요청을 관리한다.
#include "Enemy/Common/AI/SynapseEnemyAIController.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

void ASynapseEnemyAIController::SuspendBehaviour()
{
	GetWorldTimerManager().ClearTimer(ChaseTimerHandle);
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);
	ChaseTarget.Reset();
	CurrentState = ESynapseEnemyAIState::Idle;
}

void ASynapseEnemyAIController::BeginForcedChase(AActor* Target)
{
	SuspendBehaviour();
	if (!IsValid(Target))
		return;
	ChaseTarget = Target;
	CurrentState = ESynapseEnemyAIState::Idle;
	GetWorldTimerManager().SetTimer(ChaseTimerHandle, this, &ASynapseEnemyAIController::UpdateChase,
	                                FMath::Max(0.05f, ChaseUpdateInterval), true);
	UpdateChase();
}

// ==================================================
// 일반 적 빙의와 판단 타이머 수명
// 빙의 때 반복 판단을 등록하고 해제/플레이 종료 때 이동과 타이머를 정리한다.
// ==================================================
// 기능: 빙의 시작: 이전 추적 정보를 정리하고 일정 간격의 AI 판단 타이머를 시작한다. 캐릭터 초기화가 끝난 뒤 추적을
// 판단한다. 호출: 엔진이 Pawn을 빙의할 때. 이전 대상/타이머를 정리하고 UpdateChase 반복 호출을 시작한다. InPawn은 기존
// Pawn을 빌려 받는 포인터다. 이 함수가 Pawn을 생성하거나 소유권을 복사하지 않는다.
void ASynapseEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// 새로운 Pawn을 제어하기 시작하므로 초기상태로 설정
	CurrentState = ESynapseEnemyAIState::Idle;

	// 이전에 제어하던 대상의 추적 정보 정리
	GetWorldTimerManager().ClearTimer(ChaseTimerHandle);
	ChaseTarget.Reset();

	// 체력 컴포넌트 등의 BeginPlay가 끝난 뒤
	// 첫 추적 확인이 실행되도록 타이머로 시작
	GetWorldTimerManager().SetTimer(
	    ChaseTimerHandle, this, &ASynapseEnemyAIController::UpdateChase,
	    // this는 현재 컨트롤러 주소, &Class::Function은 멤버 함수 지정이다. 지금 UpdateChase를 호출하는 식은 아니다.
	    FMath::Max(ChaseUpdateInterval, 0.05f), true);
}

// 기능: 빙의 해제: 추적 타이머·이동 요청·대상 참조를 정리하여 이전 캐릭터를 계속 제어하지 않게 한다.
// 호출: 엔진의 빙의 해제. 반복 타이머·이동 요청·약한 대상 참조를 정리한 뒤 부모 처리를 호출한다.
void ASynapseEnemyAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ChaseTimerHandle);

	StopMovement();
	ChaseTarget.Reset();

	Super::OnUnPossess();
}

// 기능: 종료: 추적 타이머와 이동을 중단하고 대상 참조를 해제한다.
// 호출: 컨트롤러의 플레이 종료. 타이머를 해제하며 EndPlay 자체가 C++ delete를 뜻하지 않는다.
void ASynapseEnemyAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ChaseTimerHandle);

	StopMovement();
	ChaseTarget.Reset();

	Super::EndPlay(EndPlayReason);
}