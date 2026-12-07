// 파일 역할: 인간 적의 전투 캡슐과 MetaHuman 자식 외형을 동기화하고 무기·피부 마스크·외형 성능 설정을 적용한다.
#include "Enemy/Human/SynapseMetaHumanEnemyCharacter.h"

#include "Components/ChildActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/LODSyncComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Enemy/Human/SynapseMetaHumanFaceAnimInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimSequence.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ASynapseMetaHumanEnemyCharacter::ASynapseMetaHumanEnemyCharacter()
{
	MetaHumanAppearance = CreateDefaultSubobject<UChildActorComponent>(TEXT("MetaHumanAppearance"));
	MetaHumanAppearance->SetupAttachment(GetMesh());
	MetaHumanAppearance->SetRelativeTransform(FTransform::Identity);
	RifleMuzzleBurst = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RifleMuzzleBurst"));
	RifleMuzzleBurst->SetupAttachment(RifleMesh, TEXT("Muzzle"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane"));
	RifleMuzzleBurst->SetStaticMesh(Plane.Object);
	RifleMuzzleBurst->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	RifleMuzzleBurst->SetRelativeScale3D(FVector(0.15f));
	RifleMuzzleBurst->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RifleMuzzleBurst->SetCanEverAffectNavigation(false);
	RifleMuzzleBurst->SetCastShadow(false);
	RifleMuzzleBurst->SetVisibility(false);
}

void ASynapseMetaHumanEnemyCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (MetaHumanAppearance->GetChildActorClass() != MetaHumanAppearanceClass)
	{
		MetaHumanAppearance->SetChildActorClass(MetaHumanAppearanceClass);
	}
	ConfigureAppearance();
}

void ASynapseMetaHumanEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	ConfigureAppearance();
	bHumanFightPerformanceActive =
	    bOptimizeHumanFight && UGameplayStatics::GetCurrentLevelName(this, true) == TEXT("Lvl_HumanFight");
	if (bHumanFightPerformanceActive)
		ConfigureHumanFightPerformance();
	RifleMuzzleBurst->AttachToComponent(RifleMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale,
	                                    RifleMuzzleSocketName);
	RifleMuzzleBurst->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	RifleMuzzleBurst->SetRelativeScale3D(FVector(0.15f));
	if (RifleMuzzleBurstMaterial)
		RifleMuzzleBurst->SetMaterial(0, RifleMuzzleBurstMaterial);
	HealthComponent->OnDied.AddUniqueDynamic(this, &ASynapseMetaHumanEnemyCharacter::HideRifleMuzzleBurst);
	if (RifleEquipAnimation)
	{
		TemplateEquipUntil = GetWorld()->GetTimeSeconds() + 1.1;
		GetMesh()->GetAnimInstance()->PlaySlotAnimationAsDynamicMontage(
		    RifleEquipAnimation, TEXT("DefaultSlot"), 0.12f, 0.12f, RifleEquipAnimation->GetPlayLength() / 1.1f);
	}
}

bool ASynapseMetaHumanEnemyCharacter::IsTemplateRifleHandActionActive() const
{
	return bRifleReloading || (GetWorld() && GetWorld()->GetTimeSeconds() < TemplateEquipUntil);
}

void ASynapseMetaHumanEnemyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// The template clips move both hands together. Avoid the legacy gun's
	// procedural cant and magazine-hand path on this differently shaped rifle.
	RifleMesh->SetRelativeTransform(RifleAttachmentTransform);
	if (bRifleReloading && !bWasRifleReloading && RifleReloadAnimation && !IsHumanDead())
	{
		GetMesh()->GetAnimInstance()->PlaySlotAnimationAsDynamicMontage(
		    RifleReloadAnimation, TEXT("DefaultSlot"), 0.08f, 0.12f,
		    RifleReloadAnimation->GetPlayLength() / FMath::Max(1.0f, RifleReloadDuration));
	}
	bWasRifleReloading = bRifleReloading;
	UpdateBodySkinMask();
	if (RifleShotsFired != LastAnimatedRifleShot)
	{
		LastAnimatedRifleShot = RifleShotsFired;
		++RifleMuzzleBursts;
		MuzzleBurstUntil = GetWorld()->GetTimeSeconds() + 0.07;
		if (RifleFireAnimation && !IsHumanDead())
		{
			GetMesh()->GetAnimInstance()->PlaySlotAnimationAsDynamicMontage(RifleFireAnimation, TEXT("DefaultSlot"),
			                                                                0.015f, 0.06f);
		}
	}
	RifleMuzzleBurst->SetVisibility(!IsHumanDead() && GetWorld()->GetTimeSeconds() < MuzzleBurstUntil);
}

