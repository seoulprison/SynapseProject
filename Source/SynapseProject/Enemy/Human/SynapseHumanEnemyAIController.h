// 파일 역할: 인간 적의 감지·의심·순찰·조사·수색·소총 전술 설정과 인스턴스 판단 상태를 선언한다.
// 인간형 적의 순찰, 시각/청각 단서 조사, 수색과 소총 사격 판단을 담당한다.
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "SynapseHumanEnemyAIController.generated.h"

class ASynapseHumanEnemyCharacter;
class UAIPerceptionComponent;
class UAISenseConfig_Hearing;
class UAISenseConfig_Sight;
class USynapseHealthComponent;

UENUM(BlueprintType)
enum class ESynapseHumanAIState : uint8
{
	Patrol = 0,      // 정해진 경로를 순찰한다.
	Investigate = 1, // 소리가 난 곳이나 마지막 목격 위치로 이동한다.
	Chase = 2,       // 플레이어임을 확신하고 추적한다.
	Search = 3,      // 단서 주변을 살피지만 현재 위치는 모른다.
	Dead = 4,        // 판단과 이동을 중단한다.

	// 무언가 보이지만 아직 플레이어라고 확신하지 못한 상태.
	// 기존 항목의 숫자를 유지하기 위해 마지막에 추가한다.
	// 실제 의심 계산과 상태 전환은 _Suspicion.cpp에서 수행한다.
	Suspicious = 5,
	// 이전 저장 데이터의 번호를 보존한다. 현재 AI는 이 상태로 진입하지 않고 소총을 사용한다.
	MeleeWindup = 6,
	MeleeRecovery = 7
};

