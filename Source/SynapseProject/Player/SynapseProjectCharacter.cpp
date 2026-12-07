// 파일 역할: 공통 플레이어의 컴포넌트 생성·시작·종료·사망을 관리한다. 조준/카메라, 전투, 입력 구현은 같은 이름의 기능별
// cpp에 있다. Copyright Epic Games, Inc. All Rights Reserved.
#include "SynapseProjectCharacter.h"
#include "SynapseProject.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/SynapseMovementNoiseComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interaction/SynapseInteractionComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Blueprint/UserWidget.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/SoftObjectPath.h"
#include "Engine/GameInstance.h"
#include "Player/SynapsePlayerInventorySubsystem.h"

// ==================================================
// 기본 플레이어 구성
// 이동·카메라·체력·상호작용과 손의 총 컴포넌트를 생성자에서 준비한다.
// ==================================================
// 기능: 기본 플레이어 구성: 캡슐·이동·카메라·체력·상호작용·손의 총 메시를 만든다. 에셋과 세부 수치는 자식
// 블루프린트에서 지정할 수 있다.
ASynapseProjectCharacter::ASynapseProjectCharacter()
{
	// 생성자는 기본 설정과 하위 객체를 준비한다. 월드 플레이 시 초기화는 아래 BeginPlay에서 수행한다.
	// FSoftObjectPath는 경로 값이며, 이 대입만으로 표 전체를 동기 로드하지는 않는다.
	DefaultWeaponBalanceTable =
		TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/_Assets/Synapse/Data/DT_WeaponBalance.DT_WeaponBalance")));
	static ConstructorHelpers::FObjectFinder<UAnimMontage> ReloadFinder(TEXT(
		"/Game/_Assets/Synapse/Characters/HanSora/Weapons/Pistol/Animations/Source/AM_Reload_Pistol_Source.AM_Reload_Pistol_Source"));
	ReloadPistolMontage = ReloadFinder.Object;
	static ConstructorHelpers::FObjectFinder<USoundBase> ShotTailFinder(
		TEXT("/Game/_Assets/Audio/Weapons/SC_HanSora_Handgun_ShotTail.SC_HanSora_Handgun_ShotTail"));
	PistolShotTailSound = ShotTailFinder.Object;
	PrimaryActorTick.bCanEverTick = true;

	// 충돌 캡슐의 크기를 설정한다.
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// 컨트롤러 회전으로 몸을 직접 돌리지 않고 카메라에 반영한다.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// 캐릭터 이동을 설정한다.
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// 이동 수치 등은 캐릭터 블루프린트에서 조정할 수 있다.
	// 수치 조정만을 위해 C++을 다시 컴파일할 필요는 없다.
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// 충돌 시 카메라를 캐릭터 쪽으로 당기는 스프링 암을 만든다.
	// new 대신 기본 하위 객체 생성 API를 사용한다. SetupAttachment는 공간상의 부모를 설정한다.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// 캐릭터를 따라가는 카메라를 만든다.
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// 체력 컴포넌트를 만든다.
	HealthComponent = CreateDefaultSubobject<USynapseHealthComponent>(TEXT("HealthComponent"));

	// C키 웅크림과 기존 이동은 그대로 읽고, 지상 발소리만 AI에게 알린다.
	MovementNoiseComponent = CreateDefaultSubobject<USynapseMovementNoiseComponent>(TEXT("MovementNoiseComponent"));

	// 상호작용 컴포넌트를 만든다.
	InteractionComponent = CreateDefaultSubobject<USynapseInteractionComponent>(TEXT("InteractionComponent"));

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->InitSphereRadius(250.0f);
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	// InteractionComponent에서 구체 모양으로 직접 조회하므로 Overlap 이벤트는 필요 없다.
	InteractionSphere->SetGenerateOverlapEvents(false);

	EquippedGunMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EquippedGunMesh"));
	EquippedGunMesh->SetupAttachment(GetMesh(), TEXT("hand_r"));
	EquippedGunMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EquippedGunMesh->SetGenerateOverlapEvents(false);
	// 편집기에서는 손 위치를 조정할 수 있도록 보이게 두고,
	// 실제 게임에서는 획득하기 전까지 숨긴다.
	EquippedGunMesh->SetVisibility(true);
	EquippedGunMesh->SetHiddenInGame(true);
	// 손과 애니메이션에 맞추기 전 사용할 임시 배치값이다.
	// BP_HanSoraCharacter의 EquippedGunMesh에서 자유롭게 조정할 수 있다.
	EquippedGunMesh->SetRelativeLocation(FVector(-2.0f, 4.0f, -1.0f));
	EquippedGunMesh->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FlashPlane(TEXT("/Engine/BasicShapes/Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlashMaterial(
		TEXT("/Game/_Assets/Synapse/Enemies/Humans/MetaHumanSquad/Materials/M_RifleMuzzleBurst.M_RifleMuzzleBurst"));
	PistolMuzzleBurst = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PistolMuzzleBurst"));
	PistolMuzzleBurstCross = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PistolMuzzleBurstCross"));
	for (UStaticMeshComponent* Burst : {PistolMuzzleBurst.Get(), PistolMuzzleBurstCross.Get()})
	{
		Burst->SetupAttachment(EquippedGunMesh, TEXT("Muzzle"));
		Burst->SetStaticMesh(FlashPlane.Object);
		Burst->SetMaterial(0, FlashMaterial.Object);
		Burst->SetAbsolute(false, false, true);
		Burst->SetRelativeScale3D(FVector(0.12f));
		Burst->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Burst->SetGenerateOverlapEvents(false);
		Burst->SetCanEverAffectNavigation(false);
		Burst->SetCastShadow(false);
		Burst->SetVisibility(false);
	}
	// A muzzle-facing flare and a crossed flame remain visible from the shoulder camera.
	PistolMuzzleBurst->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	PistolMuzzleBurstCross->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	PistolMuzzleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PistolMuzzleLight"));
	PistolMuzzleLight->SetupAttachment(EquippedGunMesh, TEXT("Muzzle"));
	PistolMuzzleLight->SetLightColor(FLinearColor(1.f, 0.55f, 0.15f));
	PistolMuzzleLight->SetIntensity(1200.f);
	PistolMuzzleLight->SetAttenuationRadius(130.f);
	PistolMuzzleLight->SetCastShadows(false);
	PistolMuzzleLight->SetVisibility(false);

	// 상속받은 메시 컴포넌트의 스켈레탈 메시와 애니메이션 블루프린트 참조는
	// 자식 캐릭터 블루프린트에서 지정하여 C++의 직접적인 콘텐츠 참조를 피한다.
}

// ==================================================
// 플레이 시작과 종료
// 시작 값을 적용하고 이벤트를 연결하며 종료 시 구독과 화면 참조를 정리한다.
// ==================================================
// 기능: 시작: 평소 총 위치와 카메라 기준값을 저장하고 장착 몽타주 알림·종료 및 사망 이벤트를 구독한다.
void ASynapseProjectCharacter::BeginPlay()
{
	// Super 호출 전에 표를 적용하여 부모의 플레이 시작 처리에서도 완성된 무기 값을 읽을 수 있게 한다.
	// Apply the full profile before Blueprint BeginPlay can use the weapon.
	InitializeWeaponBalance();
	Super::BeginPlay();
	if (UGameplayStatics::GetCurrentLevelName(this, true) == TEXT("Lvl_HumanFight"))
		MovementNoiseComponent->bDrawNoiseDebug = false;

	if (IsValid(EquippedGunMesh))
	{
		EquippedGunMesh->SetRelativeTransform(CarryGunTransform);
	}

	if (IsValid(FollowCamera))
	{
		DefaultFOV = FollowCamera->FieldOfView;
		TargetFOV = DefaultFOV;
	}

	if (IsValid(CameraBoom))
	{
		DefaultCameraArmLength = CameraBoom->TargetArmLength;
		DefaultCameraSocketOffset = CameraBoom->SocketOffset;

		TargetCameraArmLength = DefaultCameraArmLength;
		TargetCameraSocketOffset = DefaultCameraSocketOffset;
	}

	if (IsValid(GetMesh()))
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			// AnimInstance는 메시가 제공한 기존 객체다. ->는 포인터 멤버 접근, .은 델리게이트 값의 멤버 접근이다.
			// this는 수신 캐릭터, &클래스::함수는 수신 멤버 함수 표현이며 AddUniqueDynamic은 중복 연결을 막는다.
			AnimInstance->OnPlayMontageNotifyBegin.AddUniqueDynamic(
				this, &ASynapseProjectCharacter::HandleMontageNotifyBegin);

			AnimInstance->OnMontageEnded.AddUniqueDynamic(this, &ASynapseProjectCharacter::HandleEquipMontageEnded);
		}
	}

	// 사망 방송은 공통 이동 정리를 호출한다. 한소라의 별도 사망 연출도 같은 이벤트를 구독한다.
	HealthComponent->OnDied.AddDynamic(this, &ASynapseProjectCharacter::HandleDeath);
	RestorePistolAfterTravel();
}

