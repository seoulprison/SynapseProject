// 파일 역할: 설정 부모를 상속하는 보스의 생명주기·대상·공통 실행 상태. 공격 선택 조건은 StateTree 노드에 연결한다.
// 학습 안내: 설정 부모를 상속하는 보스의 생명주기·대상·공통 실행 상태. 공격 선택 조건은 StateTree 노드에 연결한다.
// 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제).
#pragma once

#include "CoreMinimal.h"
#include "Enemy/Demogorgon/Data/SynapseDemogorgonDefinition.h"
#include "Enemy/Demogorgon/Data/SynapseDemogorgonTypes.h"
#include "Engine/EngineTypes.h"
#include "StateTreeTypes.h"
#include "SynapseDemogorgonBoss.generated.h"

class USynapseHealthComponent;
class UAnimSequence;
class USkeletalMesh;
class UStaticMesh;
class UMaterialInterface;
class ASynapseBurrowPortal;
class AStaticMeshActor;
class UNiagaraSystem;
class UDecalComponent;
class USoundBase;
class UAudioComponent;
class UStateTree;
class UStateTreeComponent;

/**
 * 단일 플레이어용 보스: 추적 → 준비 → 방향을 고정한 도약 → 명중/실패 회복.
 * 전투 판단과 전이는 StateTree, 상태 진입 효과는 SetState, 실제 공중 이동은 캐릭터 이동 컴포넌트가 맡는다.
 * public은 외부 호출, protected는 이 클래스와 자식 클래스, private은 내부 처리용 영역이다.
 * UPROPERTY/UFUNCTION은 언리얼에 변수·함수를 등록하는 표식이며 지정 옵션에 따라 에디터와 블루프린트에 노출된다.
 * 거리 단위는 cm, 속도는 cm/s, 시간은 초다. 저장된 블루프린트 값은 여기의 기본값과 다를 수 있다.
 */
// ==================================================
// 보스 객체와 외부 전투 API
// 설정 부모를 상속하며 외부 전투 요청·조회와 상태/처치 알림을 제공한다.
// ==================================================
// [상속] Definition은 숫자/에셋 설정을 제공하는 부모이며 별도 설정 Actor를 생성하지 않는다.
// 런타임 몸·HealthComponent·StateTreeComponent·시각 풀은 이 Boss 인스턴스에서 사용한다.
// _Defaults/_Pounce/_State/AI의 Actions cpp도 모두 이 클래스의 멤버 구현이다.
UCLASS()
class SYNAPSEPROJECT_API ASynapseDemogorgonBoss : public ASynapseDemogorgonDefinition
{
	GENERATED_BODY()

public:
	ASynapseDemogorgonBoss();
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
	                         AActor* DamageCauser) override;

	// Match HumanFight's blood impact, using the actual bullet hit position.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Hit Effects")
	TObjectPtr<UNiagaraSystem> BloodHitEffect;
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Hit Effects", meta = (ClampMin = "0.05"))
	float BloodHitScale = 0.65f;
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Hit Effects", meta = (ClampMin = "0.0", Units = "s"))
	float BloodHitMinimumInterval = 0.05f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Boss|Hit Effects")
	int32 BloodHitEffectsSpawned = 0;

	// 외부에서 대상을 전달해 전투를 시작한다. 시작할 수 없으면 false를 반환한다.
	UFUNCTION(BlueprintCallable, Category = "Boss")
	bool StartEncounter(AActor* Target);

	// 진행 중인 전투를 중단하고 대기로 돌아간다.
	UFUNCTION(BlueprintCallable, Category = "Boss")
	void StopEncounter();

	// 외부에는 현재 상태를 읽는 기능만 제공한다. 상태 변경은 내부 SetState에서 처리한다.
	UFUNCTION(BlueprintPure, Category = "Boss")
	ESynapseDemogorgonState GetBossState() const { return State; }

	// 외부에서 체력 조회 등에 사용할 수 있도록 체력 컴포넌트를 반환한다.
	UFUNCTION(BlueprintPure, Category = "Boss")
	USynapseHealthComponent* GetHealthComponent() const { return HealthComponent; }

	// 상태 변경 알림. 블루프린트에서 이벤트를 연결해 연출 등에 사용할 수 있다.
	UPROPERTY(BlueprintAssignable, Category = "Boss")
	FSynapseBossStateChanged OnStateChanged;

	// 보스 사망 처리가 끝났다는 알림. 전투 승리 처리 등을 연결할 자리다.
	UPROPERTY(BlueprintAssignable, Category = "Boss")
	FSynapseBossDefeated OnDefeated;

	// ==================================================
	// AI 컴포넌트·공통 실행 상태·표현 풀
	// 트리와 체력 컴포넌트, 단계 요청 값과 재사용 객체 참조를 보관한다.
	// ==================================================
