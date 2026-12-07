// 파일 역할: 기존 문짝을 회전시키고 연결된 좀비 웨이브 전원 처치 전까지 통로를 막는다.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SynapseZombieWaveGate.generated.h"

class ASynapseZombieWaveTrigger;
class UBoxComponent;
class USceneComponent;

USTRUCT(BlueprintType)
struct FSynapseZombieGateLeaf
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Zombie Gate")
	TObjectPtr<AActor> DoorActor;
	// 문짝의 원래 경첩 위치를 유지하는 월드 변환이다.
	UPROPERTY(EditAnywhere, Category = "Zombie Gate")
	FTransform ClosedTransform;
	UPROPERTY(EditAnywhere, Category = "Zombie Gate")
	FTransform OpenTransform;
};

UCLASS(Blueprintable)
class SYNAPSEPROJECT_API ASynapseZombieWaveGate : public AActor
{
	GENERATED_BODY()

public:
	ASynapseZombieWaveGate();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zombie Gate")
	TObjectPtr<USceneComponent> GateRoot;
	// 문짝 사이 틈으로 지나가지 못하게 하고, 완전히 열린 뒤에만 충돌을 해제한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zombie Gate")
	TObjectPtr<UBoxComponent> PassageBlocker;
	UPROPERTY(EditAnywhere, Category = "Zombie Gate")
	TArray<FSynapseZombieGateLeaf> DoorLeaves;
	UPROPERTY(EditAnywhere, Category = "Zombie Gate")
	TArray<TObjectPtr<ASynapseZombieWaveTrigger>> RequiredClearedWaves;
	UPROPERTY(EditAnywhere, Category = "Zombie Gate", meta = (ClampMin = "0.1"))
	float OpenSeconds = 1.8f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Zombie Gate")
	float OpenAmount = 0.f;

	UFUNCTION(BlueprintPure, Category = "Zombie Gate")
	bool IsGateOpen() const { return bUnlocked && OpenAmount >= 1.f; }
	UFUNCTION(BlueprintPure, Category = "Zombie Gate")
	bool IsGateBlocking() const;
	UFUNCTION(BlueprintCallable, Category = "Zombie Gate")
	void EvaluateWaveState();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void ApplyDoorPose();
	bool bUnlocked = false;
	FTimerHandle WaveStateTimer;
};
