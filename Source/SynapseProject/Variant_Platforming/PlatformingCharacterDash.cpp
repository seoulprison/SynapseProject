// 파일 역할: PlatformingCharacter의 대시 시작·몽타주 종료와 이동 상태 복원.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플랫폼 예제의 이동·코요테/추가/벽 점프·대시를 구현한다.
// 연결해서 읽기: 캐릭터가 카메라 컴포넌트를 만들고 EnhancedInput·벽 trace·타이머·몽타주 알림을 연결한다.
// 구분할 점: bHasDashed와 bIsDashing, 벽 점프 입력 잠금은 서로 다른 상태다. 실제 BP 효과와 몽타주 자산은 별도다.
// 구현 읽기: 대시 전용 cpp: 사용 여부를 검사하고 중력/속도를 바꾼 뒤 몽타주 종료 또는 AnimNotify로 EndDash를 호출한다.
// 구현 읽기: bIsDashing은 현재 진행 상태, bHasDashed는 사용 제한 상태다. 지상 여부에 따라 사용 제한 복원 시점이 달라진다.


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
// 대시 시작과 이동 상태 복원
// 캐릭터가 카메라 컴포넌트를 만들고 EnhancedInput·벽 trace·타이머·몽타주 알림을 연결한다.
// ==================================================
// 기능: 조작 장치나 UI의 대시 입력을 처리한다.
void APlatformingCharacter::DoDash()
{
	// 대시 사용 후 아직 초기화되지 않았다면 입력을 무시한다.
	if (bHasDashed)
	{
		return;
	}

	// 대시 중 및 대시 사용 여부를 기록한다.
	bIsDashing = true;
	bHasDashed = true;

	// 대시 중에는 중력을 끈다.
	GetCharacterMovement()->GravityScale = 0.0f;

	// 대시에 이전 운동량이 섞이지 않도록 속도를 초기화한다.
	GetCharacterMovement()->Velocity = FVector::ZeroVector;

	// 점프 궤적 효과들을 켠다.
	SetJumpTrailState(true);

	// 대시 몽타주를 재생한다.
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		const float MontageLength =
			AnimInstance->Montage_Play(DashMontage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, true);

		// 몽타주 재생 요청이 성공했는지 확인한다.
		if (MontageLength > 0.0f)
		{
			AnimInstance->Montage_SetEndDelegate(OnDashMontageEnded, DashMontage);
		}
	}
}

// 기능: 대시 몽타주 종료 델리게이트에서 호출된다.
void APlatformingCharacter::DashMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// 대시를 종료한다.
	EndDash();
}

// 기능: 대시 상태를 종료한다.
// 학습 포인트: 복원 흐름: 알림/몽타주 종료에서 호출한다. 중력과 진행 플래그를 복원하고 지상일 때 사용 제한도 해제한다.
void APlatformingCharacter::EndDash()
{
	// 중력을 복원한다.
	GetCharacterMovement()->GravityScale = 2.5f;

	// 대시 중 표시를 해제한다.
	bIsDashing = false;

	// 대시가 끝난 뒤 지상에 있는지 확인한다.
	if (GetCharacterMovement()->IsMovingOnGround())
	{
		// 착지 이벤트가 따로 오지 않으므로 대시 사용 기록을 초기화한다.
		bHasDashed = false;

		// 점프 궤적 효과들을 끈다.
		SetJumpTrailState(false);
	}
}
