// 파일 역할: 컷신 MetaHuman 얼굴의 머리/목 월드 위치를 피부 마스크 재질에 전달한다.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SynapseCinematicSkinComponent.generated.h"

class USkeletalMeshComponent;
class UMaterialInstanceDynamic;

// A private cinematic appearance component; no gameplay or shared MetaHuman assets are modified.
UCLASS(ClassGroup = (Cinematics), meta = (BlueprintSpawnableComponent))
class SYNAPSEPROJECT_API USynapseCinematicSkinComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USynapseCinematicSkinComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void OnRegister() override;

private:
	void UpdateSkinMask();

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> FaceComponent;
};