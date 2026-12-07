// 파일 역할: 보스 패배 → 퇴장 연출 → 유물 등장/획득 → 데모 종료 화면의 진행을 관리한다.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SynapseBossEndingDirector.generated.h"

class ASynapseDemogorgonBoss;
class ASynapseDormSlumIntroDirector;
class ASynapseEndingArtifact;
class ULevelSequence;
class USoundBase;
class UStaticMesh;
class UMaterialInterface;
class USynapseDemoEndWidget;

UENUM(BlueprintType)
enum class ESynapseBossEndingStage : uint8
{
	Fighting,
	ShowingDefeat,
	WaitingForPickup,
	ShowingPickup,
	Complete
};

// 보스 사망 → 소멸/유물 → 직접 상호작용 → 줍기/얼굴 클로즈업 → 데모 종료.
UCLASS()
class SYNAPSEPROJECT_API ASynapseBossEndingDirector : public AActor
{
	GENERATED_BODY()

public:
	ASynapseBossEndingDirector();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	TObjectPtr<ASynapseDemogorgonBoss> Boss;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	TSoftObjectPtr<ULevelSequence> DefeatSequence;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	TSoftObjectPtr<ULevelSequence> PickupSequence;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	TObjectPtr<USoundBase> CalmMusic;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	TObjectPtr<USoundBase> BattleMusic;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	TObjectPtr<UStaticMesh> ArtifactMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	TObjectPtr<UMaterialInterface> ArtifactMaterial;
	// Shared by the world pickup and the matching cinematic prop.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	FTransform ArtifactMeshTransform = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(0.12f, 0.08f, 0.14f));
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	float DisappearSeconds = 7.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	float PickupContactSeconds = 3.f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Ending")
	ESynapseBossEndingStage Stage = ESynapseBossEndingStage::Fighting;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Ending")
	TObjectPtr<ASynapseEndingArtifact> Artifact;

	bool BeginPickup(AActor* Interactor);
	UFUNCTION(BlueprintPure, Category = "Ending")
	bool IsArtifactReady() const { return Stage == ESynapseBossEndingStage::WaitingForPickup; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UFUNCTION()
	void HandleDefeated();
	UFUNCTION()
	void HandleIntroFinished(bool bCompleted);
	void RevealArtifact();
	void ShowEndScreen();
	void PlaySequence(TSoftObjectPtr<ULevelSequence> Sequence);
	UPROPERTY()
	TObjectPtr<ASynapseDormSlumIntroDirector> Intro;
	UPROPERTY()
	TObjectPtr<USynapseDemoEndWidget> EndWidget;
	bool bArtifactRevealed = false;
	bool bEndingShutdown = false;
};