// 기능: 총구 발광 외형의 짧은 표시가 끝나면 숨긴다.
void ASynapseMetaHumanEnemyCharacter::HideRifleMuzzleBurst()
{
	RifleMuzzleBurst->SetVisibility(false);
	// Combat ticking stops at death, while the body continues simulating physics.
	// Keep the world-position skin masks following its moving hands and head.
	GetWorldTimerManager().SetTimer(DeathSkinMaskTimer, this, &ASynapseMetaHumanEnemyCharacter::UpdateDeathSkinMask,
	                                1.0f / 30.0f, false);
}

// 기능: 사망 물리 포즈에서도 얼굴/몸 피부 가림 파라미터를 유지한다.
void ASynapseMetaHumanEnemyCharacter::UpdateDeathSkinMask()
{
	UpdateBodySkinMask();
	// Sleeping bodies still get a lightweight wake check; moving ragdolls retain 30 Hz.
	// Do not freeze physics or remove a corpse needed by encounter/cinematic callbacks.
	const float Interval = bHumanFightPerformanceActive && !GetMesh()->IsAnyRigidBodyAwake() ? 0.25f : 1.0f / 30.0f;
	GetWorldTimerManager().SetTimer(DeathSkinMaskTimer, this, &ASynapseMetaHumanEnemyCharacter::UpdateDeathSkinMask,
	                                Interval, false);
}

// 기능: HumanFight에서 사용하는 외형 애니메이션/틱 설정을 적용한다.
void ASynapseMetaHumanEnemyCharacter::ConfigureHumanFightPerformance()
{
	AActor* Appearance = MetaHumanAppearance->GetChildActor();
	if (!Appearance)
		return;
	TArray<ULODSyncComponent*> LODComponents;
	Appearance->GetComponents(LODComponents);
	for (ULODSyncComponent* LOD : LODComponents)
	{
		// These optimized assemblies contain two LODs, not the full cinematic set.
		const int32 RequestedLOD = FMath::Max(0, HumanFightMinLOD);
		LOD->MinLOD = LOD->NumLODs > 0 ? FMath::Min(RequestedLOD, LOD->NumLODs - 1) : RequestedLOD;
		LOD->ForcedLOD = -1;
		LOD->UpdateLOD();
	}
	TArray<USkeletalMeshComponent*> Meshes;
	Appearance->GetComponents(Meshes);
	for (USkeletalMeshComponent* Component : Meshes)
	{
		if (Component->GetFName() == TEXT("Face"))
			Component->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	}
	// The invisible combat body is the pose/IK/trace source and must keep refreshing bones.
}

void ASynapseMetaHumanEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(DeathSkinMaskTimer);
	HealthComponent->OnDied.RemoveDynamic(this, &ASynapseMetaHumanEnemyCharacter::HideRifleMuzzleBurst);
	Super::EndPlay(EndPlayReason);
}

