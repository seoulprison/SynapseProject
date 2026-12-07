// 파일 역할: 플레이어의 입력 연결·이동·시점·점프·상호작용 요청과 피해 시험 입력을 처리한다.
// Copyright Epic Games, Inc. All Rights Reserved.
#include "SynapseProjectCharacter.h"
#include "SynapseProject.h"
#include "Components/InputComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Interaction/SynapseInteractionComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

// ==================================================
// 입력과 수신 함수 연결
// 게임플레이 키와 이동 액션을 연결하고 외부 이동 입력 사용 여부를 반영한다.
// ==================================================
// 기능: 입력 연결: 피해 시험·상호작용·조준·사격을 연결한다. 외부 이동 입력을 쓰면 기본 이동 연결은 생략하여 중복 조작을
// 피한다.
void ASynapseProjectCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// 엔진이 조종 Pawn의 입력을 준비할 때 호출한다. this와 멤버 함수 표현을 등록하며 즉시 Fire 등을 실행하지 않는다.
	// 임시 시험: K 키를 누르면 자기 자신에게 피해를 적용한다.
	PlayerInputComponent->BindKey(EKeys::K, IE_Pressed, this, &ASynapseProjectCharacter::TestApplyDamage);

	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &ASynapseProjectCharacter::HandleInteract);

	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ASynapseProjectCharacter::StartFocus);

	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &ASynapseProjectCharacter::StopFocus);

	// 좌클릭할 때 발사 함수를 실행한다.
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ASynapseProjectCharacter::Fire);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &ASynapseProjectCharacter::ReloadPistol);

	// 예제 블루프린트가 이동 입력을 담당한다. C++의 체력·상호작용 입력 연결은 유지한다.
	// 한소라 override가 외부 이동 사용 여부를 반환한다. 여기까지 연결한 권총/상호작용 키는 그대로 남는다.
	if (UsesExternalLocomotionInput())
	{
		return;
	}

	// 입력 액션에 처리 함수를 연결한다.
	// Cast는 기존 객체의 타입을 확인한다. 다른 객체를 만들지 않으며 실패하면 nullptr이므로 if로 검사한다.
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// 점프 입력.
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// 이동 입력.
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASynapseProjectCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this,
		                                   &ASynapseProjectCharacter::Look);

		// 시점 입력.
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASynapseProjectCharacter::Look);
	}
	else
	{
		UE_LOG(LogSynapseProject, Error,
		       TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the "
		            "Enhanced Input system. If you intend to use the legacy system, then you will need to "
		            "update this C++ file."),
		       *GetNameSafe(this));
	}
}

// ==================================================
// 피해 시험과 상호작용 요청
// 시험 입력은 자기 피해를 전달하고 E 입력은 검색 컴포넌트에 실행을 요청한다.
// ==================================================
// 기능: 시험 입력: 자기 자신에게 25 피해를 전달하고 실제 체력 감소량을 로그로 확인한다.
void ASynapseProjectCharacter::TestApplyDamage()
{
	const float PreviousHealth = HealthComponent->GetCurrentHealth();

	UGameplayStatics::ApplyDamage(this, 25.0f, GetController(), this, UDamageType::StaticClass());

	const float CurrentHealth = HealthComponent->GetCurrentHealth();
	const float AppliedDamage = PreviousHealth - CurrentHealth;

	UE_LOG(LogSynapseProject, Log, TEXT("Health: %.1f->%.1f|Applied damage: %.1f"), PreviousHealth, CurrentHealth,
	       AppliedDamage);
}

// 기능: 상호작용 입력: 살아 있고 컴포넌트가 있을 때 탐색·실행을 요청한다. 대상이 없으면 실패 로그를 남긴다.
void ASynapseProjectCharacter::HandleInteract()
{
	// 사망한 캐릭터는 상호작용하지 않음
	if (!IsValid(HealthComponent) || HealthComponent->GetCurrentHealth() <= 0.0f)
	{
		return;
	}

	if (!IsValid(InteractionComponent))
	{
		return;
	}

	if (!InteractionComponent->TryInteract())
	{
		UE_LOG(LogSynapseProject, Log, TEXT("Interaction: no available target."));
	}
}

// ==================================================
// 이동·시점·점프 값 처리
// 액션 값을 컨트롤러 기준 이동과 회전·기본 점프 요청으로 전달한다.
// ==================================================
// 기능: 이동 액션의 2차원 값을 읽어 오른쪽·앞쪽 입력 처리 함수로 전달한다.
void ASynapseProjectCharacter::Move(const FInputActionValue& Value)
{
	// &는 전달된 입력 값의 참조, const는 이 참조로 값을 수정하지 않는다는 뜻이다. Value.Get은 값 객체의 멤버 접근이다.
	// 입력 값은 2차원 벡터다.
	FVector2D MovementVector = Value.Get<FVector2D>();

	// 입력을 실제 처리 함수로 전달한다.
	DoMove(MovementVector.X, MovementVector.Y);
}

// 기능: 시점 액션의 2차원 값을 읽어 좌우·상하 회전 처리 함수로 전달한다.
void ASynapseProjectCharacter::Look(const FInputActionValue& Value)
{
	// 입력 값은 2차원 벡터다.
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// 입력을 실제 처리 함수로 전달한다.
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

// 기능: 카메라를 제어하는 회전에서 수평 방향만 추출해 앞·오른쪽 이동 입력으로 변환한다.
void ASynapseProjectCharacter::DoMove(float Right, float Forward)
{
	// Move가 호출하는 가상 함수이며 BlueprintCallable로도 공개된다. 실제 외부 BP 호출 여부는 소스 선언만으로 확정할 수
	// 없다.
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

// 기능: 컨트롤러가 있을 때 좌우·상하 회전 입력을 더한다.
void ASynapseProjectCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// 컨트롤러에 좌우 회전과 상하 회전 입력을 더한다.
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

// 기능: 캐릭터의 기본 점프 요청을 시작한다.
void ASynapseProjectCharacter::DoJumpStart()
{
	// 캐릭터에 점프 시작을 요청한다.
	Jump();
}

// 기능: 점프 입력 유지를 종료한다.
void ASynapseProjectCharacter::DoJumpEnd()
{
	// 캐릭터에 점프 입력 종료를 알린다.
	StopJumping();
}