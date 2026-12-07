// 파일 역할: 인간 적의 컴포넌트 구성·시작과 소총 외형/재장전 단계의 시간 갱신을 담당한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/WidgetComponent.h"
#include "Components/AudioComponent.h"
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Enemy/Human/SynapseHumanRifleAnimInstance.h"
#include "Components/SynapseHealthComponent.h"
#include "Perception/AISense_Hearing.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

// 기능: 인간 적의 소총·탄창·총구 빛·피격 음성·경계 UI와 이동 기본값을 구성한다.
ASynapseHumanEnemyCharacter::ASynapseHumanEnemyCharacter()
{
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> BloodImpact(
	    TEXT("/Game/_Assets/Blood_VFX_Pack/Particles/Parts/P_E_Blood_Hit.P_E_Blood_Hit"));
	BloodHitEffect = BloodImpact.Object;
	AIControllerClass = ASynapseHumanEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCapsuleComponent()->InitCapsuleSize(35.0f, 90.0f);
	BaseEyeHeight = 70.0f;
	bUseControllerRotationYaw = false;
	PatrolSpeed = 180.0f;
	ChaseSpeed = 380.0f;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	DamageVoiceComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("DamageVoice"));
	DamageVoiceComponent->SetupAttachment(GetMesh(), TEXT("head"));
	DamageVoiceComponent->SetAutoActivate(false);
	DamageVoiceComponent->SetComponentTickEnabled(false);
	DamageVoiceComponent->bAutoDestroy = false;
	RifleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RifleMesh"));
	RifleMesh->SetupAttachment(GetMesh(), TEXT("hand_r"));
	RifleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RifleMesh->SetCanEverAffectNavigation(false);
	RifleMagazineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RifleMagazineMesh"));
	RifleMagazineMesh->SetupAttachment(RifleMesh);
	RifleMagazineMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RifleMagazineMesh->SetCanEverAffectNavigation(false);
	MuzzleFlash = CreateDefaultSubobject<UPointLightComponent>(TEXT("RifleMuzzleFlash"));
	MuzzleFlash->SetupAttachment(RifleMesh, TEXT("Muzzle"));
	MuzzleFlash->SetLightColor(FLinearColor(1.0f, 0.55f, 0.15f));
	MuzzleFlash->SetIntensity(1800.0f);
	MuzzleFlash->SetAttenuationRadius(160.0f);
	MuzzleFlash->SetCastShadows(false);
	MuzzleFlash->SetVisibility(false);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = PatrolSpeed;
	Movement->bOrientRotationToMovement = false;
	Movement->bUseControllerDesiredRotation = true;
	Movement->RotationRate = FRotator(0.0f, 360.0f, 0.0f);
	// 메시와 AnimBP는 마네킹 Blueprint에서 지정한다.
	// 소총 동작과 메시 설정은 총기 구성 스크립트에서 이 적 Blueprint에만 지정한다.

	// 1. 이 적의 기본 구성 요소로 UI 컴포넌트를 생성한다.
	// 생성자에서는 NewObject 대신 CreateDefaultSubobject를 사용한다.
	AlertWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("AlertWidget"));

	// 2. 루트에 붙여 적이 움직일 때 표시도 함께 이동하게 한다.
	// 루트 기준 위치이므로 애니메이션에는 흔들리지 않는다.
	AlertWidget->SetupAttachment(GetRootComponent());

	// 3. 캐릭터 중심보다 150cm 위에 배치한다.
	// 마네킹 머리 위에 뜨도록 잡은 초기값이다.
	AlertWidget->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));

	// 4. 화면 공간으로 표시한다.
	// 적이 돌아서도 글자가 카메라를 향해 읽히도록 한다.
	AlertWidget->SetWidgetSpace(EWidgetSpace::Screen);

	// 5. 위젯 영역의 크기와 기준점을 지정한다.
	// 아래쪽 중앙을 머리 위 위치에 맞춰 UI가 위로 펼쳐지게 한다.
	AlertWidget->SetDrawSize(FVector2D(120.0f, 60.0f));
	AlertWidget->SetPivot(FVector2D(0.5f, 1.0f));

	// 6. 표시용 컴포넌트 이므로 이동이나 공격 판정을 막지 않게 한다.
	AlertWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// 기능: 체력/피해 이벤트와 외형을 연결하고 맵별 전투 설정·소총 준비 상태를 시작한다.
void ASynapseHumanEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UGameplayStatics::GetCurrentLevelName(this, true) == TEXT("Lvl_HumanFight"))
	{
		RifleDamage *= 2.0f;
		AlertWidget->SetVisibility(false);
		AlertWidget->SetHiddenInGame(true);
	}
	// 이동 판정은 캡슐이 유지한다. 권총의 Visibility 선 검사는 몸의
	// Physics Asset으로 받도록 한다. CharacterMesh 기본 프로필은 이 채널을 무시한다.
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	HealthComponent->OnHealthChanged.AddUniqueDynamic(this, &ASynapseHumanEnemyCharacter::HandleRifleHealthChanged);
	HealthComponent->OnDied.AddUniqueDynamic(this, &ASynapseHumanEnemyCharacter::HandleRifleDeath);
	OnTakeAnyDamage.AddUniqueDynamic(this, &ASynapseHumanEnemyCharacter::HandleRifleDamage);
	// 무기 부착 뼈대와 총구/그립 소켓은 모델별로 다를 수 있으므로 인스턴스 설정을 따른다.
	RifleMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale,
	                             RifleWeaponHandBoneName);
	RifleMesh->SetStaticMesh(RifleAsset);
	RifleMesh->SetRelativeTransform(RifleAttachmentTransform);
	MuzzleFlash->AttachToComponent(RifleMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale,
	                               RifleMuzzleSocketName);
	RifleMagazineMesh->SetStaticMesh(RifleMagazineAsset);
	RifleAmmo = FMath::Max(1, RifleMagazineSize);
	GetMesh()->SetAnimInstanceClass(USynapseHumanRifleAnimInstance::StaticClass());
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	// 권총 클립 대신 소총을 양손으로 들어 올린다. 원래 클립 참조는 데이터 보존용이다.
	RifleEquipStartedAt = GetWorld()->GetTimeSeconds();
	RifleBusyUntil = RifleEquipStartedAt + 1.1;
	RifleLowering = 45.0f;
	if (RifleEquipSound)
		UGameplayStatics::PlaySoundAtLocation(this, RifleEquipSound, GetActorLocation(), 0.6f);
}

// 기능: 소총 반동·기울기·탄창 이동·재장전 단계 음향과 탄약 보충을 시간에 따라 갱신한다.
void ASynapseHumanEnemyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	RifleRecoil = FMath::FInterpTo(RifleRecoil, 0.0f, DeltaSeconds, 14.0f);
	RifleHitReaction = FMath::FInterpTo(RifleHitReaction, 0.0f, DeltaSeconds, 9.0f);
	MuzzleFlash->SetVisibility(!bIsDead && Now < FlashUntil);
	if (bIsDead)
	{
		bRifleAiming = false;
		bRifleReloading = false;
		RifleMagazineMesh->SetRelativeLocation(FVector::ZeroVector);
		RifleMagazineMesh->SetVisibility(true);
		return;
	}
	const float Progress = GetRifleReloadProgress();
	const float Equip = FMath::Clamp(static_cast<float>((Now - RifleEquipStartedAt) / 1.1), 0.0f, 1.0f);
	const float ActionLowering =
	    bRifleReloading ? 23.0f * FMath::Sin(Progress * PI) : 45.0f * (1.0f - FMath::SmoothStep(0.0f, 1.0f, Equip));
	const float DesiredLowering = ActionLowering + (bRifleAiming ? 0.0f : 12.0f);
	RifleLowering = FMath::FInterpTo(RifleLowering, DesiredLowering, DeltaSeconds, 8.0f);
	// 재장전 때 총을 옆으로 기울인다. 오른손 손잡이 위치는 유지한다.
	const float Cant = bRifleReloading ? 18.0f * FMath::Sin(Progress * PI) : 0.0f;
	const FQuat CantRotation(FVector::YAxisVector, FMath::DegreesToRadians(Cant));
	const FVector RightGrip(0, 17.5f, 12);
	const FTransform Offset(CantRotation,
	                        RightGrip - CantRotation.RotateVector(RightGrip) + FVector(0, RifleRecoil * 0.15f, 0));
	RifleMesh->SetRelativeTransform(Offset * RifleAttachmentTransform);
	RifleMagazineMesh->SetRelativeLocation(GetRifleMagazineOffset());
	RifleMagazineMesh->SetVisibility(!bRifleReloading || Progress < 0.39f || Progress >= 0.52f);
	if (bRifleReloading)
	{
		const float Times[] = {0.16f, 0.47f, 0.74f, 0.87f};
		USoundBase* Sounds[] = {RifleMagOutSound, RifleMagDrawSound, RifleReloadSound, RifleChargeSound};
		for (uint8 i = 0; i < 4; ++i)
		{
			if (Progress >= Times[i] && !(RifleReloadSoundMask & (1 << i)))
			{
				RifleReloadSoundMask |= (1 << i);
				if (Sounds[i])
					UGameplayStatics::PlaySoundAtLocation(this, Sounds[i], RifleMesh->GetComponentLocation(), 0.6f);
			}
		}
	}
	if (bRifleReloading && Now >= RifleBusyUntil)
	{
		RifleAmmo = FMath::Max(1, RifleMagazineSize);
		bRifleReloading = false;
		BurstShots = 0;
		RifleMagazineMesh->SetRelativeLocation(FVector::ZeroVector);
		RifleMagazineMesh->SetVisibility(true);
	}
}