// 파일 역할: PlatformingCharacter의 다중 점프·벽 점프·유예 점프와 착지·발판 충돌 처리.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플랫폼 예제의 이동·코요테/추가/벽 점프·대시를 구현한다.
// 연결해서 읽기: 캐릭터가 카메라 컴포넌트를 만들고 EnhancedInput·벽 trace·타이머·몽타주 알림을 연결한다.
// 구분할 점: bHasDashed와 bIsDashing, 벽 점프 입력 잠금은 서로 다른 상태다. 실제 BP 효과와 몽타주 자산은 별도다.
// 구현 읽기: 점프 전용 cpp: 벽 검사 → 벽 점프 → 코요테 점프 → 추가 점프 → 지상 Jump 분기를 읽는다.
// 구현 읽기: 착지/이동 모드 이벤트가 상태를 복원하고 타이머가 벽 점프 중 입력 잠금을 해제한다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 예약 읽기: SetTimer는 콜백을 나중에 실행하도록 등록한다. FTimerHandle은 예약 식별자이며 객체 주소나 소유 포인터가 아니다.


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
// 벽·코요테·추가 점프 판정
// 캐릭터가 카메라 컴포넌트를 만들고 EnhancedInput·벽 trace·타이머·몽타주 알림을 연결한다.
// ==================================================
// 기능: 점프를 눌렀을 때 다중 점프 조건을 검사한다.
// 학습 포인트: 입력 흐름: DoJumpStart가 호출한다. 공중인지 확인한 뒤 벽 점프를 먼저 시도하고 코요테/추가 점프 조건을 읽는다.
void APlatformingCharacter::MultiJump()
{
	// 대시 중에는 점프를 무시한다.
	if (bIsDashing)
	{
		return;
	}

	// 이미 공중에 있는지 확인한다.
	if (GetCharacterMovement()->IsFalling())
	{
		// 이미 벽 점프를 했는지 확인한다.
		if (!bHasWallJumped)
		{
			// 구 스윕으로 앞쪽에 벽이 있는지 확인한다.
			FHitResult OutHit;

			const FVector TraceStart = GetActorLocation();
			const FVector TraceEnd = TraceStart + (GetActorForwardVector() * WallJumpTraceDistance);
			const FCollisionShape TraceShape = FCollisionShape::MakeSphere(WallJumpTraceRadius);

			FCollisionQueryParams QueryParams;
			QueryParams.AddIgnoredActor(this);

			if (GetWorld()->SweepSingleByChannel(OutHit, TraceStart, TraceEnd, FQuat(),
			                                     ECollisionChannel::ECC_Visibility, TraceShape, QueryParams))
			{
				// 다음 벽 점프 방향에 맞게 벽 반대편을 바라보도록 돌린다.
				FRotator WallOrientation = OutHit.ImpactNormal.ToOrientationRotator();
				WallOrientation.Pitch = 0.0f;
				WallOrientation.Roll = 0.0f;

				SetActorRotation(WallOrientation);

				// 발사 속도를 적용하여 실제 벽 점프를 실행한다.
				const FVector WallJumpImpulse = (OutHit.ImpactNormal * WallJumpBounceImpulse) +
					(FVector::UpVector * WallJumpVerticalImpulse);

				LaunchCharacter(WallJumpImpulse, true, true);

				// 점프 궤적 효과를 켠다.
				SetJumpTrailState(true);

				// 즉시 두 번째 벽 점프가 발생하지 않도록 기록한다.
				bHasWallJumped = true;

				GetWorld()->GetTimerManager().SetTimer(
					WallJumpTimer, this, &APlatformingCharacter::ResetWallJump, DelayBetweenWallJumps, false);
			}
			// 벽 점프를 못 했으므로 이중 점프를 시도한다.
			else
			{
				// 발판을 떠난 직후 점프를 허용하는 유예 시간 안인지 확인한다.
				if (GetWorld()->GetTimeSeconds() - LastFallTime < MaxCoyoteTime)
				{
					UE_LOG(LogTemp, Warning, TEXT("Coyote Jump"));

					// 캐릭터 이동 컴포넌트의 기본 점프 기능을 사용한다.
					Jump();

					// 점프 궤적 효과를 켠다.
					SetJumpTrailState(true);

					// 유예 시간 점프에 해당하지 않는다.
				}
				else
				{
					// 공중에서 이중 점프는 한 번만 허용한다.
					if (!bHasDoubleJumped)
					{
						bHasDoubleJumped = true;

						// 캐릭터 이동 컴포넌트의 기능으로 이중 점프를 실행한다.
						Jump();

						// 점프 궤적 효과를 켠다.
						SetJumpTrailState(true);
					}
				}
			}
		}
	}
	else
	{
		// 지상에 있으므로 일반 점프를 실행한다.
		Jump();

		// 점프 궤적 효과를 활성화한다.
		SetJumpTrailState(true);
	}
}

// 기능: 벽 점프 입력 잠금을 초기화한다.
void APlatformingCharacter::ResetWallJump()
{
	// 벽 점프 입력 잠금을 해제한다.
	bHasWallJumped = false;
}

// 기능: 조작 장치나 UI에서 전달한 점프 누름을 처리한다.
void APlatformingCharacter::DoJumpStart()
{
	// 특수 점프 조건을 처리한다.
	MultiJump();
}

// 기능: 조작 장치나 UI에서 전달한 점프 누름을 처리한다.
void APlatformingCharacter::DoJumpEnd()
{
	// 점프 입력을 종료한다.
	StopJumping();
}

// 기능: 이중 점프를 사용한 상태이면 참을 반환한다.
bool APlatformingCharacter::HasDoubleJumped() const
{
	return bHasDoubleJumped;
}

// 기능: 벽 점프를 사용한 상태이면 참을 반환한다.
bool APlatformingCharacter::HasWallJumped() const
{
	return bHasWallJumped;
}

// ==================================================
// 착지와 낙하 시작 상태 복원
// 착지 시 점프/대시 기록을 복원하고 이동 모드 전환에서 코요테 시간 기준을 기록한다.
// ==================================================
// 기능: 착지 시 대시와 특수 점프 상태를 초기화한다.
// 학습 포인트: 호출 주체: 이동 컴포넌트의 착지 이벤트다. 점프/대시 사용 기록과 궤적 효과 상태를 복원한다.
void APlatformingCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	// 이중 점프와 대시 사용 여부를 초기화한다.
	bHasDoubleJumped = false;
	bHasDashed = false;

	// 점프 궤적 효과를 끈다.
	SetJumpTrailState(false);
}

// 기능: 이동 모드 변경을 기록하여 유예 시간 점프를 처리한다.
void APlatformingCharacter::OnMovementModeChanged(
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
