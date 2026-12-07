// 파일 역할: 엔딩 유물의 외형과 상호작용 조건을 제공하고 획득 연출은 EndingDirector에 전달한다.
#pragma once
#include "CoreMinimal.h"
#include "World/Interactables/SynapseInteractableActor.h"
#include "SynapseEndingArtifact.generated.h"

class ASynapseBossEndingDirector;
class UPointLightComponent;
class USphereComponent;

UCLASS()
class SYNAPSEPROJECT_API ASynapseEndingArtifact : public ASynapseInteractableActor
{
	GENERATED_BODY()

public:
	ASynapseEndingArtifact();
	virtual bool CanInteract(AActor* Interactor) const override;
	virtual bool Interact(AActor* Interactor) override;
	UPROPERTY()
	TObjectPtr<ASynapseBossEndingDirector> Ending;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USphereComponent> PickupCollision;
	void Configure(UStaticMesh* Mesh, UMaterialInterface* Material);
};