// 기능: 몸/의상의 피부 가림 재질에 현재 뼈 위치를 전달한다.
void ASynapseMetaHumanEnemyCharacter::UpdateBodySkinMask()
{
	if (!BodySkinMaskMaterial && !FaceSkinMaskMaterial)
		return;
	const TPair<FName, FName> Parameters[] = {{TEXT("MH_HandL"), TEXT("hand_l")},
	                                          {TEXT("MH_HandR"), TEXT("hand_r")},
	                                          {TEXT("MH_Neck"), TEXT("neck_01")},
	                                          {TEXT("MH_Head"), TEXT("head")}};
	FVector Positions[4];
	bool bPositionsChanged = !bSkinMaskPositionsValid;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Parameters); ++Index)
	{
		Positions[Index] = GetMesh()->GetSocketLocation(Parameters[Index].Value);
		if (bSkinMaskPositionsValid)
			bPositionsChanged |= !Positions[Index].Equals(SkinMaskPositions[Index], 0.1f);
	}
	if (bHumanFightPerformanceActive && !bPositionsChanged)
		return;
	int32 Index = 0;
	for (const auto& Parameter : Parameters)
	{
		const FVector Position = Positions[Index];
		SkinMaskPositions[Index++] = Position;
		for (UMaterialInstanceDynamic* Material : {BodySkinMaskMaterial.Get(), FaceSkinMaskMaterial.Get()})
		{
			if (Material)
				Material->SetVectorParameterValue(Parameter.Key,
				                                  FLinearColor(Position.X, Position.Y, Position.Z, 0.0f));
		}
	}
	bSkinMaskPositionsValid = true;
}

// 기능: MetaHuman 몸과 얼굴의 외형·포즈 연결과 무기 부착을 전투 몸에 맞춘다.
void ASynapseMetaHumanEnemyCharacter::ConfigureAppearance()
{
	AActor* Appearance = MetaHumanAppearance->GetChildActor();
	if (!Appearance || !GetMesh()->GetSkeletalMeshAsset())
	{
		return;
	}

	TArray<USkeletalMeshComponent*> Meshes;
	Appearance->GetComponents(Meshes);
	USkeletalMeshComponent* Body = nullptr;
	for (USkeletalMeshComponent* Component : Meshes)
	{
		// The assembly pipeline keeps its principal body component named Body.
		if (Component->GetFName() == TEXT("Body"))
		{
			Body = Component;
			break;
		}
	}
	if (!Body || Body->GetSkeletalMeshAsset() != GetMesh()->GetSkeletalMeshAsset())
	{
		UE_LOG(LogTemp, Error, TEXT("%s: MetaHuman appearance body does not match combat mesh"), *GetName());
		return;
	}

	// The native character plays retargeted rifle clips, computes hand IK and runs death
	// physics. The assembled body follows that exact pose; its face and clothing retain
	// Epic's generated component relationships and post-process animation.
	Body->SetLeaderPoseComponent(GetMesh(), true, false);
	Body->AddTickPrerequisiteComponent(GetMesh());
	if (!BodySkinMaskMaterial || Body->GetMaterial(0) != BodySkinMaskMaterial)
	{
		BodySkinMaskMaterial = Body->CreateDynamicMaterialInstance(0);
		bSkinMaskPositionsValid = false;
	}
	UpdateBodySkinMask();
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	GetMesh()->SetVisibility(false, false);
	GetMesh()->SetHiddenInGame(true, false);

	// Bullet traces and damage must hit the combat actor, not the cosmetic child actor.
	Appearance->SetActorEnableCollision(false);
	for (USkeletalMeshComponent* Component : Meshes)
	{
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (Component->GetFName() == TEXT("Face"))
		{
			// Optimized assemblies list teeth and eyes before the face skin.
			// Resolve the skin slot by material rather than assuming slot zero.
			for (int32 Index = 0; Index < Component->GetNumMaterials(); ++Index)
			{
				UMaterialInterface* Material = Component->GetMaterial(Index);
				if (Material && Material->GetName().Contains(TEXT("Face_Skin")))
				{
					if (!FaceSkinMaskMaterial || Material != FaceSkinMaskMaterial)
					{
						FaceSkinMaskMaterial = Component->CreateDynamicMaterialInstance(Index);
						bSkinMaskPositionsValid = false;
					}
					break;
				}
			}
			// The optimized joints-only assembly does not always supply a face
			// graph that follows an external combat body. Keep its facial rest
			// bones and post process, and copy the moving neck/head explicitly.
			Component->SetAnimInstanceClass(USynapseMetaHumanFaceAnimInstance::StaticClass());
			Component->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Component->AddTickPrerequisiteComponent(GetMesh());
		}
	}
	UpdateBodySkinMask();
}