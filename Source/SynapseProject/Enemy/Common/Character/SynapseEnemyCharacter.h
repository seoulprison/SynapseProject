// 학습 안내: ACharacter를 상속하는 일반 적. 체력 컴포넌트를 만들고 이벤트·충돌·기본 애니메이션을 연결한다.
// 함께 읽기: Docs/Study/06_Enemy_AI_KO.md (실제 호출 흐름과 확인 문제).
// 파일 역할: 일반 적의 몸과 전투 실행 담당. 체력 이벤트에 반응하고 공격·포효·피격·사망 몽타주를 관리한다. AI의 판단
// 코드와 역할이 나뉜다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// 프로젝트 설정의 설명 페이지에 저작권 고지를 입력한다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SynapseEnemyCharacter.generated.h"

class USynapseHealthComponent;
class UAnimSequence;
class UAnimMontage;
class UAudioComponent;
class USoundBase;
class USoundAttenuation;

// ==================================================
// 일반 적 전투 실행과 반응 선언
// 모션·공격 대상·체력 반응을 보유하며 AI 판단과 실제 실행의 인터페이스를 제공한다.
// ==================================================
// [상속과 역할] ACharacter의 캡슐/메시/이동 기능을 이용해 전투를 실행한다.
// AI 판단은 SynapseEnemyAIController, 체력 저장/피해 수신은 HealthComponent에 맡긴다.
UCLASS()
class SYNAPSEPROJECT_API ASynapseEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// 캐릭터 속성의 기본값을 설정한다.
	ASynapseEnemyCharacter();

	// 대상에게 공격을 시도.
	// 실제 공격을 시작했으면 true를 반환
	//  공격 시작: 대상·거리·재사용 대기·몽타주 상태를 확인하고 공격을 무작위 선택한다. 이동을 멈추고 대상을 바라보며
	//  종료 이벤트를 연결한다.
	bool TryAttack(AActor* Target);

	// 플레이어를 발견했을 때 포효 애니메이션 시작
	// 실제로 재생을 시작했다면 ture를 반환
	// 발견 포효: 사망·공격·다른 몽타주 재생 중에는 시작하지 않는다. 재생 성공 후에만 포효 상태와 종료 콜백을 설정한다.
	bool TryPlayAlert();

	// 현재 포효 애니메이션을 재생 중인지 반환
	bool IsAlerting() const { return bIsAlerting; }

	// AIController가 공격 중인지 확인할 때 사용
	bool IsAttacking() const { return bIsAttacking; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Hit")
	bool IsHitReacting() const { return bIsHitReacting; }

	virtual bool IsGameplayActive() const { return bWaveActive && !bIsDead; }

	// 맵에 배치된 좀비도 트리거 전에는 숨겨 두고, 활성화 순간부터 플레이어를 강제 추적한다.
	bool ActivateForWave(AActor* Target);
	void DeactivateForWave();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Zombie Voice")
	TObjectPtr<UAudioComponent> ZombieVoiceComponent;
	UPROPERTY(EditAnywhere, Category = "Enemy|Zombie Voice")
	TArray<TObjectPtr<USoundBase>> EmergenceVoices;
	UPROPERTY(EditAnywhere, Category = "Enemy|Zombie Voice")
	TArray<TObjectPtr<USoundBase>> ZombieHurtVoices;
	UPROPERTY(EditAnywhere, Category = "Enemy|Zombie Voice")
	TObjectPtr<USoundAttenuation> ZombieVoiceAttenuation;
	UPROPERTY(EditAnywhere, Category = "Enemy|Zombie Voice", meta = (ClampMin = "0.0"))
	float ZombieVoiceVolume = 1.f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Zombie Voice")
	int32 EmergenceVoicesPlayed = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Zombie Voice")
	int32 ZombieHurtVoicesPlayed = 0;

	// AIController가 공격 거리를 확인할 때 사용
	float GetAttackRange() const { return AttackRange; }

	// 공격 애니메이션의 타격 알림에서 호출
	UFUNCTION(BlueprintCallable, Category = "Enemy|Attack")
	// 타격 시점 처리: 실제 공격 몽타주 재생 중 한 번만 판정한다. 현재 거리·정면 각도·벽 가림을 다시 확인하므로 준비 중
	// 회피할 수 있다.
	void ApplyAttackDamage();

	// 순찰할 때 사용할 걷기 속도
	float GetPatrolSpeed() const { return PatrolSpeed; }

	// 플레이어를 추적할 때 사용할 달리기 속도
	float GetChaseSpeed() const { return ChaseSpeed; }

protected:
	void PlayZombieVoice(bool bHurt);
	void ResetZombieVoice();
	double NextZombieHurtVoiceAt = 0.0;
	int32 LastZombieHurtVoiceIndex = INDEX_NONE;
	bool bLastZombieVoiceWasHurt = false;
	float ZombieInstanceVoicePitch = 1.f;
	// 풀링 좀비가 사용한다. 기존 인간 적의 소총 피격 전술은 그대로 유지한다.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Hit")
	bool bFreezeMovementDuringHit = false;
	bool bIsHitReacting = false;
	bool bWaveActive = true;
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveHitMontage;
	FTimerHandle HitReactionTimer;
	void FinishHitReaction();
	void HandleHitMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	// [보유 객체] 생성자 CreateDefaultSubobject로 이 캐릭터에 체력 컴포넌트를 구성한다.
	// UPROPERTY + TObjectPtr는 GC가 추적하는 강한 객체 참조다. 보유 참조와 엔진의 Actor 수명은 구분한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USynapseHealthComponent> HealthComponent;

	// 게임 시작 또는 액터 생성 후 호출된다.
	// 시작: 적 전용 충돌과 회피 설정을 적용하고 체력 변경·사망 이벤트를 구독한다. 대기는 애니메이션 블루프린트가
	// 담당한다.
	virtual void BeginPlay() override;

	// 종료: 공격을 취소하고 체력 관련 이벤트 연결을 해제한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 평소 반복 재생할 대기 애니메이션.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Animation")
	TObjectPtr<UAnimSequence> IdleAnimation;

	// 살아 있는 상태에서 맞았을 때 사용할 애니메이션들.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Animation")
	TArray<TObjectPtr<UAnimMontage>> HitAnimations;

	// 사망할 때 사용할 애니메이션들.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Animation")
	TArray<TObjectPtr<UAnimMontage>> DeathAnimations;

	// 플레이어를 처음 발견했을 때 재생할 포효 몽타주
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Alert")
	TObjectPtr<UAnimMontage> AlertAnimation;

	// 현재 포효 동작을 수행 중인지
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Alert")
	bool bIsAlerting = false;

	// 현재 재생 중인 포효 몽타주
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveAlertMontage;

	// 포효 몽타주가 끝나거나 중단되었을 때 호출
	// 포효 종료: 현재 관리 중인 몽타주가 끝난 경우에만 포효 상태와 참조를 비운다.
	void HandleAlertMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	// 공격할 때 사용할 몽타주들
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Attack")
	TArray<TObjectPtr<UAnimMontage>> AttackAnimations;

	// 공격을 시작할 거리, 단위 cm
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Attack", meta = (ClampMin = "0.0"))
	float AttackRange = 200.0f;

	// 한 번의 타격으로 줄 피해량
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Attack", meta = (ClampMin = "0.0"))
	float AttackDamage = 10.0f;

	// 공격 종료 후 다음 공격까지 기다리는 시간. 단위 : 초
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Attack", meta = (ClampMin = "0.0"))
	float AttackCooldown = 1.5f;

	// 현재 공격 동작을 수행 중인지
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Attack")
	bool bIsAttacking = false;

	// 이번 공격의 대상
	UPROPERTY()
	TWeakObjectPtr<AActor> AttackTarget;
	// 공격 대상은 별도로 생성하지 않는다. 대상이 사라질 수 있어 실제 타격 때 다시 유효성을 확인한다.

	// 현재 재생 중인 공격 몽타주
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveAttackMontage;

	// 한 번의 공격에서 중복 타격을 막음
	bool bAttackDamageApplied = false;
	// bool/double 같은 일반 값은 GC 대상 객체가 아니다. 이 플래그는 한 공격의 중복 피해를 막는다.

	// 다음 공격을 시작할 수 있는 게임 시간
	double NextAttackAllowedTime = 0.0;

	// 공격 몽타주가 끝나거나 중단되었을 때 호출
	// 공격 종료: 대상과 몽타주 참조를 비우고 정상 종료·중단 모두 다음 공격 대기를 설정한다.
	void HandleAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	// 피격이나 사망 시 진행 중인 공격을 취소
	// 공격 취소: 먼저 피해 가능 상태를 해제한 뒤 몽타주를 멈춘다. 정지 과정에서 알림이 와도 취소된 공격이 피해를 주지
	// 않게 한다.
	void CancelAttack();

	// 사망 처리가 중복 실행되지 않도록 기록
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Animation")
	bool bIsDead = false;

	// 체력이 바뀌었을 때 호출된다.
	UFUNCTION()
	// 피격 반응: 체력이 줄었고 아직 살아 있다면 공격·추적을 중단하고 피격 몽타주를 선택한다. 회복 이벤트에는 반응하지
	// 않는다.
	void HandleHealthChanged(float PreviousHealth, float CurrentHealth, float MaxHealth);

	// 체력이 0이 되었을 때 호출된다.
	UFUNCTION()
	// 사망: 중복 처리를 막고 공격·이동·피해·충돌을 중단한 뒤 사망 몽타주를 재생한다.
	void HandleDeath();

	// 살아 있으면 대기 애니메이션으로 돌아간다.
	// 대기 재생 준비: 지정된 애니메이션 블루프린트가 있는지 확인하고 메시를 해당 재생 모드로 전환한다.
	void PlayIdleAnimation();

	// 순찰 중 이동속도
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float PatrolSpeed = 100.0f;

	// 플레이어 추적 중 이동속도
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float ChaseSpeed = 450.0f;

public:
	// 매 프레임 호출된다.
	// 부모 Tick만 호출하는 확장 자리다. 생성자에서 기본 Tick을 비활성화했으므로 현재 별도 전투 판단은 여기서 하지
	// 않는다.
	virtual void Tick(float DeltaTime) override;

	// 입력에 기능을 연결할 때 호출된다.
	// 현재는 부모의 입력 설정만 유지한다. 일반 적의 판단은 AI 컨트롤러에서 수행한다.
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
};