protected:
	// [AI 연결] 생성자가 만드는 컴포넌트 강한 참조와, BeginPlay에서 로드할 트리 soft 경로는 역할이 다르다.
	// 이 보스의 기본 AIControllerClass는 AAIController다. 일반 적의 SynapseEnemyAIController가 아니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss|AI")
	TObjectPtr<UStateTreeComponent> BossStateTree;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|AI", meta = (AllowedClasses = "/Script/StateTreeModule.StateTree"))
	TSoftObjectPtr<UStateTree> CombatStateTree;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// 보스의 현재 체력과 사망 이벤트를 관리하는 공용 컴포넌트.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss")
	TObjectPtr<USynapseHealthComponent> HealthComponent;

	// 주 메시의 뼈 포즈를 따라가는 분리된 신체 메시 목록.
	// TArray는 여러 값을 담는 배열, TObjectPtr는 언리얼 객체 참조를 보관하는 타입이다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss")
	TArray<TObjectPtr<USkeletalMeshComponent>> BodyParts;

	// 실제 도약이 끝나 바닥에 착지했을 때 호출
	virtual void Landed(const FHitResult& Hit) override;

private:
	double NextBloodHitAt = 0.0;
	// [트리 진입점] friend는 아래 구조체가 private 함수에 접근하게 하는 C++ 권한이다. 상속 관계가 아니다.
	friend struct FSynapseBossPhaseTask;
	friend struct FSynapseBossCondition;
	friend class FSynapseDemogorgonStateTreeTest;
	bool EnterTreePhase(ESynapseDemogorgonState Phase);
	EStateTreeRunStatus TickTreePhase(ESynapseDemogorgonState Phase, float DeltaSeconds);
	bool IsTreeEncounterReady() const;
	bool ShouldTreeStop() const;
	bool CanStartTreeAttack(ESynapseDemogorgonState Attack) const;
	bool bTreePhaseComplete = false;
	bool bEncounterStopRequested = false;
	bool bDeathRequested = false;
	float PendingRecoveryDuration = 0.f;

	FVector2D ActiveSwingSoundTimes = FVector2D::ZeroVector;
	int32 NextSwingSoundIndex = 2;
	void TickSwingSounds();
	bool bAttackSuccessRoarPending = false;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AttackSuccessRoarComponent;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> StalkingVoiceComponent;

	void StartStalkingVoice();
	void PlayAttackSound();
	void StopStalkingVoice();

	UFUNCTION()
	void HandleStalkingVoiceFinished();

	// 보스가 땅굴에서 숨겨져도 바닥 데칼은 남아 있어야 하므로 별도 액터가 소유한다.
	UPROPERTY(Transient)
	TObjectPtr<AActor> DecalPoolOwner;
	// [표현 풀] 반영된 배열은 이미 생성한 객체를 보유한다. 재사용 시 숨김/활성 상태를 바꾸고,
	// 보스 EndPlay에서는 가시·포탈·데칼 소유 Actor를 Destroy한다. 별도 ObjectPool 클래스는 없다.
	UPROPERTY(Transient)
	TArray<TObjectPtr<AStaticMeshActor>> SpikePool;
	UPROPERTY(Transient)
	TArray<TObjectPtr<ASynapseBurrowPortal>> PortalPool;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UDecalComponent>> DecalPool;
	TArray<double> DecalExpiry;
	// DecalPool과 같은 슬롯의 만료 시각을 담는 값 배열. 0은 재사용 가능한 슬롯이며 GC 객체 참조가 아니다.
	void ShowPooledDecal(UObject* Context, UMaterialInterface* Material, FVector Size, FVector Location,
	                     FRotator Rotation, float LifeSpan);
	AStaticMeshActor* AcquireSpike();
	// 현재 전투 상태. 상태 변경은 SetState를 통해 수행한다.
	UPROPERTY(VisibleInstanceOnly, Category = "Boss")
	ESynapseDemogorgonState State = ESynapseDemogorgonState::Idle;

	// 대상을 소유하지 않는 약한 참조. 대상이 제거되면 유효성 검사에 실패하므로 접근 전에 확인한다.
	TWeakObjectPtr<AActor> CombatTarget;

	// 도약 시작 때 몸을 돌리는 데 사용하는 수평 방향.
	FVector ChargeDirection = FVector::ZeroVector;

	// 현재 상태의 남은 시간. 준비와 회복 등의 종료 조건에 사용한다.
	float StateTimeRemaining = 0.f;

	// 이전 수평 돌진의 남은 거리. 현재 도약 코드에서는 사용하지 않는다.
	float ChargeTravelRemaining = 0.f;

	// 다음 도약 준비를 시작할 수 있을 때까지 남은 시간.
	float ChargeCooldownRemaining = 0.f;

	// AI 길찾기 요청을 다시 보낼 때까지 남은 시간.
	float PathRefreshRemaining = 0.f;

	// 회복 진입 순간 명중/실패 클립을 선택하는 값. SetState에서 사용한 뒤 초기화한다.
	bool bChargeHitTarget = false;

	// ==================================================
	// 전투 실행 도우미와 접촉 수신
	// 선택된 단계의 이동·피해·땅굴·시각 효과를 실행하는 멤버 함수를 선언한다.
	// ==================================================
	// 아래 도우미 함수의 자세한 흐름과 조건은 .cpp의 같은 이름 위 주석을 참고한다.
	// SetState는 StateTree 작업에서 상태 진입 효과를 적용할 때만 사용한다.
	void SetState(ESynapseDemogorgonState NewState, float Duration = 0.f);
	void HaltMovement();
	bool IsTargetAlive(AActor* Target) const;
	bool HasClearSight(AActor* Target) const;
	void FaceTarget();
	// 플레이어 근처에서 출현 가능한 지면 위치를 찾는다.
	// 성공하면 OutGroundLocation에 위치를 넣고 true를 반환한다.
	// 실패하면 false를 반환하며 출력 위치는 사용하지 않는다.
	bool TryFindBurrowDestination(FVector& OutGroundLocation) const;

	// 땅굴 시작 조건과 출현 위치를 검사한다.
	// 성공하면 목적지를 저장하고 진입 상태로 전환하며 true를 반환한다.
	// 실패하면 현재 행동을 유지하고 false를 반환한다.
	bool TryBeginBurrow();
	// 땅굴 진입 전에 저장한 설정을 복구하고 진행 기록을 정리한다.
	// 사망 처리 중에는 충돌과 피해 허용을 다시 켜지 않는다.
	void RestoreBurrowSettings(bool bForDeath = false);
	// 진입·지하·출현 중 하나인지 확인한다.
	bool IsBurrowing() const;
	// 후보 지점의 바닥·경사·길찾기 영역·몸이 들어갈 공간을 검사한다.
	// 성공했을 때만 OutGround를 사용한다. 두 bool은 NavMesh 필요 여부와 대상 제외 여부다.
	bool FindBurrowGround(const FVector& Probe, FVector& OutGround, bool bRequireNavigation, bool bIgnoreTarget) const;
	// 출현지가 막히거나 전투가 중단되면 원래 진입점과 주변에서 복귀 지점을 찾는다.
	bool FindBurrowReturnLocation(FVector& OutGround) const;
	// 저장한 목적지를 재검사하고 캡슐을 이동시킨 뒤 출현 상태로 바꾼다.
	void BeginBurrowEmergence();
	// 출현 예고용 포탈의 정리·생성 함수.
	void ClearBurrowWarning();
	void ShowBurrowWarning();
	// 지면에서 조금 띄워 포탈을 만들고 BP의 메시·클립 설정을 전달한다.
	ASynapseBurrowPortal* SpawnBurrowPortal(const FVector& Ground);
	// 자동 테스트 클래스가 내부 상태를 검사할 수 있게 허용한다. 게임 동작을 실행하는 문장은 아니다.
	friend class FSynapseDemogorgonBurrowTest;
	friend class FSynapseDemogorgonVisualPoolTest;
	friend class FSynapseDemogorgonAudioTimingTest;
	void BeginCharge();
	void TickCharge(float DeltaSeconds);
	void FinishCharge(bool bHitTarget);
	bool TryChargeHit(AActor* OtherActor, UPrimitiveComponent* OtherComponent);
	UFUNCTION()
	void HandleCapsuleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
	                      FVector NormalImpulse, const FHitResult& Hit);
	UFUNCTION()
	void HandleCapsuleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                          UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep,
	                          const FHitResult& SweepResult);
	void ApplyMeleeDamage();

	// 강타 순간 대상의 생존 거리 장애물을 확인하고 피해를 준다.
	void ApplyGroundSlamDamage();
	// 보스 앞쪽의 긴 직사각형 영역 안에 있는 대상에게 균열 피해를 준다.
	void ApplyGroundCrackDamage();

	// 공격 시작 시 전방의 분출 위치를 계산하고 경고 데칼을 표시한다.
	void PrepareGroundBurst();
	// 저장한 분출 위치를 시간 간격에 따라 하나씩 폭발시킨다.
	void TickGroundBurst(float DeltaSeconds);
	// 지정된 분출 위치를 기준으로 플레이어의 범위와 시야를 검사해 피해를 준다.
	void ApplyGroundBurstDamageAt(const FVector& BurstLocation);
	// 피해 시점에 가시를 바닥 아래에서 생성한다.
	void SpawnGroundBurstSpike(const FVector& BurstLocation);
	// Ground Slam 타격 지점을 중심으로 가시 묶음을 도넛 형태로 생성한다.
	void SpawnGroundSlamSpikeRing();
	// 준비 동작 시작 시 가시 위치를 저장하고 각 위치에 경고 데칼을 표시한다.
	void PrepareGroundSlamSpikeRing();
	// Ground Slam 가시 하나의 아래에 원형 경고 데칼을 표시한다.
	void ShowGroundSlamSpikeWarningAt(const FVector& GroundLocation, float LifeSpan);
	// 풀에서 가시 하나를 가져와 지정한 크기와 방향으로 표시한다.
	void SpawnGroundSpike(const FVector& GroundLocation, float UniformScale, float YawDegrees);
	// 생성된 모든 가시의 상승·대기·하강을 갱신한다.
	void TickGroundBurstSpikes(float DeltaSeconds);
	// 남아 있는 가시를 숨기고 풀로 반환한다.
	void ClearGroundBurstSpikes();
	// 지정된 바닥 위치에 원형 경고 데칼을 표시한다.
	void ShowGroundBurstDecalAt(const FVector& BurstLocation, float LifeSpan);
	// 타격 순간 보스 앞 바닥에 균열 데칼을 표시한다.
	void ShowGroundSlamDecal();
	void ShowGroundCrackDecal();
	void ShowGroundCrackDust(const FVector& ImpactLocation, const FRotator& FacingRotation);
	bool TraceGroundCrackImpact(FVector& OutImpactLocation) const;
	void PlayClip(UAnimSequence* Clip, bool bLoop = false);
	UAnimSequence* SelectMovementAnimation(bool Hunting) const;
	UFUNCTION()
	void HandleDeath();

	// ==================================================
	// 공격별 런타임 기록과 복원 상태
	// 현재 모션·쿨다운·위치 값과 지하 복원 및 포탈 도우미의 참조를 보관한다.
	// ==================================================
	// 현재 요청한 클립을 기억해 같은 반복 클립의 재시작을 막는다. Transient이므로 에셋에 저장하지 않는다.
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> CurrentAnimation;

	// 현재 클립을 반복 재생하도록 요청했는지 기록한다.
	bool bCurrentAnimationLoops = false;

	// 현재 도약에서 이미 플레이어에게 피해를 줬는지 기록한다.
	bool bPounceDamageApplied = false;

	// 이전 피격 검사 시점의 보스 위치.
	FVector PreviousPounceLocation = FVector::ZeroVector;

	// 플레이어가 발동 거리 밖에 연속으로 머문 시간.
	float BurrowFarTime = 0.f;

	// 다음 땅굴 사용까지 남은 시간. 0이면 재사용 대기가 끝난 상태다.
	float BurrowCooldownRemaining = 0.f;

	// 다음 강타까지 남은 시간, 게임 중 감소 시키며, 0이면 사용할 수 있다.
	float GroundSlamCooldownRemaining = 0.f;
	// 다음 전방 균열 공격까지 남은 시간.
	float GroundCrackCooldownRemaining = 0.f;
	// 다음 지면 분출 패턴까지 남은 시간.
	float GroundBurstCooldownRemaining = 0.f;

	// 이번 공격에서 사용할 바닥 분출 위치들.
	TArray<FVector> GroundBurstLocations;

	// 다음에 폭발시킬 위치의 인덱스.
	int32 GroundBurstNextIndex = 0;

	// 다음 분출까지 남은 시간.
	float GroundBurstStepTimeRemaining = 0.f;

	// 첫 타격이 시간이 지나 연속 분출이 시작됐는지 기록한다.
	bool bGroundBurstSequenceStarted = false;

	// 현재 월드에서 상승하거나 유지·하강 중인 Ground Burst 가시들.
	TArray<FGroundBurstSpikeRuntime> ActiveGroundBurstSpikes;
	// 일반 C++ 기록의 weak 참조는 관찰용이다. 가시 Actor를 보유하는 강한 참조는 위 SpikePool에 있다.

	// Ground Slam 준비 시 확정한 도넛형 가시 위치들.
	TArray<FVector> GroundSlamSpikeLocations;

	// 출현할 지면 위치. 확정한 뒤에는 플레이어를 따라 갱신하지 않는다.
	// 보스 캡슐 중심 위치는 나중에 이 위치에서 높이를 보정해 계산한다.
	FVector SavedBurrowGroundLocation = FVector::ZeroVector;

	// 안전한 출현 위치를 찾고 저장했는지 기록한다.
	bool bHasBurrowDestination = false;

	// 땅굴 진입 전 설정을 저장했는지 기록한다.
	bool bBurrowSettingsSaved = false;

	// 지하에 들어가기 전의 표시 상태와 피해 허용 상태.
	bool bHiddenBeforeBurrow = false;
	bool bDamageableBeforeBurrow = true;

	// 지하에 들어가기 전 캡슐의 충돌 활성화 설정.
	TEnumAsByte<ECollisionEnabled::Type> CollisionBeforeBurrow = ECollisionEnabled::QueryAndPhysics;
	// 진입 전 캡슐 중심 위치. 출현 불가 시 돌아갈 기준점이다.
	FVector BurrowOrigin = FVector::ZeroVector;
	// 이동 방향으로 자동 회전하던 설정을 복원하기 위해 저장한다.
	bool bOrientBeforeBurrow = true;
	// 현재 진입 또는 출현 클립이 시작한 뒤 지난 시간. 무적 전환 시점을 계산한다.
	float BurrowClipElapsed = 0.f;
	// 목적지에 표시하는 전조 포탈. 보스가 지하에 숨겨져도 별도로 표시된다.
	UPROPERTY(Transient)
	TObjectPtr<ASynapseBurrowPortal> BurrowWarningActor;
	// 처음 땅굴로 들어간 장소에 표시하는 포탈.
	UPROPERTY(Transient)
	TObjectPtr<ASynapseBurrowPortal> BurrowEntryPortal;

	// 처치 후 퇴장 연출에 사용하는 포탈.
	// 기존 전투용 포탈 풀에서 가져오지만 참조와 진행 흐름은 분리한다.
	UPROPERTY(Transient)
	TObjectPtr<ASynapseBurrowPortal> EscapePortal;

	// 처치가 확정되어 일반 전투로 돌아가면 안되는 상태인지 검사한다.
	bool IsDefeatSequence() const;

	// 보스 발밑에 퇴장 포탈을 연다. 바닥이나 포탈을 확보하지 못하면 false/
	bool OpenEscapePortal();

	// 닫힘 애니메이션을 요청하고 퇴장용 참조를 해제한다.
	void CloseEscapePortal();

	// 퇴장 애니메이션 길이 또는 대체 시간 반환한다.
	float GetEscapeDuration() const;

	// 포탈 열림 대기가 끝나 보스의 진입 애니메이션을 시작헀는지 기록한다.
	bool bEscapeAnimationStarted = false;
};