// 파일 역할: 전투 예제의 적 캐릭터. 연속/차지 공격, 피격 래그돌, 위험 알림과 상태 트리 완료 이벤트를 제공한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 적의 AI 공격·자체 체력·위험 기록·사망/착지 통지를 담당한다.
// 연결해서 읽기: AI 공격 작업이 이 적을 호출하고 적은 공격 완료·착지 delegate와 사망 multicast로 결과를 알린다.
// 구분할 점: 공격 완료 통지와 사망 통지는 서로 다른 delegate다. CurrentHP는 예제 내부 체력이다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// BP 구현 지점: BlueprintImplementableEvent의 호출부는 C++에 있지만 해당 함수의 실제 처리는 위젯/액터 BP가 구현한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CombatAttacker.h"
#include "CombatDamageable.h"
#include "Animation/AnimMontage.h"
#include "Engine/TimerHandle.h"
#include "CombatEnemy.generated.h"

class UWidgetComponent;
class UCombatLifeBar;
class UAnimMontage;

/** 상태 트리에서 사용하는 공격 애니메이션 완료 알림. */
DECLARE_DELEGATE(FOnEnemyAttackCompleted);

/** 상태 트리에서 사용하는 착지 알림. */
DECLARE_DELEGATE(FOnEnemyLanded);

/** 적 사망 알림. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemyDied);

// ==================================================
// 적 구성과 체력 기본값
// AI 공격 작업이 이 적을 호출하고 적은 공격 완료·착지 delegate와 사망 multicast로 결과를 알린다.
// ==================================================
/** 전투 기능을 가진 AI 캐릭터. 연결된 AI 컨트롤러가 상태 트리로 행동을 실행한다. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
// 학습 포인트: 관계 읽기: StateTree는 이 적의 공개 AI 공격 함수와 delegate를 사용한다. 플레이어 입력 캐시와 AI 공격 반복 규칙은 별개다.
class ACombatEnemy : public ACharacter, public ICombatAttacker, public ICombatDamageable
{
	GENERATED_BODY()

	/** 체력바 위젯 컴포넌트. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UWidgetComponent* LifeBar;

public:
	/** 생성자. */
	ACombatEnemy();

protected:
	/** 재생성 시 사용할 최대 체력. */
	UPROPERTY(EditAnywhere, Category = "Damage")
	float MaxHP = 3.0f;

public:
	/** 현재 체력. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = 0, ClampMax = 100))
	float CurrentHP = 0.0f;

protected:
	/** 피격 래그돌 물리에 사용하는 골반 뼈 이름. */
	UPROPERTY(EditAnywhere, Category = "Damage")
	FName PelvisBoneName;

	/** 체력바 위젯 참조. */
	UPROPERTY(EditAnywhere, Category = "Damage")
	UCombatLifeBar* LifeBarWidget;

	// ==================================================
	// AI 공격·제거 예약과 위험 데이터
	// 근접 피해·콤보/차지 반복·사망 예약·마지막 위험 위치와 시각을 보관한다.
	// ==================================================
	/** 참이면 현재 공격 애니메이션을 재생 중이다. */
	bool bIsAttacking = false;

	/** 근접 공격 구 스윕이 캐릭터 앞쪽으로 뻗는 거리. */
	UPROPERTY(
		EditAnywhere, Category = "Melee Attack|Trace", meta = (ClampMin = 0, ClampMax = 500, Units = "cm"))
	float MeleeTraceDistance = 75.0f;

	/** 근접 공격 구 스윕의 반지름. */
	UPROPERTY(
		EditAnywhere, Category = "Melee Attack|Trace", meta = (ClampMin = 0, ClampMax = 500, Units = "cm"))
	float MeleeTraceRadius = 50.0f;

	/** 근접 공격 한 번의 피해량. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Damage", meta = (ClampMin = 0, ClampMax = 100))
	float MeleeDamage = 1.0f;

	/** 근접 공격으로 밀어낼 충격량. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Damage",
		meta = (ClampMin = 0, ClampMax = 1000, Units = "cm/s"))
	float MeleeKnockbackImpulse = 150.0f;

	/** 근접 공격으로 위로 띄울 충격량. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Damage",
		meta = (ClampMin = 0, ClampMax = 1000, Units = "cm/s"))
	float MeleeLaunchImpulse = 350.0f;

	/** 연속 공격에 사용하는 애니메이션 몽타주. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Combo")
	UAnimMontage* ComboAttackMontage;

	/** 연속 공격 각 단계에 대응하는 몽타주 섹션 이름. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Combo")
	TArray<FName> ComboSectionNames;

	/** 이번 연속 공격에서 실행할 목표 공격 횟수. */
	int32 TargetComboCount = 0;

	/** 현재 연속 공격 단계의 인덱스. */
	int32 CurrentComboAttack = 0;

	/** 차지 공격에 사용하는 애니메이션 몽타주. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged")
	UAnimMontage* ChargedAttackMontage;

	/** 차지 반복에 해당하는 몽타주 섹션 이름. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged")
	FName ChargeLoopSection;

	/** 실제 공격에 해당하는 몽타주 섹션 이름. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged")
	FName ChargeAttackSection;

	/** AI가 차지 동작을 반복할 최소 횟수. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged", meta = (ClampMin = 1, ClampMax = 20))
	int32 MinChargeLoops = 2;

	/** AI가 차지 동작을 반복할 최대 횟수. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged", meta = (ClampMin = 1, ClampMax = 20))
	int32 MaxChargeLoops = 5;

	/** 이번 차지 공격의 목표 반복 횟수. */
	int32 TargetChargeLoops = 0;

	/** 현재까지 차지 동작을 반복한 횟수. */
	int32 CurrentChargeLoop = 0;

	/** 사망 후 캐릭터를 맵에서 제거하기까지의 대기 시간. */
	UPROPERTY(EditAnywhere, Category = "Death")
	float DeathRemovalTime = 5.0f;

	/** 적 사망 처리 타이머. */
	FTimerHandle DeathTimer;

	/** 공격 몽타주 종료 알림. */
	FOnMontageEnded OnAttackMontageEnded;

	/** 마지막으로 기록한 공격이 들어온 위치. */
	FVector LastDangerLocation = FVector::ZeroVector;

	/** 마지막으로 공격받은 게임 시간. */
	float LastDangerTime = -1000.0f;