// 기능: 종료: 사망·몽타주 이벤트 연결을 해제하고 생성한 조준점 위젯을 제거한다.
void ASynapseProjectCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EndPlayReason == EEndPlayReason::LevelTransition)
		StorePistolForTravel();
	// 시작 때 연결한 이벤트를 대칭으로 해제한다. 화면에서 제거한 위젯의 강한 멤버 참조도 비운다.
	CancelReload();
	HealthComponent->OnDied.RemoveDynamic(this, &ASynapseProjectCharacter::HandleDeath);

	if (IsValid(GetMesh()))
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this,
			                                                     &ASynapseProjectCharacter::HandleMontageNotifyBegin);

			AnimInstance->OnMontageEnded.RemoveDynamic(this, &ASynapseProjectCharacter::HandleEquipMontageEnded);
		}
	}

	if (IsValid(CrosshairWidget))
	{
		CrosshairWidget->RemoveFromParent();
		CrosshairWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

// 생성 시점에 따라 PossessedBy가 BeginPlay보다 먼저 또는 나중에 호출될 수 있다.
void ASynapseProjectCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (HasActorBegunPlay())
		RestorePistolAfterTravel();
}

void ASynapseProjectCharacter::UnPossessed()
{
	// 맵 종료 시 컨트롤러가 먼저 분리되는 경우에도 현재 탄약을 잃지 않는다.
	StorePistolForTravel();
	Super::UnPossessed();
}

