// 파일 역할: PlatformingCharacter의 입력 액션 연결과 이동·시점·행동 입력 전달.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플랫폼 예제의 이동·코요테/추가/벽 점프·대시를 구현한다.
// 연결해서 읽기: 캐릭터가 카메라 컴포넌트를 만들고 EnhancedInput·벽 trace·타이머·몽타주 알림을 연결한다.
// 구분할 점: bHasDashed와 bIsDashing, 벽 점프 입력 잠금은 서로 다른 상태다. 실제 BP 효과와 몽타주 자산은 별도다.
// 구현 읽기: 입력 전용 cpp: 입력 벡터를 이동·시점 회전으로 옮기고 점프/대시 요청을 연결한다.
// 구현 읽기: DoMove는 벽 점프 잠금 중 입력을 막는다. 화면 효과나 점프 횟수 판정은 다른 기능 cpp에 있다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "PlatformingCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "TimerManager.h"
#include "Engine/LocalPlayer.h"

// ==================================================
// 플랫폼 입력 콜백
// 캐릭터가 카메라 컴포넌트를 만들고 EnhancedInput·벽 trace·타이머·몽타주 알림을 연결한다.
// ==================================================
// 기능: 이동 입력 시 호출된다.
void APlatformingCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();

	// 입력을 실제 처리 함수로 전달한다.
	DoMove(MovementVector.X, MovementVector.Y);
}

// 기능: 시점 입력 시 호출된다.
void APlatformingCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// 입력을 실제 처리 함수로 전달한다.
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

// 기능: 대시 입력 시 호출된다.
void APlatformingCharacter::Dash()
{
	// 입력을 실제 처리 함수로 전달한다.
	DoDash();
}

// ==================================================
// 이동·시점 처리와 입력 연결
// 벽 점프 잠금을 확인한 이동/시점 함수와 EnhancedInput 바인딩을 구현한다.
// ==================================================
// 기능: 조작 장치나 UI에서 전달한 이동 입력을 처리한다.
void APlatformingCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// 벽 점프 직후에는 잠시 이동 입력을 막는다.
		if (!bHasWallJumped)
		{
			// 전방 기준 방향을 구한다.
			const FRotator Rotation = GetController()->GetControlRotation();
			const FRotator YawRotation(0, Rotation.Yaw, 0);

			// 전방 벡터를 구한다.
			const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

			// 오른쪽 벡터를 구한다.
			const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

			// 이동 입력을 더한다.
			AddMovementInput(ForwardDirection, Forward);
			AddMovementInput(RightDirection, Right);
		}
	}
}

// 기능: 조작 장치나 UI에서 전달한 시점 입력을 처리한다.
void APlatformingCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// 컨트롤러에 좌우 회전과 상하 회전 입력을 더한다.
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

// 기능: 입력 액션 연결을 설정한다.
void APlatformingCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// 입력 액션에 처리 함수를 연결한다.
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// 점프 입력.
		EnhancedInputComponent->BindAction(
			JumpAction, ETriggerEvent::Started, this, &APlatformingCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(
			JumpAction, ETriggerEvent::Completed, this, &APlatformingCharacter::DoJumpEnd);

		// 이동 입력.
		EnhancedInputComponent->BindAction(
			MoveAction, ETriggerEvent::Triggered, this, &APlatformingCharacter::Move);
		EnhancedInputComponent->BindAction(
			MouseLookAction, ETriggerEvent::Triggered, this, &APlatformingCharacter::Look);

		// 시점 입력.
		EnhancedInputComponent->BindAction(
			LookAction, ETriggerEvent::Triggered, this, &APlatformingCharacter::Look);

		// 대시 입력.
		EnhancedInputComponent->BindAction(
			DashAction, ETriggerEvent::Triggered, this, &APlatformingCharacter::Dash);
	}
}
