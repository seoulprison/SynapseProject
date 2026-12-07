// 파일 역할: 플랫포밍 예제 캐릭터의 구성과 수명 관리. 입력·점프·대시 구현은 기능별 cpp에 분리한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플랫폼 예제의 이동·코요테/추가/벽 점프·대시를 구현한다.
// 연결해서 읽기: 캐릭터가 카메라 컴포넌트를 만들고 EnhancedInput·벽 trace·타이머·몽타주 알림을 연결한다.
// 구분할 점: bHasDashed와 bIsDashing, 벽 점프 입력 잠금은 서로 다른 상태다. 실제 BP 효과와 몽타주 자산은 별도다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.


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
// 플랫폼 캐릭터와 카메라 구성
// 캐릭터가 카메라 컴포넌트를 만들고 EnhancedInput·벽 trace·타이머·몽타주 알림을 연결한다.
// ==================================================
// 기능: 생성자.
APlatformingCharacter::APlatformingCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// 상태 표시 값들을 초기화한다.
	bHasWallJumped = false;
	bHasDoubleJumped = false;
	bHasDashed = false;
	bIsDashing = false;

	// 대시 몽타주 종료 알림을 연결한다.
	OnDashMontageEnded.BindUObject(this, &APlatformingCharacter::DashMontageEnded);

	// 누르고 있는 동안 높이를 조절하는 점프를 활성화한다.
	JumpMaxHoldTime = 0.4f;

	// 이중 점프와 낙하 직후 유예 점프 처리를 위해 최대 점프 횟수를 3으로 설정한다.
	JumpMaxCount = 3;

	// 충돌 캡슐의 크기를 설정한다.
	GetCapsuleComponent()->InitCapsuleSize(35.0f, 90.0f);

	// 컨트롤러 회전에 따라 메시를 직접 돌리지 않는다.
	bUseControllerRotationYaw = false;

	// 캐릭터 이동을 설정한다.
	GetCharacterMovement()->GravityScale = 2.5f;
	GetCharacterMovement()->MaxAcceleration = 1500.0f;
	GetCharacterMovement()->BrakingFrictionFactor = 1.0f;
	GetCharacterMovement()->bUseSeparateBrakingFriction = true;

	GetCharacterMovement()->GroundFriction = 4.0f;
	GetCharacterMovement()->MaxWalkSpeed = 750.0f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2500.0f;
	GetCharacterMovement()->PerchRadiusThreshold = 15.0f;

	GetCharacterMovement()->JumpZVelocity = 350.0f;
	GetCharacterMovement()->BrakingDecelerationFalling = 750.0f;
	GetCharacterMovement()->AirControl = 1.0f;

	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	GetCharacterMovement()->bOrientRotationToMovement = true;

	GetCharacterMovement()->NavAgentProps.AgentRadius = 42.0;
	GetCharacterMovement()->NavAgentProps.AgentHeight = 192.0;

	// 카메라 스프링 암을 만든다.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);

	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 8.0f;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 8.0f;

	// 캐릭터 주위를 회전하는 카메라를 만든다.
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

// 기능: 플레이 종료 시 정리한다.
void APlatformingCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// 벽 점프 초기화 타이머를 해제한다.
	GetWorld()->GetTimerManager().ClearTimer(WallJumpTimer);
}
