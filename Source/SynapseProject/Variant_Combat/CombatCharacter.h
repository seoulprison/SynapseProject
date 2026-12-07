// 파일 역할: 전투 예제의 플레이어 캐릭터. 연속 공격 입력 저장, 차지 유지, 피격·사망·재생성을 처리한다. 프로젝트의 총격 플레이어와 별개다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 캐릭터의 입력·근접 공격·자체 체력·사망을 담당한다.
// 연결해서 읽기: 캐릭터가 카메라와 체력 위젯 컴포넌트를 만들고 AnimNotify/전투 인터페이스/플레이어 컨트롤러와 연결된다.
// 구분할 점: CurrentHP/MaxHP는 이 예제의 자체 체계다. SynapseHealthComponent의 체력과 같은 저장소로 읽지 않는다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// 포인터 읽기: TObjectPtr<T>는 객체 참조를 감싼 타입이다. UPROPERTY와 함께 추적되며 .Get()은 T* 접근을 제공한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// BP 구현 지점: BlueprintImplementableEvent의 호출부는 C++에 있지만 해당 함수의 실제 처리는 위젯/액터 BP가 구현한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CombatAttacker.h"
#include "CombatDamageable.h"
#include "Animation/AnimInstance.h"
#include "CombatCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;
class UCombatLifeBar;
class UWidgetComponent;

DECLARE_LOG_CATEGORY_EXTERN(LogCombatCharacter, Log, All);

