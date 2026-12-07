// 파일 역할: SideScrollingCharacter의 입력 액션 연결과 이동·시점·행동 입력 전달.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 평면 이동·점프·아래 통과·상호작용을 구현한다.
// 연결해서 읽기: 카메라 컴포넌트, EnhancedInput, 벽/바닥 trace, 벽 점프 타이머, 상호작용 인터페이스를 연결한다.
// 구분할 점: SoftCollisionObjectType 응답을 바꾸는 SetSoftCollision과 bHasWallJumped 입력 잠금을 구분한다.
// 구현 읽기: 입력 전용 cpp: EnhancedInput 콜백을 평면 이동·점프·아래 통과·상호작용 요청으로 연결한다.
// 구현 읽기: ActionValueY/DropValue는 나중의 벽 점프·통과 판단에 쓰이는 값 캐시다. 입력 객체 자체를 소유하지 않는다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "SideScrollingCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "InputActionValue.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Engine/World.h"
#include "SideScrollingInteractable.h"
#include "Kismet/KismetMathLibrary.h"
#include "TimerManager.h"

// ==================================================
// 횡스크롤 입력 액션 연결
// 카메라 컴포넌트, EnhancedInput, 벽/바닥 trace, 벽 점프 타이머, 상호작용 인터페이스를 연결한다.
// ==================================================
// 기능: 입력 액션과 처리 함수의 연결을 초기화한다.
void ASideScrollingCharacter::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// 입력 액션에 처리 함수를 연결한다.
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// 점프 입력.
		EnhancedInputComponent->BindAction(
			JumpAction, ETriggerEvent::Started, this, &ASideScrollingCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(
			JumpAction, ETriggerEvent::Completed, this, &ASideScrollingCharacter::DoJumpEnd);

		// 상호작용 입력.
		EnhancedInputComponent->BindAction(
			InteractAction, ETriggerEvent::Triggered, this, &ASideScrollingCharacter::DoInteract);

		// 이동 입력.
		EnhancedInputComponent->BindAction(
			MoveAction, ETriggerEvent::Triggered, this, &ASideScrollingCharacter::Move);

		// 발판에서 내려가기 입력.
		EnhancedInputComponent->BindAction(
			DropAction, ETriggerEvent::Triggered, this, &ASideScrollingCharacter::Drop);
		EnhancedInputComponent->BindAction(
			DropAction, ETriggerEvent::Completed, this, &ASideScrollingCharacter::DropReleased);
	}
}

// ==================================================
// 입력 값 변환과 이동·점프 요청
// 축 값을 캐시하고 이동/아래 통과와 점프 시작·종료의 실제 함수를 호출한다.
// ==================================================
// 기능: 이동 입력 시 호출된다.
void ASideScrollingCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MoveVector = Value.Get<FVector2D>();

	// 입력을 실제 처리 함수로 전달한다.
	DoMove(MoveVector.Y);
}

// 기능: 발판 내려가기 입력 시 호출된다.
void ASideScrollingCharacter::Drop(const FInputActionValue& Value)
{
	// 입력을 실제 처리 함수로 전달한다.
	DoDrop(Value.Get<float>());
}

// 기능: 발판 내려가기 입력을 놓으면 호출된다.
void ASideScrollingCharacter::DropReleased(const FInputActionValue& Value)
{
	// 입력 값을 초기화한다.
	DoDrop(0.0f);
}

// 기능: 조작 장치나 UI에서 전달한 이동 입력을 처리한다.
void ASideScrollingCharacter::DoMove(float Forward)
{
	// 벽 점프 직후 잠시 이동이 막혀 있는지 확인한다.
	if (!bHasWallJumped)
	{
		// 이동 입력 값을 저장한다.
		ActionValueY = Forward;

		// 이동 방향을 계산한다.
		const FVector MoveDir = FVector(1.0f, Forward > 0.0f ? 0.1f : -0.1f, 0.0f);

		// 이동 입력을 적용한다.
		AddMovementInput(MoveDir, Forward);
	}
}

// 기능: 조작 장치나 UI의 발판 내려가기 입력을 처리한다.
void ASideScrollingCharacter::DoDrop(float Value)
{
	// 이동 값을 저장한다.
	DropValue = Value;
}

// 기능: 조작 장치나 UI에서 전달한 점프 누름을 처리한다.
void ASideScrollingCharacter::DoJumpStart()
{
	// 특수 점프 동작을 처리한다.
	MultiJump();
}

// 기능: 조작 장치나 UI에서 전달한 점프 누름을 처리한다.
void ASideScrollingCharacter::DoJumpEnd()
{
	StopJumping();
}
