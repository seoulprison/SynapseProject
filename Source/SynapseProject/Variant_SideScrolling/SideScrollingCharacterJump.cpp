// 파일 역할: SideScrollingCharacter의 다중 점프·벽 점프·유예 점프와 착지·발판 충돌 처리.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 평면 이동·점프·아래 통과·상호작용을 구현한다.
// 연결해서 읽기: 카메라 컴포넌트, EnhancedInput, 벽/바닥 trace, 벽 점프 타이머, 상호작용 인터페이스를 연결한다.
// 구분할 점: SoftCollisionObjectType 응답을 바꾸는 SetSoftCollision과 bHasWallJumped 입력 잠금을 구분한다.
// 구현 읽기: 점프/통과 전용 cpp: 아래 통과 요청·벽 점프·코요테/추가 점프와 착지/이동 모드 상태 복원을 처리한다.
// 구현 읽기: SetSoftCollision은 특정 채널 응답을 Ignore/Block으로 바꾼다. 캐릭터의 모든 충돌을 없애는 함수가 아니다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 예약 읽기: SetTimer는 콜백을 나중에 실행하도록 등록한다. FTimerHandle은 예약 식별자이며 객체 주소나 소유 포인터가 아니다.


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
// 착지·낙하 상태 갱신
// 카메라 컴포넌트, EnhancedInput, 벽/바닥 trace, 벽 점프 타이머, 상호작용 인터페이스를 연결한다.
// ==================================================
// 기능: 착지를 처리한다.
void ASideScrollingCharacter::Landed(const FHitResult& Hit)
{
	// 이중 점프 기록을 초기화한다.
	bHasDoubleJumped = false;
}

// 기능: 이동 모드 변경을 기록하여 유예 시간 점프를 처리한다.
void ASideScrollingCharacter::OnMovementModeChanged(
	EMovementMode PrevMovementMode, uint8 PreviousCustomMode /*= 0*/)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	// 낙하 중인지 확인한다.
	if (GetCharacterMovement()->MovementMode == EMovementMode::MOVE_Falling)
	{
		// 유예 시간 점프 검사에 사용할 낙하 시작 시각을 저장한다.
		LastFallTime = GetWorld()->GetTimeSeconds();
	}
}