// ==================================================
// 전투 캐릭터 구성과 기본 체력
// 캐릭터가 카메라와 체력 위젯 컴포넌트를 만들고 AnimNotify/전투 인터페이스/플레이어 컨트롤러와 연결된다.
// ==================================================
/** 근접 전투용 3인칭 캐릭터. 연속 공격, 누르고 유지하는 차지 공격, 피해와 피격 반응, 사망 및 재생성을 처리한다. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
// 학습 포인트: 상속 읽기: 실제 이동 캐릭터는 ACharacter이고, 두 ICombat 인터페이스는 공격/피해 함수를 공통 계약으로 호출하게 한다.
class ACombatCharacter : public ACharacter, public ICombatAttacker, public ICombatDamageable
{
	GENERATED_BODY()

	/** 캐릭터 뒤에 카메라를 배치하는 스프링 암. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** 추적 카메라. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/** 체력바 위젯 컴포넌트. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UWidgetComponent* LifeBar;

protected:
	/** 점프 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;

	/** 이동 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;

	/** 시점 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* LookAction;

	/** 마우스 시점 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MouseLookAction;

	/** 연속 공격 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ComboAttackAction;

	/** 차지 공격 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ChargedAttackAction;

	/** 카메라 좌우 위치 전환 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ToggleCameraAction;

	/** 재생성 시 사용할 최대 체력. */
	UPROPERTY(EditAnywhere, Category = "Damage", meta = (ClampMin = 0, ClampMax = 100))
	float MaxHP = 5.0f;

	/** 현재 체력. */
	UPROPERTY(VisibleAnywhere, Category = "Damage")
	float CurrentHP = 0.0f;

	/** 체력바 내부를 채우는 색상. */
	UPROPERTY(EditAnywhere, Category = "Damage")
	FLinearColor LifeBarColor;

	/** 피격 래그돌 물리에 사용하는 골반 뼈 이름. */
	UPROPERTY(EditAnywhere, Category = "Damage")
	FName PelvisBoneName;

	/** 체력바 위젯 참조. */
	UPROPERTY(EditAnywhere, Category = "Damage")
	// 학습 포인트: 참조/GC: LifeBar 컴포넌트에서 조회한 위젯 인스턴스를 UPROPERTY로 보관한다. 위젯 클래스 선택과는 다른 참조다.
	TObjectPtr<UCombatLifeBar> LifeBarWidget;

	// ==================================================
	// 근접 판정·몽타주·제거 예약 데이터
	// 입력 캐시, sweep 범위·피해, 콤보/차지 섹션과 카메라·재생성 설정을 선언한다.
	// ==================================================
	/** 연속 공격이 아닌 일반 공격 입력을 유효하게 보관할 최대 시간. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack", meta = (ClampMin = 0, ClampMax = 5, Units = "s"))
	float AttackInputCacheTimeTolerance = 1.0f;

	/** 마지막 공격 버튼을 누른 시간. */
	float CachedAttackInputTime = 0.0f;

	/** 참이면 현재 공격 애니메이션을 재생 중이다. */
	bool bIsAttacking = false;

	/** 근접 공격 구 스윕이 캐릭터 앞쪽으로 뻗는 거리. */
	UPROPERTY(
		EditAnywhere, Category = "Melee Attack|Trace", meta = (ClampMin = 0, ClampMax = 500, Units = "cm"))
	float MeleeTraceDistance = 75.0f;

	/** 근접 공격 구 스윕의 반지름. */
	UPROPERTY(
		EditAnywhere, Category = "Melee Attack|Trace", meta = (ClampMin = 0, ClampMax = 200, Units = "cm"))
	float MeleeTraceRadius = 75.0f;

	/** 캐릭터 앞의 적에게 공격 예고를 보낼 검사 거리. */
	UPROPERTY(
		EditAnywhere, Category = "Melee Attack|Trace", meta = (ClampMin = 0, ClampMax = 500, Units = "cm"))
	float DangerTraceDistance = 300.0f;

	/** 적에게 공격 예고를 보낼 구 스윕의 반지름. */
	UPROPERTY(
		EditAnywhere, Category = "Melee Attack|Trace", meta = (ClampMin = 0, ClampMax = 200, Units = "cm"))
	float DangerTraceRadius = 100.0f;

	/** 근접 공격 한 번의 피해량. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Damage", meta = (ClampMin = 0, ClampMax = 100))
	float MeleeDamage = 1.0f;

	/** 근접 공격으로 밀어낼 충격량. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Damage",
		meta = (ClampMin = 0, ClampMax = 1000, Units = "cm/s"))
	float MeleeKnockbackImpulse = 250.0f;

	/** 근접 공격으로 위로 띄울 충격량. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Damage",
		meta = (ClampMin = 0, ClampMax = 1000, Units = "cm/s"))
	float MeleeLaunchImpulse = 300.0f;

	/** 연속 공격에 사용하는 애니메이션 몽타주. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Combo")
	UAnimMontage* ComboAttackMontage;

	/** 연속 공격 각 단계에 대응하는 몽타주 섹션 이름. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Combo")
	TArray<FName> ComboSectionNames;

	/** 연속 공격 입력을 유효하게 보관할 최대 시간. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Combo", meta = (ClampMin = 0, ClampMax = 5, Units = "s"))
	float ComboInputCacheTimeTolerance = 0.45f;

	/** 현재 연속 공격 단계의 인덱스. */
	int32 ComboCount = 0;

	/** 차지 공격에 사용하는 애니메이션 몽타주. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged")
	UAnimMontage* ChargedAttackMontage;

	/** 차지 반복에 해당하는 몽타주 섹션 이름. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged")
	FName ChargeLoopSection;

	/** 실제 공격에 해당하는 몽타주 섹션 이름. */
	UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged")
	FName ChargeAttackSection;

	/** 플레이어가 차지 공격 입력을 계속 누르고 있는지 기록한다. */
	bool bIsChargingAttack = false;

	/** 참이면 차지 유지 검사를 한 번 이상 수행했다. */
	bool bHasLoopedChargedAttack = false;

	/** 캐릭터 사망 중 카메라 스프링 암 길이. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm"))
	float DeathCameraDistance = 400.0f;

	/** 캐릭터 재생성 시 카메라 스프링 암 길이. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm"))
	float DefaultCameraDistance = 100.0f;

	/** 캐릭터를 다시 생성하기까지의 대기 시간. */
	UPROPERTY(EditAnywhere, Category = "Respawn", meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float RespawnTime = 3.0f;

	/** 공격 몽타주 종료 알림. */
	FOnMontageEnded OnAttackMontageEnded;

	/** 캐릭터 재생성 타이머. */
	FTimerHandle RespawnTimer;

	/** 래그돌 애니메이션 이후 복원할 메시 변환의 사본. */
	FTransform MeshStartingTransform;

public:
	// ==================================================
	// 입력 어댑터와 공격 요청 계약
	// 입력 콜백·UI 호출·몽타주 처리·공격 인터페이스의 공개 진입점을 선언한다.
	// ==================================================
	/** 생성자. */
	ACombatCharacter();

protected:
	/** 이동 입력 시 호출된다. */
	void Move(const FInputActionValue& Value);

	/** 시점 입력 시 호출된다. */
	void Look(const FInputActionValue& Value);

	/** 연속 공격 입력 시 호출된다. */
	void ComboAttackPressed();

	/** 연속 공격 입력을 누를 때 호출된다. */
	void ChargedAttackPressed();

	/** 연속 공격 입력을 놓을 때 호출된다. */
	void ChargedAttackReleased();

	/** 카메라 좌우 전환 입력 시 호출된다. */
	void ToggleCamera();

	/** 카메라 좌우 전환을 애니메이션으로 처리하는 블루프린트 확장 지점. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void BP_ToggleCamera();

public:
	/** 조작 장치나 UI에서 전달한 이동 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);

	/** 조작 장치나 UI에서 전달한 시점 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** 조작 장치나 UI의 연속 공격 누름 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoComboAttackStart();

	/** 조작 장치나 UI의 연속 공격 해제 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoComboAttackEnd();

	/** 조작 장치나 UI의 차지 공격 누름 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoChargedAttackStart();

	/** 조작 장치나 UI의 차지 공격 해제 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoChargedAttackEnd();

protected:
	/** 캐릭터의 현재 체력을 최대값으로 초기화한다. */
	void ResetHP();

	/** 연속 공격을 실행한다. */
	void ComboAttack();

	/** 차지 공격을 실행한다. */
	void ChargedAttack();

	/** 공격 몽타주가 끝나면 델리게이트를 통해 호출된다. */
	void AttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

public:
	// 공격자 인터페이스 구현 시작.

	/** 공격의 충돌 검사를 수행한다. */
	virtual void DoAttackTrace(FName DamageSourceBone) override;

	/** 연속 공격 연결 여부를 검사한다. */
	virtual void CheckCombo() override;

	/** 차지 공격 입력 유지 여부를 검사한다. */
	virtual void CheckChargedAttack() override;

	// 공격자 인터페이스 구현 끝.

	// 피해 수신 인터페이스 구현 시작.

	/** 주변 적에게 공격이 다가옴을 알려 반응할 기회를 준다. */
	void NotifyEnemiesOfIncomingAttack();

	// ==================================================
	// 피해·엔진 수명과 BP 효과
	// 피해 인터페이스와 사망·착지·초기화 콜백, BP 효과 및 카메라 조회를 선언한다.
	// ==================================================
	/** 피해와 밀려남 이벤트를 처리한다. */
	virtual void ApplyDamage(float Damage, AActor* DamageCauser, const FVector& DamageLocation,
	                         const FVector& DamageImpulse) override;

	/** 사망 이벤트를 처리한다. */
	virtual void HandleDeath() override;

	/** 회복 이벤트를 처리한다. */
	virtual void ApplyHealing(float Healing, AActor* Healer) override;

	/** 다가오는 공격에 반응할 수 있도록 알린다. */
	virtual void NotifyDanger(const FVector& DangerLocation, AActor* DangerSource) override;

	// 피해 수신 인터페이스 구현 끝.

	/** 재생성 타이머가 호출하여 캐릭터 제거와 재생성 흐름을 시작한다. */
	void RespawnCharacter();

public:
	/** 기본 피해 수신 함수를 재정의한다. */
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent,
	                         AController* EventInstigator, AActor* DamageCauser) override;

	/** 착지 시 피격 래그돌 물리를 초기화한다. */
	virtual void Landed(const FHitResult& Hit) override;

protected:
	/** 공격 적중 효과를 재생하는 블루프린트 처리 함수. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void DealtDamage(float Damage, const FVector& ImpactPoint);

	/** 피격 효과를 재생하는 블루프린트 처리 함수. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void ReceivedDamage(float Damage, const FVector& ImpactPoint, const FVector& DamageDirection);

protected:
	/** 초기화. */
	virtual void BeginPlay() override;

	/** 종료 시 정리. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 입력 연결을 설정한다. */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** 빙의 시 초기화를 처리한다. */
	virtual void NotifyControllerChanged() override;

public:
	/** 카메라 스프링 암 하위 객체를 반환한다. */
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const
	{
		return CameraBoom;
	}

	/** 추적 카메라 하위 객체를 반환한다. */
	FORCEINLINE class UCameraComponent* GetFollowCamera() const
	{
		return FollowCamera;
	}
};
