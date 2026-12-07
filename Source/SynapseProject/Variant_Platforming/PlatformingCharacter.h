// 파일 역할: 플랫포밍 예제의 이동 캐릭터. 이중 점프·벽 점프·발판을 떠난 직후 유예 점프·대시와 관련 상태를 관리한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플랫폼 예제의 이동·코요테/추가/벽 점프·대시를 구현한다.
// 연결해서 읽기: 캐릭터가 카메라 컴포넌트를 만들고 EnhancedInput·벽 trace·타이머·몽타주 알림을 연결한다.
// 구분할 점: bHasDashed와 bIsDashing, 벽 점프 입력 잠금은 서로 다른 상태다. 실제 BP 효과와 몽타주 자산은 별도다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// BP 구현 지점: BlueprintImplementableEvent의 호출부는 C++에 있지만 해당 함수의 실제 처리는 위젯/액터 BP가 구현한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Animation/AnimInstance.h"
#include "PlatformingCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;
class UAnimMontage;

// ==================================================
// 플랫폼 캐릭터와 카메라 구성
// 캐릭터가 카메라 컴포넌트를 만들고 EnhancedInput·벽 trace·타이머·몽타주 알림을 연결한다.
// ==================================================
/** 플랫포밍용 3인칭 캐릭터. 길게 누르는 점프, 이중 점프, 벽 점프와 대시를 지원한다. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
// 학습 포인트: 책임 경계: ACharacter 이동 기능에 점프/대시 규칙을 더한다. 동일 클래스 구현이 기능별 cpp에 나뉘어 있다.
class APlatformingCharacter : public ACharacter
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

	/** 대시 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* DashAction;

public:
	// ==================================================
	// 입력·점프·대시 요청과 엔진 콜백
	// 입력 어댑터와 공개 동작, 효과/몽타주 종료, 착지/이동 모드 이벤트 계약을 선언한다.
	// ==================================================
	/** 생성자. */
	APlatformingCharacter();

protected:
	/** 이동 입력 시 호출된다. */
	void Move(const FInputActionValue& Value);

	/** 시점 입력 시 호출된다. */
	void Look(const FInputActionValue& Value);

	/** 대시 입력 시 호출된다. */
	void Dash();

	/** 점프를 눌렀을 때 다중 점프 조건을 검사한다. */
	void MultiJump();

	/** 벽 점프 입력 잠금을 초기화한다. */
	void ResetWallJump();

public:
	/** 조작 장치나 UI에서 전달한 이동 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);

	/** 조작 장치나 UI에서 전달한 시점 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** 조작 장치나 UI의 대시 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoDash();

	/** 조작 장치나 UI에서 전달한 점프 누름을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();

	/** 조작 장치나 UI에서 전달한 점프 누름을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();

protected:
	/** 대시 몽타주 종료 델리게이트에서 호출된다. */
	void DashMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	/** 점프 궤적 효과를 켜거나 끄도록 블루프린트에 요청한다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Platforming")
	void SetJumpTrailState(bool bEnabled);

public:
	/** 대시 상태를 종료한다. */
	void EndDash();

public:
	/** 이중 점프를 사용한 상태이면 참을 반환한다. */
	UFUNCTION(BlueprintPure, Category = "Platforming")
	bool HasDoubleJumped() const;

	/** 벽 점프를 사용한 상태이면 참을 반환한다. */
	UFUNCTION(BlueprintPure, Category = "Platforming")
	bool HasWallJumped() const;

public:
	/** 플레이 종료 시 정리한다. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 입력 액션 연결을 설정한다. */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** 착지 시 대시와 특수 점프 상태를 초기화한다. */
	virtual void Landed(const FHitResult& Hit) override;

	/** 이동 모드 변경을 기록하여 유예 시간 점프를 처리한다. */
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;

protected:
	// ==================================================
	// 점프·대시 상태와 판정 설정
	// 사용 플래그·벽 점프 타이머·trace/충격·몽타주·코요테 시각 설정을 보관한다.
	// ==================================================
	/** 메모리를 아끼기 위해 uint8 비트 필드에 저장하는 이동 상태 표시 값들. */
	uint8 bHasWallJumped : 1;
	uint8 bHasDoubleJumped : 1;
	uint8 bHasDashed : 1;
	uint8 bIsDashing : 1;

	/** 벽 점프 입력 초기화 타이머. */
	FTimerHandle WallJumpTimer;

	/** 대시 몽타주 종료 알림. */
	FOnMontageEnded OnDashMontageEnded;

	/** 벽 점프 대상을 찾기 위해 캐릭터 앞을 검사할 거리. */
	UPROPERTY(EditAnywhere, Category = "Wall Jump", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm"))
	float WallJumpTraceDistance = 50.0f;

	/** 벽 점프 검사에 사용하는 구의 반지름. */
	UPROPERTY(EditAnywhere, Category = "Wall Jump", meta = (ClampMin = 0, ClampMax = 100, Units = "cm"))
	float WallJumpTraceRadius = 25.0f;

	/** 벽 점프 시 벽에서 멀어지는 방향의 발사 속도. */
	UPROPERTY(EditAnywhere, Category = "Wall Jump", meta = (ClampMin = 0, ClampMax = 10000, Units = "cm/s"))
	float WallJumpBounceImpulse = 800.0f;

	/** 벽 점프 시 위쪽 발사 속도. */
	UPROPERTY(EditAnywhere, Category = "Wall Jump", meta = (ClampMin = 0, ClampMax = 10000, Units = "cm/s"))
	float WallJumpVerticalImpulse = 900.0f;

	/** 벽 점프 이후 점프 입력을 무시할 시간. */
	UPROPERTY(EditAnywhere, Category = "Wall Jump", meta = (ClampMin = 0, ClampMax = 5, Units = "s"))
	float DelayBetweenWallJumps = 0.1f;

	/** 대시 동작에 사용할 애니메이션 몽타주. */
	UPROPERTY(EditAnywhere, Category = "Dash")
	UAnimMontage* DashMontage;

	/** 마지막으로 낙하를 시작한 시간. */
	float LastFallTime = 0.0f;

	/** 낙하 시작 후 일반 점프를 허용할 최대 유예 시간. */
	UPROPERTY(EditAnywhere, Category = "Coyote Time", meta = (ClampMin = 0, ClampMax = 5, Units = "s"))
	float MaxCoyoteTime = 0.16f;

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
