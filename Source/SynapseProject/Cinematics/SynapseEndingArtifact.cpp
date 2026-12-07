// 파일 역할: 엔딩 유물의 외형과 상호작용 조건을 제공하고 획득 연출은 EndingDirector에 전달한다.
#include "Cinematics/SynapseEndingArtifact.h"
#include "Cinematics/SynapseBossEndingDirector.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

ASynapseEndingArtifact::ASynapseEndingArtifact()
{
	// Keep the pickup origin independent of the imported mesh's pivot and scale.
	USceneComponent* ArtifactRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ArtifactRoot"));
	SetRootComponent(ArtifactRoot);
	InteractableMesh->SetupAttachment(ArtifactRoot);
	InteractionPromptComponent->SetupAttachment(ArtifactRoot);
	InteractionDisplayName = NSLOCTEXT("SynapseEnding", "Artifact", "미지의 물체");
	InteractionHint = NSLOCTEXT("SynapseEnding", "Pickup", "[E] 줍기");
	InteractableMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractableMesh->SetCollisionObjectType(ECC_WorldDynamic);
	InteractableMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractableMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("ArtifactGlow"));
	Glow->SetupAttachment(RootComponent);
	Glow->SetRelativeLocation(FVector(0, 0, 16));
	Glow->SetLightColor(FLinearColor(0.35f, 0.55f, 1.f));
	Glow->SetIntensity(250.f);
	Glow->SetAttenuationRadius(220.f);
	// 작은 유물이 바닥의 단순 충돌에 일부 묻혀도 주변 탐색과 안내가 가려지지 않는다.
	PickupCollision = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollision"));
	PickupCollision->SetupAttachment(RootComponent);
	PickupCollision->SetAbsolute(false, false, true);
	PickupCollision->InitSphereRadius(35.f);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupCollision->SetCollisionObjectType(ECC_WorldDynamic);
	PickupCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

// 기능: 지정된 유물 메시와 재질을 적용한다.
void ASynapseEndingArtifact::Configure(UStaticMesh* Mesh, UMaterialInterface* Material)
{
	InteractableMesh->SetStaticMesh(Mesh);
	if (Material)
		InteractableMesh->SetMaterial(0, Material);
	InteractableMesh->SetRelativeTransform(
	    Ending ? Ending->ArtifactMeshTransform
	           : FTransform(FQuat::Identity, FVector::ZeroVector, FVector(0.12f, 0.08f, 0.14f)));
	PickupCollision->SetWorldLocation(GetActorLocation() + FVector(0, 0, 30));
}

// 기능: 엔딩 단계가 획득을 허용하고 요청자가 유효한지 확인한다.
bool ASynapseEndingArtifact::CanInteract(AActor* Interactor) const
{
	const APawn* Pawn = Cast<APawn>(Interactor);
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	const USynapseHealthComponent* Health = Pawn ? Pawn->FindComponentByClass<USynapseHealthComponent>() : nullptr;
	return Super::CanInteract(Interactor) && Ending && Ending->IsArtifactReady() && PC && PC->IsLocalController() &&
	       !PC->bCinematicMode && Health && Health->GetCurrentHealth() > 0.f &&
	       FVector::DistSquared(GetActorLocation(), Pawn->GetActorLocation()) <= FMath::Square(250.f);
}

// 기능: 유물 상호작용을 엔딩 관리자의 획득 연출 시작으로 전달한다.
bool ASynapseEndingArtifact::Interact(AActor* Interactor)
{
	if (!CanInteract(Interactor) || !Ending->BeginPickup(Interactor))
		return false;
	SetInteractionPromptVisible(false);
	return true;
}