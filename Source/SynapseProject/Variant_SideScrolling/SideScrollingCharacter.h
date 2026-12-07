// 파일 역할: 횡스크롤 플레이어. 이동·다중 점프·벽 점프·발판 내려가기·주변 상호작용과 물리 물체 밀기를 처리한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 평면 이동·점프·아래 통과·상호작용을 구현한다.
// 연결해서 읽기: 카메라 컴포넌트, EnhancedInput, 벽/바닥 trace, 벽 점프 타이머, 상호작용 인터페이스를 연결한다.
// 구분할 점: SoftCollisionObjectType 응답을 바꾸는 SetSoftCollision과 bHasWallJumped 입력 잠금을 구분한다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SideScrollingCharacter.generated.h"

class UCameraComponent;
class UInputAction;
struct FInputActionValue;

// ==================================================
// 횡스크롤 캐릭터와 이동 설정
// 카메라 컴포넌트, EnhancedInput, 벽/바닥 trace, 벽 점프 타이머, 상호작용 인터페이스를 연결한다.
// ==================================================
/** 플레이어가 조종하는 횡스크롤 캐릭터. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
// 학습 포인트: 구성/상속: ACharacter의 이동·캡슐·메시를 사용하고 카메라 컴포넌트를 추가한다. 횡스크롤 평면/점프/충돌 규칙은 구현 cpp에 있다.
class ASideScrollingCharacter : public ACharacter
{
	GENERATED_BODY()

	/** 플레이어 카메라. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* Camera;

protected:
	/** 이동 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;

	/** 점프 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;

	/** 발판에서 내려가기 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* DropAction;

	/** 상호작용 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* InteractAction;

	// ==================================================
	// 점프·상호작용·통과 설정과 상태
	// 충격/거리·벽 점프·통과 채널·코요테 시간·입력 캐시 및 사용 상태를 선언한다.
	// ==================================================
	/** 공중에서 물리 객체를 직접 밀어내는 충격량. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling|Jump")
	float JumpPushImpulse = 600.0f;

	/** 상호작용 가능한 최대 거리. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling|Interaction")
	float InteractionRadius = 200.0f;

	/** 벽 점프 운동을 유지하기 위해 이동 입력을 잠글 시간. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling|Wall Jump")
	float DelayBetweenWallJumps = 0.3f;

	/** 벽 점프를 위해 캐릭터 앞을 검사할 거리. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling|Wall Jump")
	float WallJumpTraceDistance = 50.0f;

	/** 벽 점프 시 캐릭터에 적용할 수평 발사 속도. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling|Wall Jump")
	float WallJumpHorizontalImpulse = 500.0f;

	/** 벽 점프의 수직 점프 속도에 곱하는 배율. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling|Wall Jump")
	float WallJumpVerticalMultiplier = 1.4f;

	/** 통과형 발판을 아래로 내려갈 때 검사할 충돌 객체 타입. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling|Soft Platforms")
	TEnumAsByte<ECollisionChannel> SoftCollisionObjectType;

	/** 통과형 발판 확인을 위해 아래로 검사할 거리. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling|Soft Platforms")
	float SoftCollisionTraceDistance = 1000.0f;

	/** 마지막으로 낙하를 시작한 시간. */
	float LastFallTime = 0.0f;

	/** 낙하 시작 후 일반 점프를 허용할 최대 유예 시간. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling|Coyote Time",
		meta = (ClampMin = 0, ClampMax = 5, Units = "s"))
	float MaxCoyoteTime = 0.16f;

	/** 벽 점프 입력 잠금 타이머. */
	FTimerHandle WallJumpTimer;

	/** 마지막으로 받은 수평 이동 입력 값. */
	float ActionValueY = 0.0f;

	/** 마지막으로 받은 발판 내려가기 축 입력 값. */
	float DropValue = 0.0f;

	/** 참이면 이미 벽 점프를 사용했다. */
	bool bHasWallJumped = false;

	/** 참이면 이미 이중 점프를 사용했다. */
	bool bHasDoubleJumped = false;

	/** 참이면 횡스크롤 축을 따라 이동 중이다. */
	bool bMovingHorizontally = false;

public:
	// ==================================================
	// 구성·엔진 이벤트와 조작 계약
	// 수명/입력/충돌/착지 이벤트와 이동·점프·아래 통과·상호작용 함수를 선언한다.
	// ==================================================
	/** 생성자. */
	ASideScrollingCharacter();

protected:
	/** 플레이 종료 시 정리한다. */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** 입력 액션과 처리 함수의 연결을 초기화한다. */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** 충돌을 처리한다. */
	virtual void NotifyHit(class UPrimitiveComponent* MyComp, AActor* Other,
	                       class UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation,
	                       FVector HitNormal,
	                       FVector NormalImpulse, const FHitResult& Hit) override;

	/** 착지를 처리한다. */
	virtual void Landed(const FHitResult& Hit) override;

	/** 이동 모드 변경을 기록하여 유예 시간 점프를 처리한다. */
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;

protected:
	/** 이동 입력 시 호출된다. */
	void Move(const FInputActionValue& Value);

	/** 발판 내려가기 입력 시 호출된다. */
	void Drop(const FInputActionValue& Value);

	/** 발판 내려가기 입력을 놓으면 호출된다. */
	void DropReleased(const FInputActionValue& Value);

public:
	/** 조작 장치나 UI에서 전달한 이동 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Forward);

	/** 조작 장치나 UI의 발판 내려가기 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoDrop(float Value);

	/** 조작 장치나 UI에서 전달한 점프 누름을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();

	/** 조작 장치나 UI에서 전달한 점프 누름을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();

	/** 조작 장치나 UI의 상호작용 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoInteract();

protected:
	/** 특수 점프 로직을 처리한다. */
	void MultiJump();

	/** 발판의 통과형 충돌을 검사한다. */
	void CheckForSoftCollision();

	/** 벽 점프 후 타이머가 호출하여 입력 잠금을 해제한다. */
	void ResetWallJump();

public:
	/** 통과형 충돌 응답을 설정한다. 참이면 통과, 거짓이면 막힘이다. */
	void SetSoftCollision(bool bEnabled);

public:
	/** 이중 점프를 사용한 상태이면 참을 반환한다. */
	UFUNCTION(BlueprintPure, Category = "Side Scrolling")
	bool HasDoubleJumped() const;

	/** 벽 점프를 사용한 상태이면 참을 반환한다. */
	UFUNCTION(BlueprintPure, Category = "Side Scrolling")
	bool HasWallJumped() const;
};
