// 파일 역할: 전투 예제 캐릭터의 구성과 수명 관리. 입력·공격·피해 구현은 같은 이름의 기능별 cpp에 분리한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 캐릭터의 입력·근접 공격·자체 체력·사망을 담당한다.
// 연결해서 읽기: 캐릭터가 카메라와 체력 위젯 컴포넌트를 만들고 AnimNotify/전투 인터페이스/플레이어 컨트롤러와 연결된다.
// 구분할 점: CurrentHP/MaxHP는 이 예제의 자체 체계다. SynapseHealthComponent의 체력과 같은 저장소로 읽지 않는다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.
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
// 전투 캐릭터 구성과 기본 체력
// 캐릭터가 카메라와 체력 위젯 컴포넌트를 만들고 AnimNotify/전투 인터페이스/플레이어 컨트롤러와 연결된다.
// ==================================================
// 기능: 생성자.
ACombatCharacter::ACombatCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// 공격 몽타주 종료 델리게이트에 함수를 연결한다.
	OnAttackMontageEnded.BindUObject(this, &ACombatCharacter::AttackMontageEnded);

	// 충돌 캡슐의 크기를 설정한다.
	GetCapsuleComponent()->InitCapsuleSize(35.0f, 90.0f);

	// 캐릭터 이동을 설정한다.
	GetCharacterMovement()->MaxWalkSpeed = 400.0f;

	// 카메라 스프링 암을 만든다.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);

	CameraBoom->TargetArmLength = DefaultCameraDistance;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->bEnableCameraRotationLag = true;

	// 캐릭터 주위를 회전하는 카메라를 만든다.
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// 체력바 위젯 컴포넌트를 만든다.
	LifeBar = CreateDefaultSubobject<UWidgetComponent>(TEXT("LifeBar"));
	LifeBar->SetupAttachment(RootComponent);

	// 플레이어 태그를 지정한다.
	Tags.Add(FName("Player"));
}

// ==================================================
// 플레이 초기화와 컨트롤러 연결
// 체력 위젯·메시 초기값을 준비하고 종료 시 예약 정리와 빙의 시 재생성 위치 갱신을 수행한다.
// ==================================================
// 기능: 초기화.
void ACombatCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 위젯 컴포넌트에서 체력바를 얻는다.
	// 학습 포인트: 생성/조회 구분: 위젯 컴포넌트가 가진 객체를 조회하고 타입을 검사한다. 이후 check는 이 예제가 올바른 위젯 설정을 전제로 한다는 뜻이다.
	LifeBarWidget = Cast<UCombatLifeBar>(LifeBar->GetUserWidgetObject());
	check(LifeBarWidget);

	// 카메라를 초기화한다.
	GetCameraBoom()->TargetArmLength = DefaultCameraDistance;

	// 래그돌 이후 복원할 수 있도록 메시의 상대 변환을 저장한다.
	MeshStartingTransform = GetMesh()->GetRelativeTransform();

	// 체력바 색상을 지정한다.
	LifeBarWidget->SetBarColor(LifeBarColor);

	// 현재 체력을 최대값으로 초기화한다.
	ResetHP();
}

// 기능: 종료 시 정리.
void ACombatCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// 재생성 타이머를 해제한다.
	GetWorld()->GetTimerManager().ClearTimer(RespawnTimer);
}

// 기능: 빙의 시 초기화를 처리한다.
void ACombatCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// 플레이어 컨트롤러의 재생성 위치·회전을 갱신한다.
	if (ACombatPlayerController* PC = Cast<ACombatPlayerController>(GetController()))
	{
		PC->SetRespawnTransform(GetActorTransform());
	}
}
