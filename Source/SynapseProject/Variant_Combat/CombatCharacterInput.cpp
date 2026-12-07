// 파일 역할: CombatCharacter의 입력 액션 연결과 이동·시점·행동 입력 전달.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 캐릭터의 입력·근접 공격·자체 체력·사망을 담당한다.
// 연결해서 읽기: 캐릭터가 카메라와 체력 위젯 컴포넌트를 만들고 AnimNotify/전투 인터페이스/플레이어 컨트롤러와 연결된다.
// 구분할 점: CurrentHP/MaxHP는 이 예제의 자체 체계다. SynapseHealthComponent의 체력과 같은 저장소로 읽지 않는다.
// 구현 읽기: 입력 전용 cpp: EnhancedInput 콜백을 DoMove/DoLook/공격 시작·종료 함수에 연결한다.
// 구현 읽기: const FInputActionValue&는 전달된 입력 값을 읽는 참조다. Get<FVector2D>() 결과는 이 함수의 값 변수다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "CombatCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "CombatLifeBar.h"
#include "Engine/DamageEvents.h"
#include "TimerManager.h"
#include "Engine/LocalPlayer.h"
#include "CombatPlayerController.h"

// ==================================================
// 입력 콜백과 공격 요청
// 캐릭터가 카메라와 체력 위젯 컴포넌트를 만들고 AnimNotify/전투 인터페이스/플레이어 컨트롤러와 연결된다.
// ==================================================
// 기능: 이동 입력 시 호출된다.
void ACombatCharacter::Move(const FInputActionValue& Value)
{
	// 입력 값은 2차원 벡터다.
	FVector2D MovementVector = Value.Get<FVector2D>();

	// 입력을 실제 처리 함수로 전달한다.
	DoMove(MovementVector.X, MovementVector.Y);
}

// 기능: 시점 입력 시 호출된다.
void ACombatCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// 입력을 실제 처리 함수로 전달한다.
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

// 기능: 연속 공격 입력 시 호출된다.
void ACombatCharacter::ComboAttackPressed()
{
	// 입력을 실제 처리 함수로 전달한다.
	DoComboAttackStart();
}

// 기능: 연속 공격 입력을 누를 때 호출된다.
void ACombatCharacter::ChargedAttackPressed()
{
	// 입력을 실제 처리 함수로 전달한다.
	DoChargedAttackStart();
}

// 기능: 연속 공격 입력을 놓을 때 호출된다.
void ACombatCharacter::ChargedAttackReleased()
{
	// 입력을 실제 처리 함수로 전달한다.
	DoChargedAttackEnd();
}

// 기능: 카메라 좌우 전환 입력 시 호출된다.
void ACombatCharacter::ToggleCamera()
{
	// 블루프린트 확장 함수를 호출한다.
	BP_ToggleCamera();
}

// ==================================================
// 이동·시점 처리와 입력 바인딩
// 컨트롤러 회전을 이동/시점에 적용하고 EnhancedInput 액션을 앞의 콜백에 연결한다.
// ==================================================
// 기능: 조작 장치나 UI에서 전달한 이동 입력을 처리한다.
void ACombatCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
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

// 기능: 조작 장치나 UI에서 전달한 시점 입력을 처리한다.
void ACombatCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// 컨트롤러에 좌우 회전과 상하 회전 입력을 더한다.
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

// 기능: 입력 연결을 설정한다.
void ACombatCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// 입력 액션에 처리 함수를 연결한다.
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// 이동 입력.
		EnhancedInputComponent->BindAction(
			MoveAction, ETriggerEvent::Triggered, this, &ACombatCharacter::Move);

		// 시점 입력.
		EnhancedInputComponent->BindAction(
			LookAction, ETriggerEvent::Triggered, this, &ACombatCharacter::Look);
		EnhancedInputComponent->BindAction(
			MouseLookAction, ETriggerEvent::Triggered, this, &ACombatCharacter::Look);

		// 연속 공격 입력.
		EnhancedInputComponent->BindAction(
			ComboAttackAction, ETriggerEvent::Started, this, &ACombatCharacter::ComboAttackPressed);

		// 차지 공격 입력.
		EnhancedInputComponent->BindAction(
			ChargedAttackAction, ETriggerEvent::Started, this, &ACombatCharacter::ChargedAttackPressed);
		EnhancedInputComponent->BindAction(
			ChargedAttackAction, ETriggerEvent::Completed, this, &ACombatCharacter::ChargedAttackReleased);

		// 카메라 좌우 위치 전환 입력.
		EnhancedInputComponent->BindAction(
			ToggleCameraAction, ETriggerEvent::Triggered, this, &ACombatCharacter::ToggleCamera);
	}
}
