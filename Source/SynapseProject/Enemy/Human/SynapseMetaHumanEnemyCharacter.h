// 파일 역할: 인간 적의 전투 캡슐과 MetaHuman 자식 외형을 동기화하고 무기·피부 마스크·외형 성능 설정을 적용한다.
#pragma once

#include "CoreMinimal.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "SynapseMetaHumanEnemyCharacter.generated.h"

class UChildActorComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UMaterialInterface;

/** Keep the existing combat character while an assembled MetaHuman supplies its appearance. */
UCLASS()
class SYNAPSEPROJECT_API ASynapseMetaHumanEnemyCharacter : public ASynapseHumanEnemyCharacter
{

	GENERATED_BODY()

public:
	ASynapseMetaHumanEnemyCharacter();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	bool IsTemplateRifleHandActionActive() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|MetaHuman|Rifle")
	TObjectPtr<UAnimSequence> RifleIdleAnimation;
	// F/B/L/R run loops retargeted from the same GAS source used by HanSora.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|MetaHuman|Locomotion")
	TArray<TObjectPtr<UAnimSequence>> RifleRunAnimations;
	// Authored cm/s for walk F/B/L/R followed by run F/B/L/R, measured before baking in place.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|MetaHuman|Locomotion")
	TArray<float> RifleLocomotionReferenceSpeeds;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|MetaHuman|Rifle")
	TObjectPtr<UAnimSequence> RifleFireAnimation;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|MetaHuman|Rifle")
	TObjectPtr<UMaterialInterface> RifleMuzzleBurstMaterial;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Human Enemy|MetaHuman|Rifle")
	TObjectPtr<UStaticMeshComponent> RifleMuzzleBurst;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|MetaHuman|Rifle")
	int32 RifleMuzzleBursts = 0;

	/** An assembled MetaHuman actor Blueprint. Its body must match this character's mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|MetaHuman")
	TSubclassOf<AActor> MetaHumanAppearanceClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Human Enemy|MetaHuman")
	TObjectPtr<UChildActorComponent> MetaHumanAppearance;

	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|MetaHuman")
	TObjectPtr<UMaterialInstanceDynamic> BodySkinMaskMaterial;
	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|MetaHuman")
	TObjectPtr<UMaterialInstanceDynamic> FaceSkinMaskMaterial;

	/** Applied only to runtime guards in Lvl_HumanFight; cinematic characters are separate. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|MetaHuman|Performance")
	bool bOptimizeHumanFight = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|MetaHuman|Performance", meta = (ClampMin = "0"))
	int32 HumanFightMinLOD = 1;

private:
	void ConfigureAppearance();
	void UpdateBodySkinMask();
	void UpdateDeathSkinMask();
	void ConfigureHumanFightPerformance();
	bool bHumanFightPerformanceActive = false;
	bool bSkinMaskPositionsValid = false;
	FVector SkinMaskPositions[4];
	int32 LastAnimatedRifleShot = 0;
	bool bWasRifleReloading = false;
	double MuzzleBurstUntil = 0.0;
	double TemplateEquipUntil = 0.0;
	FTimerHandle DeathSkinMaskTimer;
	UFUNCTION()
	void HideRifleMuzzleBurst();
};