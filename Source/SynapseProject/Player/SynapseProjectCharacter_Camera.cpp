// 파일 역할: 조준 시작/해제와 카메라 보간을 처리한다. 기존 Tick의 자동 재장전 예약도 유지한다.
// Copyright Epic Games, Inc. All Rights Reserved.
#include "SynapseProjectCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"

// ==================================================
// 확대·조준 요청과 복원
// 입력과 조준 복귀가 카메라 목표·총 배치·이동속도를 설정한다.
// ==================================================
// 기능: 조준 시작: 생존·총 장착·획득 연출 상태를 확인한다. 조준점과 총 위치·카메라 목표를 설정하고 이동 속도를 저장한
// 뒤 조준 속도로 전환한다. 우클릭 누름 또는 재장전 종료 후 조준 복귀가 호출한다. 총이 없으면 bIsAiming은 false이고
// 관찰용 확대값을 쓴다.
void ASynapseProjectCharacter::StartFocus()
{
	if (bIsReloading)
	{
		bFocusHeld = true;
		return;
	}
	if (!IsValid(HealthComponent) || HealthComponent->GetCurrentHealth() <= 0.0f || !IsValid(FollowCamera) ||
	    !IsValid(CameraBoom))
	{
		return;
	}

	bFocusHeld = true;
	bIsAiming = bHasGunEquipped;

	// 총을 조준하는 로컬 플레이어에게만 조준점을 표시한다.
	if (bIsAiming && IsLocallyControlled())
	{
		// 처음 조준할 때 한 번만 생성한다.
		if (!IsValid(CrosshairWidget) && CrosshairWidgetClass)
		{
			APlayerController* PlayerController = Cast<APlayerController>(GetController());

			if (IsValid(PlayerController))
			{
				// 클래스 참조는 생성할 종류, CrosshairWidget은 생성한 실제 객체다. UPROPERTY 멤버로 재사용한다.
				CrosshairWidget = CreateWidget<UUserWidget>(PlayerController, CrosshairWidgetClass);
			}
		}

		if (IsValid(CrosshairWidget))
		{
			if (!CrosshairWidget->IsInViewport())
			{
				CrosshairWidget->AddToPlayerScreen();
			}

			CrosshairWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}

	TargetFOV = bIsAiming ? AimFOV : FocusFOV;

	TargetCameraArmLength = bIsAiming ? AimArmLength : DefaultCameraArmLength;

	TargetCameraSocketOffset = bIsAiming ? AimSocketOffset : DefaultCameraSocketOffset;

	if (bIsAiming)
	{
		// 조준할 때 사용할 총 위치로 변경
		if (IsValid(EquippedGunMesh))
		{
			EquippedGunMesh->SetRelativeTransform(AimGunTransform);
		}

		bUseControllerRotationYaw = true;

		if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
		{
			MovementComponent->bOrientRotationToMovement = false;

			// 조준 직전의 속도를 한 번만 저장한다.
			if (!bHasSavedWalkSpeed)
			{
				WalkSpeedBeforeAim = MovementComponent->MaxWalkSpeed;
				bHasSavedWalkSpeed = true;
			}

			// 조준 중에는 느리게 이동한다.
			MovementComponent->MaxWalkSpeed = AimWalkSpeed;
		}
		if (IsValid(AimPistolMontage) && IsValid(GetMesh()))
		{
			if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
			{
				AnimInstance->Montage_Play(AimPistolMontage);
			}
		}
	}

	bIsFocusTransitioning = true;
}

// 기능: 조준 해제: 조준점을 숨기고 총 위치·카메라 목표·몸 회전 방식을 복원한다. 저장된 이동 속도가 있을 때만 되돌린다.
// 우클릭 해제뿐 아니라 재장전·사망·총 해제도 호출한다. Collapsed는 위젯 표시 상태이며 객체 삭제가 아니다.
void ASynapseProjectCharacter::StopFocus()
{
	if (IsValid(AimPistolMontage) && IsValid(GetMesh()))
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(0.2f, AimPistolMontage);
		}
	}

	bFocusHeld = false;
	bIsAiming = false;

	if (IsValid(CrosshairWidget))
	{
		CrosshairWidget->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 조준을 해제하면 평소 총 위치로 복구
	if (IsValid(EquippedGunMesh))
	{
		EquippedGunMesh->SetRelativeTransform(CarryGunTransform);
	}

	TargetFOV = DefaultFOV;
	TargetCameraArmLength = DefaultCameraArmLength;
	TargetCameraSocketOffset = DefaultCameraSocketOffset;

	bUseControllerRotationYaw = false;

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->bOrientRotationToMovement = true;

		// 저장한 속도가 있을 때만 복원한다.
		if (bHasSavedWalkSpeed)
		{
			MovementComponent->MaxWalkSpeed = WalkSpeedBeforeAim;
			bHasSavedWalkSpeed = false;
		}
	}

	bIsFocusTransitioning = true;
}

// ==================================================
// 프레임 갱신과 예약 재장전
// 발사 간격 뒤 재장전을 시작하고 현재 카메라를 목표까지 보간한다.
// ==================================================
// 기능: 카메라 전환: 조준 전환 중에만 시야각·거리·오프셋을 보간한다. 목표 오차 안에 도달하면 정확한 목표값으로 맞추고
// 갱신을 멈춘다.
void ASynapseProjectCharacter::Tick(float DeltaSeconds)
{
	// 엔진이 프레임마다 호출한다. 부모 처리 후 발사 간격이 지났는지 검사하고 예약된 재장전을 시작한다.
	Super::Tick(DeltaSeconds);
	UpdatePistolMuzzleFlash();
	if (bAutoReloadPending && GetWorld()->GetTimeSeconds() >= NextPistolFireTime)
	{
		bAutoReloadPending = false;
		ReloadPistol();
	}

	if (!bIsFocusTransitioning)
	{
		return;
	}

	if (!IsValid(FollowCamera) || !IsValid(CameraBoom))
	{
		bIsFocusTransitioning = false;
		return;
	}

	// DeltaSeconds는 이번 프레임 경과 시간이다. 현재값 → 목표값 보간은 프레임 수 자체를 세는 처리와 다르다.
	const float NewFOV = FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaSeconds, FocusInterpSpeed);

	const float NewArmLength =
	    FMath::FInterpTo(CameraBoom->TargetArmLength, TargetCameraArmLength, DeltaSeconds, FocusInterpSpeed);

	const FVector NewSocketOffset =
	    FMath::VInterpTo(CameraBoom->SocketOffset, TargetCameraSocketOffset, DeltaSeconds, FocusInterpSpeed);

	FollowCamera->SetFieldOfView(NewFOV);
	CameraBoom->TargetArmLength = NewArmLength;
	CameraBoom->SocketOffset = NewSocketOffset;

	const bool bFOVReached = FMath::IsNearlyEqual(NewFOV, TargetFOV, 0.05f);

	const bool bArmLengthReached = FMath::IsNearlyEqual(NewArmLength, TargetCameraArmLength, 0.1f);

	const bool bSocketOffsetReached = NewSocketOffset.Equals(TargetCameraSocketOffset, 0.1f);

	if (bFOVReached && bArmLengthReached && bSocketOffsetReached)
	{
		FollowCamera->SetFieldOfView(TargetFOV);
		CameraBoom->TargetArmLength = TargetCameraArmLength;
		CameraBoom->SocketOffset = TargetCameraSocketOffset;

		bIsFocusTransitioning = false;
	}
}