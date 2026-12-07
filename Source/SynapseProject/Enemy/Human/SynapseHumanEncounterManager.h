// 파일 역할: 등록된 인간 적의 실제 체력 사망을 집계하고 남은 적 수와 전투 완료를 알린다.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SynapseHumanEncounterManager.generated.h"

class ASynapseHumanEnemyCharacter;
class USynapseHealthComponent;

// NPC나 임무 시스템이 받을 전투 완료 알림.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSynapseHumanEncounterCompleted);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSynapseHumanRemainingEnemiesChanged, int32, RemainingCount);

// 개별 적의 행동 대신, 이 구역에 등록된 적들의 전원 처치 여부를 관리한다.
UCLASS(Blueprintable)
class SYNAPSEPROJECT_API ASynapseHumanEncounterManager : public AActor
{
	GENERATED_BODY()

public:
	ASynapseHumanEncounterManager();

	UFUNCTION(BlueprintPure, Category = "Encounter")
	int32 GetRemainingEnemyCount() const { return RemainingEnemyCount; }

	// 초기화 전의 0명과 실제 전원 처치를 구분하는 조회 함수다.
	UFUNCTION(BlueprintPure, Category = "Encounter")
	bool IsEncounterInitialized() const { return bInitialized; }

	UFUNCTION(BlueprintPure, Category = "Encounter")
	bool IsEncounterCompleted() const { return bEncounterCompleted; }

	UPROPERTY(BlueprintAssignable, Category = "Encounter")
	FSynapseHumanEncounterCompleted OnEncounterCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Encounter")
	FSynapseHumanRemainingEnemiesChanged OnRemainingEnemiesChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 맵에 배치한 관리자에서 이번 전투의 적 8명을 지정한다.
	// 전체 월드를 검색하지 않으므로 다른 구역의 적은 집계하지 않는다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Encounter")
	TArray<TObjectPtr<ASynapseHumanEnemyCharacter>> EncounterEnemies;

private:
	void InitializeEncounter();
	void RefreshRemainingEnemies(bool bForceNotification);

	// OnDied는 사망 주체 인자가 없으므로 등록된 체력들을 다시 확인한다.
	UFUNCTION()
	void HandleEnemyDied();

	// 사망한 적을 생존 목록에서 빼도, 종료 시 구독 해제에 필요한 목록은 남긴다.
	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<USynapseHealthComponent>> RegisteredHealth;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<USynapseHealthComponent>> LivingHealth;

	UPROPERTY(VisibleInstanceOnly, Category = "Encounter")
	int32 RemainingEnemyCount = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Encounter")
	bool bInitialized = false;

	UPROPERTY(VisibleInstanceOnly, Category = "Encounter")
	bool bEncounterCompleted = false;

	FTimerHandle InitializationTimer;
};