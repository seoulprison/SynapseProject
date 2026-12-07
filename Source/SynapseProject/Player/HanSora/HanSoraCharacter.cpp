// 파일 역할: 한소라 기본 외형·에셋·카메라를 구성하고 생명주기 이벤트를 연결한다. 외형/입력/피격 구현은 기능별 cpp에
// 있다.
#include "HanSoraCharacter.h"
#include "Player/HanSora/Animation/HanSoraAnimInstance.h"
#include "Components/ChildActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "InputAction.h"
#include "Animation/AnimSequence.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

// ==================================================
// 한소라 기본 외형과 에셋
// 부모 공통 구성에 리타깃 몸·외형 자식 액터·전용 에셋과 카메라 기본값을 더한다.
// ==================================================
// 기능: 한소라 외형 구성: 이동 원본 메시·리타깃 몸·외형 자식 액터를 연결하고 기본 카메라 및 입력 에셋을 지정한다.
AHanSoraCharacter::AHanSoraCharacter()
{
	// 부모 생성자의 공통 컴포넌트가 이미 준비된 뒤 한소라 기본 에셋과 추가 컴포넌트를 설정한다.
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Death(
	    TEXT("/Game/_Assets/Synapse/Characters/HanSora/Animations/Death/AS_HanSora_Death"));
	DeathAnimation = Death.Object;
	static ConstructorHelpers::FObjectFinder<USoundBase> HitSound(
	    TEXT("/Game/_Assets/Audio/HanSora/SW_HanSora_FleshImpact.SW_HanSora_FleshImpact"));
	HitImpactSound = HitSound.Object;
	// The supplied death MP3 is byte-identical to the previously imported scream.
	static ConstructorHelpers::FObjectFinder<USoundBase> DeathSound(
	    TEXT("/Game/_Assets/Audio/HanSora/Voice/SW_HanSora_Hurt_03"));
	DeathVoice = DeathSound.Object;
	for (const TCHAR* Path :
	     {TEXT("/Game/_Assets/Audio/HanSora/Voice/SW_HanSora_Hurt_01"), TEXT("/Game/_Assets/Audio/HanSora/Voice/SW_HanSora_Hurt_02"),
	      TEXT("/Game/_Assets/Audio/HanSora/Voice/SW_HanSora_Hurt_03"), TEXT("/Game/_Assets/Audio/HanSora/Voice/SW_HanSora_Hurt_04")})
	{
		ConstructorHelpers::FObjectFinder<USoundBase> Voice(Path);
		if (Voice.Succeeded())
			HurtVoices.Add(Voice.Object);
	}
	GetCapsuleComponent()->InitCapsuleSize(30.f, 88.f);
	GetCharacterMovement()->MaxWalkSpeed = 180.f;
	GetCharacterMovement()->JumpZVelocity = 420.f;
	GetMesh()->SetRelativeLocation(FVector(0, 0, -88.f));
	GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	GetMesh()->SetAnimInstanceClass(UHanSoraAnimInstance::StaticClass());
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	RetargetedBody = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("RetargetedBody"));
	RetargetedBody->SetupAttachment(GetMesh());
	RetargetedBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RetargetedBody->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	RetargetedBody->SetHiddenInGame(true, false);
	RetargetedBody->SetVisibility(false, false);
	// ChildActorComponent가 외형 액터를 관리한다. 여기에는 생성할 BP 클래스 종류를 전달한다.
	Appearance = CreateDefaultSubobject<UChildActorComponent>(TEXT("Appearance"));
	Appearance->SetupAttachment(GetMesh());
	static ConstructorHelpers::FClassFinder<AActor> Visual(
	    TEXT("/Game/_Assets/Synapse/Characters/HanSora/v04/BP_HanSora_Visual_v04"));
	if (Visual.Succeeded())
	{
		Appearance->SetChildActorClass(Visual.Class);
	}
	GetCameraBoom()->TargetArmLength = 300.f;
	GetCameraBoom()->SocketOffset = FVector(0, 40, 25);
	static ConstructorHelpers::FObjectFinder<UInputAction> Move(TEXT("/Game/_Assets/Input/Actions/IA_Move"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Look(TEXT("/Game/_Assets/Input/Actions/IA_Look"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Mouse(TEXT("/Game/_Assets/Input/Actions/IA_MouseLook"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Jump(TEXT("/Game/_Assets/Input/Actions/IA_Jump"));
	MoveAction = Move.Object;
	LookAction = Look.Object;
	MouseLookAction = Mouse.Object;
	JumpAction = Jump.Object;
}

// ==================================================
// 한소라 시작과 종료
// 부모 생명주기를 유지하며 피격·사망 구독을 연결하고 종료 때 해제한다.
// ==================================================
// 기능: 시작: 외형의 포즈 연결을 설정하고 예제 이동 사용 시 기본 추적 카메라만 활성화한다.
void AHanSoraCharacter::BeginPlay()
{
	// Super는 ASynapseProjectCharacter다. 부모의 무기 데이터/카메라/공통 사망 연결을 먼저 실행한다.
	Super::BeginPlay();
	// auto*의 실제 타입은 USynapseHealthComponent*. 부모가 만든 기존 컴포넌트를 조회할 뿐 새로 만들지 않는다.
	if (auto* Health = FindComponentByClass<USynapseHealthComponent>())
	{
		Health->OnHealthChanged.AddUniqueDynamic(this, &AHanSoraCharacter::HandleHitImpact);
		Health->OnDied.AddUniqueDynamic(this, &AHanSoraCharacter::PlayDeathAnimation);
	}
	ConfigureAppearance();
	if (bUseGameAnimationSample)
	{
		TArray<UCameraComponent*> Cameras;
		GetComponents(Cameras);
		for (UCameraComponent* Camera : Cameras)
		{
			Camera->SetActive(Camera == GetFollowCamera());
		}
	}
	ensureMsgf(GetMesh()->GetAnimInstance(), TEXT("Han Sora requires the retargeted locomotion Animation Blueprint."));
}

// 기능: 시작 때 등록한 한소라 전용 체력/사망 수신을 해제하고 부모의 공통 종료 정리로 이어간다.
void AHanSoraCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (auto* Health = FindComponentByClass<USynapseHealthComponent>())
	{
		Health->OnHealthChanged.RemoveDynamic(this, &AHanSoraCharacter::HandleHitImpact);
		Health->OnDied.RemoveDynamic(this, &AHanSoraCharacter::PlayDeathAnimation);
	}
	Super::EndPlay(EndPlayReason);
}

// ==================================================
// 에디터·생성 시 외형 재구성
// 현재 이동 설정에 맞는 외형 부착과 포즈 연결을 갱신한다.
// ==================================================
// 기능: 생성 또는 에디터 재구성: 현재 설정에 맞게 외형 부착과 포즈 연결을 갱신한다.
void AHanSoraCharacter::OnConstruction(const FTransform& Transform)
{
	// 에디터 재구성 때도 호출되는 진입점이다. const 참조 Transform은 부모에게 그대로 전달한다.
	Super::OnConstruction(Transform);
	ConfigureAppearance();
}