UCLASS()
class SYNAPSEPROJECT_API ASynapseHumanEnemyAIController : public AAIController
{
	GENERATED_BODY()
	friend class FSynapsePlayerGunshotTest;

public:
	ASynapseHumanEnemyAIController();
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintPure, Category = "Human Enemy|AI")
	ESynapseHumanAIState GetHumanAIState() const { return CurrentState; }

	// UI가 의심도를 읽는 통로. 0이면 의심 없음, 1이면 발견 확정이다.
	// 게이지가 AI를 움직이는 것이 아니라, AI의 판단 결과를 게이지가 보여준다.
	UFUNCTION(BlueprintPure, Category = "Human Enemy|Suspicion")
	float GetSuspicionLevel() const { return SuspicionLevel; }

	UFUNCTION(BlueprintPure, Category = "Human Enemy|AI")
	bool HasVisualContact() const { return bHasVisualContact; }

	UFUNCTION(BlueprintPure, Category = "Human Enemy|AI")
	bool HasKnownLocation() const { return bHasKnownLocation; }

	UFUNCTION(BlueprintPure, Category = "Human Enemy|AI")
	FVector GetLastKnownLocation() const { return LastKnownLocation; }

	UFUNCTION(BlueprintPure, Category = "Human Enemy|AI")
	AActor* GetObservedTarget() const { return ObservedTarget.Get(); }

	// 피해는 공격이 발생한 순간의 단서다. 벽 뒤 공격자를 시각 발견으로 간주하지 않는다.
	void NotifyIncomingDamage(AActor* Source);
	// 실제 플레이어 총성이 발생한 당시 위치를 전투 시작 단서로 받는다.
	void NotifyPlayerGunshot(AActor* Source, const FVector& Location);
	UFUNCTION(BlueprintPure, Category = "Human Enemy|Rifle")
	bool IsTacticallyMoving() const { return bRifleTacticalMoving; }

	// 순찰=초록, 조사=노랑, 추적=빨강, 수색=주황, 의심=청록.
	// 개발 검증 때만 명시적으로 켠다. 실제 HumanFight에서는 표시하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Human Enemy|Debug")
	bool bDrawPerceptionDebug = false;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Human Enemy|Perception")
	TObjectPtr<UAIPerceptionComponent> HumanPerception;

	UPROPERTY(VisibleAnywhere, Category = "Human Enemy|Perception")
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY(VisibleAnywhere, Category = "Human Enemy|Perception")
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Perception", meta = (ClampMin = "100.0", Units = "cm"))
	float SightRadius = 1800.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Perception", meta = (ClampMin = "100.0", Units = "cm"))
	float LoseSightRadius = 2100.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Perception",
	          meta = (ClampMin = "1.0", ClampMax = "180.0", Units = "deg"))
	float SightHalfAngle = 55.0f;

	// 아직 눈으로 추적하지 않는 웅크린 플레이어의 발견 거리. 이미 본 대상을 즉시 잊게 하지는 않는다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Perception", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float CrouchedSightRangeMultiplier = 0.65f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Perception", meta = (ClampMin = "100.0", Units = "cm"))
	float HearingRange = 2000.0f;

	// ==================================================
	// 의심 계산 설정: 규칙을 조절하는 값이다.
	// 실행 중 바뀌는 현재 의심도(SuspicionLevel)와 구분한다.
	// _Suspicion.cpp가 사용하며, HumanFight의 별도 시작 정책은 OnPossess가 적용한다.
	// ==================================================

	// 대상을 보고 있을 때 1초 동안 증가하는 의심도.
	// 거리/자세 배율이 1이면 0부터 1까지 약 1.54초가 걸린다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Suspicion", meta = (ClampMin = "0.01"))
	float SuspicionGainPerSecond = 0.65f;

	// 대상이 보이지 않을 때 1초 동안 감소하는 의심도.
	// 잠깐 숨었다고 의심이 즉시 사라지지 않도록 증가량보다 작게 잡는다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Suspicion", meta = (ClampMin = "0.01"))
	float SuspicionDecayPerSecond = 0.35f;

	// 가까운 대상을 더 빨리 알아보기 위한 거리 기준. 400cm는 4m다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Suspicion", meta = (ClampMin = "1.0", Units = "cm"))
	float CloseSightDistance = 400.0f;

	// 위 거리 안에서는 의심 증가 속도에 이 값을 곱한다.
	// 2라면 같은 자세의 먼 대상보다 두 배 빠르게 확신한다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Suspicion", meta = (ClampMin = "1.0"))
	float CloseSightGainMultiplier = 2.0f;

	// 웅크린 대상은 천천히 알아보지만, 계속 보이면 결국 발견한다.
	// CrouchedSightRangeMultiplier는 '거리', 이 값은 '발견까지 걸리는 시간'에 영향을 준다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Suspicion", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float CrouchedSuspicionMultiplier = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|AI", meta = (ClampMin = "0.05", Units = "s"))
	float DecisionInterval = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|AI", meta = (ClampMin = "1.0", Units = "s"))
	float InvestigationTimeout = 10.0f;

	// 소리만 듣고 조사한 경우의 짧은 수색 시간. 발견 후 수색은 AlertSearchDuration을 쓴다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|AI", meta = (ClampMin = "0.1", Units = "s"))
	float SearchDuration = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|AI", meta = (ClampMin = "10.0", Units = "cm"))
	float ArrivalRadius = 75.0f;

	// 소리만 들은 마지막 단서 주변에서 수색할 범위.
	// 300cm = 3m. cpp에서 이 범위 안의 이동 가능한 지점을 고른다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Search", meta = (ClampMin = "100.0", Units = "cm"))
	float SearchRadius = 300.0f;

	// 수색 지점에 도착한 뒤 주변을 살피는 시간.
	// 계속 걷기만 하지 않고, 이동과 관찰을 번갈아 하게 한다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Search", meta = (ClampMin = "0.1", Units = "s"))
	float SearchPointWaitTime = 1.0f;

	// 실제 발견 후에는 소리 조사보다 오래, 더 넓게 수색한다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Search", meta = (ClampMin = "5.0", Units = "s"))
	float AlertSearchDuration = 25.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Search", meta = (ClampMin = "300.0", Units = "cm"))
	float AlertSearchRadius = 900.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|AI", meta = (ClampMin = "10.0", Units = "cm"))
	float ChaseStopDistance = 200.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|AI")
	ESynapseHumanAIState CurrentState = ESynapseHumanAIState::Patrol;

	// 실행 상태: 시야 접촉(보이는가), 의심도(얼마나 확신하는가), 행동 상태(무엇을 하는가)를 구분한다.
	// 0 = 의심 없음, 0 초과~1 미만 = 의심 중, 1 = 발견 확정.
	// 실제 계산에서도 Clamp로 0~1을 지켜야 한다. 메타데이터는 C++ 계산을 제한하지 않는다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|Suspicion",
	          meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SuspicionLevel = 0.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|AI")
	bool bHasVisualContact = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|AI")
	bool bHasKnownLocation = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|AI")
	FVector LastKnownLocation = FVector::ZeroVector;

	// 이전 근접 설정은 기존 Blueprint 데이터를 보존하기 위해 남긴다.
	// 현재 UpdateChase에서는 아래 설정/근접 함수를 호출하지 않고 Rifle 설정으로 사격한다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Combat", meta = (ClampMin = "10.0", Units = "cm"))
	float MeleeAttackRange = 180.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Combat", meta = (ClampMin = "0.0"))
	float MeleeDamage = 10.0f;

	// 공격 시작 즉시 피해를 주지 않는다. 플레이어에게 회피할 시간을 준다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Combat", meta = (ClampMin = "0.1", Units = "s"))
	float MeleeWindupTime = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Combat", meta = (ClampMin = "0.1", Units = "s"))
	float MeleeRecoveryTime = 0.5f;

	// 준비/회복에 더해 기다릴 시간. 취소된 공격도 이 대기를 유지한다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Combat", meta = (ClampMin = "0.0", Units = "s"))
	float MeleeCooldown = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Combat",
	          meta = (ClampMin = "1.0", ClampMax = "90.0", Units = "deg"))
	float MeleeHalfAngle = 60.0f;