public:
	// ==================================================
	// AI 완료 통지와 공격 계약
	// StateTree/스포너용 delegate와 AI 공격·위험 조회·공격 인터페이스 진입점을 선언한다.
	// ==================================================
	/** 상태 트리 작업에 공격 완료를 알리는 내부 델리게이트. */
	FOnEnemyAttackCompleted OnAttackCompleted;

	/** 상태 트리 작업용 내부 착지 알림. 작업에서 람다를 연결하기 위해 기본 착지 델리게이트 대신 사용한다. */
	FOnEnemyLanded OnEnemyLanded;

	/** 외부 구독자가 적의 사망에 대응할 수 있도록 알리는 이벤트. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnEnemyDied OnEnemyDied;

public:
	/** AI가 연속 공격을 시작한다. 공격 횟수는 캐릭터가 결정한다. */
	void DoAIComboAttack();

	/** AI가 차지 공격을 시작한다. 차지 시간은 캐릭터가 결정한다. */
	void DoAIChargedAttack();

	/** 공격 몽타주가 끝나면 델리게이트를 통해 호출된다. */
	void AttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	/** 마지막으로 공격받은 위치를 반환한다. */
	const FVector& GetLastDangerLocation() const;

	/** 마지막으로 공격받은 게임 시간을 반환한다. */
	float GetLastDangerTime() const;

public:
	// 공격자 인터페이스 구현 시작.

	/** 공격 충돌 검사를 수행한다. */
	virtual void DoAttackTrace(FName DamageSourceBone) override;

	/** 연속 공격의 다음 단계를 이어갈지 검사한다. */
	UFUNCTION(BlueprintCallable, Category = "Attacker")
	virtual void CheckCombo() override;

	/** 차지 공격의 준비 동작을 반복할지 검사한다. */
	UFUNCTION(BlueprintCallable, Category = "Attacker")
	virtual void CheckChargedAttack() override;

	// 공격자 인터페이스 구현 끝.

	// 피해 수신 인터페이스 구현 시작.

	// ==================================================
	// 피해·제거·착지와 생명주기
	// 피해/회복/위험 처리, 제거 콜백, 착지 알림과 BP 효과 및 초기화/정리를 선언한다.
	// ==================================================
	/** 피해와 밀려남 이벤트를 처리한다. */
	virtual void ApplyDamage(float Damage, AActor* DamageCauser, const FVector& DamageLocation,
	                         const FVector& DamageImpulse) override;

	/** 사망 이벤트를 처리한다. */
	virtual void HandleDeath() override;

	/** 회복 이벤트를 처리한다. */
	virtual void ApplyHealing(float Healing, AActor* Healer) override;

	/** 다가오는 공격에 적이 반응하도록 알린다. */
	virtual void NotifyDanger(const FVector& DangerLocation, AActor* DangerSource) override;

	// 피해 수신 인터페이스 구현 끝.

protected:
	/** 사망한 캐릭터를 맵에서 제거한다. */
	void RemoveFromLevel();

public:
	/** 기본 피해 수신 함수를 재정의한다. */
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent,
	                         AController* EventInstigator, AActor* DamageCauser) override;

	/** 착지 시 피격 래그돌 물리를 초기화한다. */
	virtual void Landed(const FHitResult& Hit) override;

protected:
	/** 피격 효과를 재생하는 블루프린트 처리 함수. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void ReceivedDamage(float Damage, const FVector& ImpactPoint, const FVector& DamageDirection);

protected:
	/** 게임 실행 초기화. */
	virtual void BeginPlay() override;

	/** 플레이 종료 시 정리한다. */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;
};