void ASynapseProjectCharacter::StorePistolForTravel()
{
	if (!IsPlayerControlled() || !GetGameInstance())
		return;
	if (auto* Inventory = GetGameInstance()->GetSubsystem<USynapsePlayerInventorySubsystem>())
	{
		// 획득 모션 중 이동해도 이미 소비한 바닥 권총을 유지한다.
		UStaticMesh* SavedGunMesh = nullptr;
		if (bIsEquipping)
			SavedGunMesh = PendingGunMesh.Get();
		else if (bHasGunEquipped && IsValid(EquippedGunMesh))
			SavedGunMesh = EquippedGunMesh->GetStaticMesh();
		Inventory->StorePistol(SavedGunMesh, PistolAmmo);
	}
}

void ASynapseProjectCharacter::RestorePistolAfterTravel()
{
	if (!IsPlayerControlled() || !GetGameInstance() || bHasGunEquipped || bIsEquipping)
		return;
	if (auto* Inventory = GetGameInstance()->GetSubsystem<USynapsePlayerInventorySubsystem>())
	{
		if (!IsValid(Inventory->GetPistolMesh()))
			return;
		// 재획득 모션/이동 잠금 없이 새 캐릭터의 손 컴포넌트에 즉시 복원한다.
		PendingGunMesh = Inventory->GetPistolMesh();
		CompleteGunEquip();
		if (bHasGunEquipped)
			PistolAmmo = FMath::Clamp(Inventory->GetPistolAmmo(), 0, GetPistolMagazineCapacity());
	}
}

// ==================================================
// 공통 사망 정리
// 사망 이벤트가 권총·조준·점프·이동 상태를 끝낸다.
// ==================================================
// 기능: 사망: 조준과 점프를 끝내고 이동을 정지·비활성화한다. 현재 이 함수에는 재시작 화면 처리가 없다.
void ASynapseProjectCharacter::HandleDeath()
{
	UpdatePistolMuzzleFlash();
	CancelReload();
	StopFocus();
	StopJumping();

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	UE_LOG(LogSynapseProject, Log, TEXT("Player Died"));
}