// ==================================================
// 벽·코요테·추가 점프 선택
// 아래 통과와 공중/벽 상태를 검사하고 해당 점프 규칙을 실행한다.
// ==================================================
// 기능: 특수 점프 로직을 처리한다.
void ASideScrollingCharacter::MultiJump()
{
	// 플레이어가 아래쪽 발판으로 내려가려는지 확인한다.
	if (DropValue > 0.0f)
	{
		CheckForSoftCollision();
		return;
	}

	// 내려가기 입력 값을 초기화한다.
	DropValue = 0.0f;

	// 지상에서는 특수 점프 검사를 생략한다.
	if (!GetCharacterMovement()->IsFalling())
	{
		Jump();
		return;
	}

	// 수평 입력이 있으면 벽 점프부터 시도한다.
	if (!bHasWallJumped && !FMath::IsNearlyZero(ActionValueY))
	{
		// 캐릭터 앞에서 벽을 찾는다.
		FHitResult OutHit;

		const FVector Start = GetActorLocation();
		const FVector End =
			Start + (FVector(ActionValueY > 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f) * WallJumpTraceDistance);

		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(this);

		GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_Visibility, QueryParams);

		if (OutHit.bBlockingHit)
		{
			// 튀어나갈 방향으로 회전한다.
			const FRotator BounceRot = UKismetMathLibrary::MakeRotFromX(OutHit.ImpactNormal);
			SetActorRotation(FRotator(0.0f, BounceRot.Yaw, 0.0f));

			// 발사 속도 벡터를 계산한다.
			FVector WallJumpImpulse = OutHit.ImpactNormal * WallJumpHorizontalImpulse;
			WallJumpImpulse.Z = GetCharacterMovement()->JumpZVelocity * WallJumpVerticalMultiplier;

			// 벽에서 멀어지는 방향으로 캐릭터를 발사한다.
			LaunchCharacter(WallJumpImpulse, true, true);

			// 벽 점프 입력을 잠시 잠근다.
			bHasWallJumped = true;

			// 벽 점프 입력 잠금 해제를 예약한다.
			GetWorld()->GetTimerManager().SetTimer(
				WallJumpTimer, this, &ASideScrollingCharacter::ResetWallJump, DelayBetweenWallJumps, false);

			return;
		}
	}

	// 벽 점프 검사를 하지 않은 경우에만 이중 점프를 검사한다.
	if (!bHasWallJumped)
	{
		// 발판을 떠난 직후 점프를 허용하는 유예 시간 안인지 확인한다.
		if (GetWorld()->GetTimeSeconds() - LastFallTime < MaxCoyoteTime)
		{
			UE_LOG(LogTemp, Warning, TEXT("Coyote Jump"));

			// 캐릭터 이동 컴포넌트의 기본 점프 기능을 사용한다.
			Jump();

			// 유예 시간 점프에 해당하지 않는다.
		}
		else
		{
			// 이중 점프 이동은 이동 컴포넌트가 처리하고, 애니메이션용 상태 표시 값은 직접 관리한다.
			if (!bHasDoubleJumped)
			{
				// 이중 점프를 사용했음을 기록한다.
				bHasDoubleJumped = true;

				// 캐릭터 이동 컴포넌트에 점프 처리를 맡긴다.
				Jump();
			}
		}
	}
}

// ==================================================
// 발판 통과·벽 점프 잠금과 상태 조회
// 발판 채널 검사를 통해 응답을 바꾸고 잠금 복원/사용 상태 조회 함수를 제공한다.
// ==================================================
// 기능: 발판의 통과형 충돌을 검사한다.
void ASideScrollingCharacter::CheckForSoftCollision()
{
	// 내려가기 입력 값을 초기화한다.
	DropValue = 0.0f;

	// 아래쪽을 검사한다.
	FHitResult OutHit;

	const FVector Start = GetActorLocation();
	const FVector End = Start + (FVector::DownVector * SoftCollisionTraceDistance);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(SoftCollisionObjectType);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	GetWorld()->LineTraceSingleByObjectType(OutHit, Start, End, ObjectParams, QueryParams);

	// 통과형 발판을 검출했는지 확인한다.
	if (OutHit.GetActor())
	{
		// 발판을 통과해 내려간다.
		SetSoftCollision(true);
	}
}

// 기능: 벽 점프 후 타이머가 호출하여 입력 잠금을 해제한다.
void ASideScrollingCharacter::ResetWallJump()
{
	// 벽 점프 기록을 초기화한다.
	bHasWallJumped = false;
}

// 기능: 통과형 충돌 응답을 설정한다. 참이면 통과, 거짓이면 막힘이다.
// 학습 포인트: bool 의미: bEnabled가 참이면 통과형 채널을 Ignore하여 통과한다. 이 함수의 이름과 채널 응답을 함께 읽는다.
void ASideScrollingCharacter::SetSoftCollision(bool bEnabled)
{
	// 통과형 발판 채널의 충돌 응답을 켜거나 끈다.
	GetCapsuleComponent()->SetCollisionResponseToChannel(
		SoftCollisionObjectType, bEnabled ? ECR_Ignore : ECR_Block);
}

// 기능: 이중 점프를 사용한 상태이면 참을 반환한다.
bool ASideScrollingCharacter::HasDoubleJumped() const
{
	return bHasDoubleJumped;
}

// 기능: 벽 점프를 사용한 상태이면 참을 반환한다.
bool ASideScrollingCharacter::HasWallJumped() const
{
	return bHasWallJumped;
}
