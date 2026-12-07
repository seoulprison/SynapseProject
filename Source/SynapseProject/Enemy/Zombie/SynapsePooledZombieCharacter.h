// 파일 역할: 공통 적의 좀비를 숨김 대기 → 활성화/추적 → 사망 표시 → 풀 반환 순서로 재사용한다.
#pragma once
#include "CoreMinimal.h"
#include "Enemy/Common/Character/SynapseEnemyCharacter.h"
#include "SynapsePooledZombieCharacter.generated.h"

// 생성/삭제 대신 숨김·체력·충돌·AI 상태를 초기화해 같은 좀비를 재사용한다.
UCLASS(Blueprintable)
class SYNAPSEPROJECT_API ASynapsePooledZombieCharacter : public ASynapseEnemyCharacter
{
	GENERATED_BODY()

public:
	ASynapsePooledZombieCharacter();
	bool ActivateFromPool(const FVector& Location, AActor* Player);
	UFUNCTION(BlueprintCallable, Category = "Zombie|Pool")
	void ReturnToPool();
	UFUNCTION(BlueprintPure, Category = "Zombie|Pool")
	bool IsPoolActive() const { return bPoolActive; }

	virtual bool IsGameplayActive() const override { return bPoolActive && !bIsDead; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Pool", meta = (ClampMin = "0.1"))
	float CorpseVisibleSeconds = 4.0f;

private:
	UFUNCTION()
	void HandlePoolDeath();
	bool bPoolActive = false;
	FTimerHandle ReturnTimer;
};