// 파일 역할: 횡스크롤 예제 캐릭터의 구성과 수명 관리. 입력·점프·상호작용 구현은 기능별 cpp에 분리한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 평면 이동·점프·아래 통과·상호작용을 구현한다.
// 연결해서 읽기: 카메라 컴포넌트, EnhancedInput, 벽/바닥 trace, 벽 점프 타이머, 상호작용 인터페이스를 연결한다.
// 구분할 점: SoftCollisionObjectType 응답을 바꾸는 SetSoftCollision과 bHasWallJumped 입력 잠금을 구분한다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.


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
// 횡스크롤 캐릭터와 이동 설정
// 카메라 컴포넌트, EnhancedInput, 벽/바닥 trace, 벽 점프 타이머, 상호작용 인터페이스를 연결한다.
// ==================================================
// 기능: 생성자.
ASideScrollingCharacter::ASideScrollingCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// 카메라 컴포넌트를 만든다.
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);

	Camera->SetRelativeLocationAndRotation(FVector(0.0f, 300.0f, 0.0f), FRotator(0.0f, -90.0f, 0.0f));

	// 충돌 캡슐을 설정한다.
	GetCapsuleComponent()->SetCapsuleSize(35.0f, 90.0f);

	// 폰의 속성을 설정한다.
	bUseControllerRotationYaw = false;

	// 캐릭터 이동 컴포넌트를 설정한다.
	GetCharacterMovement()->GravityScale = 1.75f;
	GetCharacterMovement()->MaxAcceleration = 1500.0f;
	GetCharacterMovement()->BrakingFrictionFactor = 1.0f;
	GetCharacterMovement()->bUseSeparateBrakingFriction = true;
	GetCharacterMovement()->Mass = 500.0f;

	GetCharacterMovement()->SetWalkableFloorAngle(75.0f);
	GetCharacterMovement()->MaxWalkSpeed = 500.0f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.0f;
	GetCharacterMovement()->bIgnoreBaseRotation = true;

	GetCharacterMovement()->PerchRadiusThreshold = 15.0f;
	GetCharacterMovement()->LedgeCheckThreshold = 6.0f;

	GetCharacterMovement()->JumpZVelocity = 750.0f;
	GetCharacterMovement()->AirControl = 1.0f;

	GetCharacterMovement()->RotationRate = FRotator(0.0f, 750.0f, 0.0f);
	GetCharacterMovement()->bOrientRotationToMovement = true;

	GetCharacterMovement()->SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
	GetCharacterMovement()->bConstrainToPlane = true;

	// 이중 점프와 낙하 직후 유예 점프를 활성화한다.
	JumpMaxCount = 3;
}

// 기능: 플레이 종료 시 정리한다.
void ASideScrollingCharacter::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// 벽 점프 타이머를 해제한다.
	GetWorld()->GetTimerManager().ClearTimer(WallJumpTimer);
}
