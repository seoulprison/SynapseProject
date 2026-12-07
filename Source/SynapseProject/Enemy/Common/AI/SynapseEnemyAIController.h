// 학습 안내: 일반 적 컨트롤러의 빙의·해제·종료와 반복 판단 타이머. AAIController를 상속한다.
// 함께 읽기: Docs/Study/06_Enemy_AI_KO.md (실제 호출 흐름과 확인 문제).
// 파일 역할: 일반 적의 판단 담당. 타이머마다 플레이어 감지·포효 대기·추적·공격 요청을 결정하고 실제 모션과 타격은 적
// 캐릭터에 맡긴다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다. 프로젝트
// 설정의 설명 페이지에 저작권 고지를 입력한다.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "SynapseEnemyAIController.generated.h"

// ==================================================
// 일반 적 판단 상태와 컨트롤러
// 빙의한 캐릭터에 행동을 요청하기 위한 상태/감지 설정/약한 대상을 선언한다.
// ==================================================
// [판단 결과] enum 값은 상태 이름이다. 아래 구현은 Idle/Alert/Chase/Attack/Dead를 사용하며,
// Patrol/Search 이름이 있다고 자동 순찰·수색 행동이 실행되는 것은 아니다.
UENUM(BlueprintType)
enum class ESynapseEnemyAIState : uint8
{
	Idle UMETA(DisplayName = "Idle"),
	Patrol UMETA(DisplayName = "Patrol"),
	Alert UMETA(DisplayName = "Alert"),
	Chase UMETA(DisplayName = "Chase"),
	Attack UMETA(DisplayName = "Attack"),
	Search UMETA(DisplayName = "Search"),
	Dead UMETA(DisplayName = "Dead")
};

/**
 *
 */
// [상속과 책임] AAIController의 빙의/길찾기를 이용한다. EnemyCharacter를 소유하는 새 몸이 아니라,
// GetPawn()으로 현재 빙의한 기존 Pawn을 조회하여 행동을 요청하는 컨트롤러다.
// UCLASS/GENERATED_BODY는 Unreal 반영 코드용이며, SYNAPSEPROJECT_API는 모듈 밖 심볼 공개 표시다.
UCLASS()
class SYNAPSEPROJECT_API ASynapseEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	void SuspendBehaviour();
	// 트리거가 준 대상을 즉시 추적한다. 시야 감지와 첫 포효를 기다리지 않는다.
	void BeginForcedChase(AActor* Target);
	// 이 컨트룰러가 좀비를 제어하기 시작할 때 호출
	// 빙의 시작: 이전 추적 정보를 정리하고 일정 간격의 AI 판단 타이머를 시작한다. 캐릭터 초기화가 끝난 뒤 추적을
	// 판단한다.
	virtual void OnPossess(APawn* InPawn) override;

	// 좀비의 제어를 해제할 때 호출
	// 빙의 해제: 추적 타이머·이동 요청·대상 참조를 정리하여 이전 캐릭터를 계속 제어하지 않게 한다.
	virtual void OnUnPossess() override;

	// 맵 종료나 액터 제거 시 호출
	// 종료: 추적 타이머와 이동을 중단하고 대상 참조를 해제한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 추적할 대상과 이동 상태를 확인
	// AI 판단: 생존 확인 → 플레이어 감지 → 발견 포효 → 추적 → 거리 안에서 공격 순으로 처리한다. 공격과 포효 중에는 새
	// 이동 요청을 막는다.
	void UpdateChase();

	// 추석 상태를 확인하는 간격. 단위 : 초
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI")
	float ChaseUpdateInterval = 0.25f;

	// 목표 근처에서 이동을 멈추는 거리. 단위 cm
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI")
	float ChaseAcceptanceRadius = 150.0f;

	// 추적 대상. 대상의 삭제를 막지 않는 참조
	UPROPERTY()
	TWeakObjectPtr<AActor> ChaseTarget;
	// UPROPERTY가 붙어도 weak 참조는 대상의 GC 생존을 보장하지 않는다. Get/IsValid 후 사용한다.

	// 반복 타이머 중지하거나 관리할 때 사용
	FTimerHandle ChaseTimerHandle;
	// 이 핸들은 TimerManager에 등록한 타이머를 찾는 값이다. 타이머 객체 포인터나 대상 Actor가 아니다.

protected:
	// AI의 현재 행동 상태를 변경합니다.
	// 상태 변경: 추적 여부에 따라 이동 속도를 설정하고 상태 변화를 기록한다. 사망 상태에서는 다른 상태로 돌아가지
	// 않는다.
	void ChangeAIState(ESynapseEnemyAIState NewState);

	// 현재 좀비 Ai의 행동상태
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|AI")
	ESynapseEnemyAIState CurrentState = ESynapseEnemyAIState::Idle;

	// 거리, 시야각, 장애물 확인
	// 감지 조건: 거리 제곱으로 범위를 검사하고, 수평 방향의 내적으로 시야각을 검사한 뒤 장애물 시야 검사를 수행한다.
	bool CanSeeTarget(AActor* Target) const;

	// 감지 거리: 언리얼 기본 단위 cm
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI|Detection", meta = (ClampMin = "0.0"))
	float SightRadius = 1500.0f;

	// 정면 기준 한쪽 시야각: 60이면 좌우 합계 120도
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Ai|Detection", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float SightHalfAngle = 60.0f;
};