private:
	// 사격은 발견이 확정되고 실제로 보이는 대상에게만 요청한다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "100.0", Units = "cm"))
	float RifleAttackRange = 1600.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "100.0", Units = "cm"))
	float RiflePreferredDistance = 900.0f;

	// 서로 다른 시작/종료 기준(히스테리시스)이 거리 경계의 앞뒤 떨림을 막는다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "100.0", Units = "cm"))
	float RifleRetreatStartDistance = 500.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "100.0", Units = "cm"))
	float RifleRetreatEndDistance = 750.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "0.2", Units = "s"))
	float RifleRepositionInterval = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "0.1", Units = "s"))
	float RifleAimTime = 0.65f;

	double RifleAimReadyAt = 0.0;
	bool bRiflePositionReached = false;
	bool bRifleRetreating = false;
	bool bRifleTacticalMoving = false;
	bool bRifleTacticalRetreat = false;
	bool bRifleReloadMoveAttempted = false;
	double RifleTacticalDeadline = 0.0;
	double NextRifleRepositionAt = 0.0;
	double RifleLaneBlockedSince = 0.0;
	// 지점 선택과 이동 요청을 분리한다. 경로가 불완전하거나 위험하면 선택하지 않는다.
	bool ChooseRiflePosition(AActor* Target, bool bRetreat, bool bPreferCover, FVector& OutLocation) const;
	bool HasClearRifleLane(const FVector& Location, AActor* Target) const;
	bool BeginRifleReposition(AActor* Target, bool bRetreat, bool bPreferCover, double Now);
	bool UpdateRifleTactics(AActor* Target, float Distance, double Now);
	void ResetRifleTactics();

	UFUNCTION()
	void HandlePerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	UFUNCTION()
	void HandleControlledDeath();

	void ConfigurePerception();
	void UpdateBehaviour();
	void RefreshVisualContact();

	// 지난 판단 이후 흐른 시간만큼 의심도를 증가/감소시키는 함수. 구현은 _Suspicion.cpp에서 수행한다.
	// RefreshVisualContact는 감지 이벤트와 반복 판단 양쪽에서 호출되므로 그 안에서 누적하면 중복될 수 있다.
	// UpdateBehaviour에서만 호출하여 '초당 변화량 * 실제 경과시간'을 한 번 계산한다.
	void UpdateSuspicion(float DeltaSeconds);

	// 대상의 거리와 웅크린 자세를 보고 초당 증가량만 반환한다.
	// 실제 의심도 변경과 행동 전환은 UpdateSuspicion이 담당하도록 역할을 나눈다.
	float CalculateSuspicionGainRate(const AActor* Target) const;

	bool IsLivingPlayer(const AActor* Actor) const;
	bool CanConfirmVisualContact(AActor* Actor) const;
	void BeginInvestigation(const FVector& Location);
	// 확실히 발견한 뒤 놓친 대상은 마지막 목격 지점까지 달려가서 수색한다.
	// 청각 조사와 구분하여 소리만 들은 적까지 무조건 달리지 않게 한다.
	void BeginLastSeenPursuit();
	void BeginSearch();
	void SetHumanState(ESynapseHumanAIState NewState);
	void UpdatePatrol(double Now);
	void UpdateInvestigation(double Now);
	void UpdateChase(double Now);
	bool CanMeleeAttackTarget(AActor* Target) const;
	void BeginMeleeAttack(AActor* Target, double Now);
	void UpdateMeleeAttack(double Now);
	void UpdateSearch(double Now);
	bool ChoosePatrolLocation(FVector& OutLocation);
	// 수색 중심 주변에서 이동 가능한 지점을 고른다.
	// 성공하면 OutLocation 에 좌표를 넣고 true를 반환한다.
	// 지점 선택만 담당하며, 실제 이동 요청은 UpdateSearch 가 한다.
	bool ChooseSearchLocation(FVector& OutLocation);
	bool RequestLocationMove(const FVector& Location, float AcceptanceRadius);
	void StopBehaviour();
	void DrawPerceptionDebug() const;

	UPROPERTY(Transient)
	TWeakObjectPtr<ASynapseHumanEnemyCharacter> HumanCharacter;

	UPROPERTY(Transient)
	TWeakObjectPtr<USynapseHealthComponent> ControlledHealth;

	// 청각만으로는 이 참조를 설정하지 않는다. 시야를 잃는 즉시 비운다.
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> ObservedTarget;

	// 시작 당시의 대상만 타격한다. 다른 플레이어에게 공격이 옮겨붙지 않는다.
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> MeleeTarget;

	// 초당 감소시키는 값 대신 종료 시각을 기록하여 판단 간격에 독립적으로 사용한다.
	double MeleePhaseEndsAt = 0.0;
	double NextMeleeAttackTime = 0.0;

	FTimerHandle DecisionTimer;
	FVector PatrolOrigin = FVector::ZeroVector;
	FVector LastMoveDestination = FVector::ZeroVector;
	int32 PatrolIndex = 0;
	bool bRunning = false;
	bool bMovementRequested = false;
	bool bPursuingLastSeenLocation = false;
	// 시야 접촉과 별개인 발견 기억. 추적/수색 동안 유지하고 순찰 복귀 때 지운다.
	bool bHasConfirmedTargetMemory = false;
	// HumanFight는 의심을 유지하며 수색 제한시간 뒤에도 계속 찾는다.
	bool bPersistentSuspicion = false;
	FVector LastSeenTravelDirection = FVector::ForwardVector;
	TArray<FVector> CheckedSearchLocations;

	// 마지막으로 의심도를 계산한 게임 시간. 현재 시간과의 차이로 경과시간을 구한다.
	// 판단 간격을 바꾸더라도 초당 의심 증가량이 같도록 하기 위한 기록이다.
	double LastSuspicionUpdateTime = 0.0;
	double NextMoveRequestTime = 0.0;
	double NextPatrolTime = 0.0;
	double MoveDeadline = 0.0;
	double InvestigationDeadline = 0.0;
	double SearchStartedAt = 0.0;
	float SearchFacingYaw = 0.0f;
	// 수색을 시작했을 때의 단서 위치.
	// 적이 이동해도 중심은 고정해 수색 범위가 계속 밀려나지 않게 한다.
	FVector SearchOrigin = FVector::ZeroVector;

	// 다음 수색 지점을 고를 수 있는 게임 시각.
	// 도착 후 잠시 살피거나, 길찾기 실패했을 때 재시도를 늦추는 데 쓴다.
	double NextSearchPointTime = 0.0;
};