// 파일 역할: 좀비 roster/풀·생존 상한·활성화 지점·컷신/완료 NPC 연결과 웨이브 진행 상태를 선언한다.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SynapseZombieWaveTrigger.generated.h"
class UBoxComponent;
class ACharacter;
class ASynapsePooledZombieCharacter;
class ASynapseEnemyCharacter;
class ASynapseDormSlumIntroDirector;
class ASynapseDialogueNPC;

USTRUCT(BlueprintType)
struct FSynapseZombieWaveRosterEntry
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombie Wave")
	TSubclassOf<ASynapsePooledZombieCharacter> ZombieClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombie Wave", meta = (ClampMin = "1", ClampMax = "24"))
	int32 Count = 1;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSynapseZombieWaveCleared);

UCLASS(Blueprintable)
class SYNAPSEPROJECT_API ASynapseZombieWaveTrigger : public AActor
{
	GENERATED_BODY()

public:
	ASynapseZombieWaveTrigger();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zombie Wave")
	TObjectPtr<UBoxComponent> TriggerBox;
	UPROPERTY(EditAnywhere, Category = "Zombie Wave")
	TSubclassOf<ASynapsePooledZombieCharacter> ZombieClass;
	UPROPERTY(EditAnywhere, Category = "Zombie Wave", meta = (ClampMin = "1", ClampMax = "24"))
	int32 PoolSize = 6;
	// 비어 있으면 기존 단일 클래스/PoolSize 설정을 그대로 사용한다.
	UPROPERTY(EditAnywhere, Category = "Zombie Wave")
	TArray<FSynapseZombieWaveRosterEntry> ZombieRoster;
	// 기존 배치 좀비도 같은 생존 상한/활성화 순서/전원 처치 조건으로 관리한다.
	UPROPERTY(EditAnywhere, Category = "Zombie Wave")
	TArray<TObjectPtr<ASynapseEnemyCharacter>> PlacedZombies;
	UPROPERTY(EditAnywhere, Category = "Zombie Wave", meta = (ClampMin = "1", ClampMax = "24"))
	int32 MaxActiveZombies = 24;
	// 이전 매복은 가림을 요구한다. 사방 습격 구간은 먼 접근 지점을 사용할 수 있다.
	UPROPERTY(EditAnywhere, Category = "Zombie Wave")
	bool bRequireHiddenSpawns = true;
	UPROPERTY(EditAnywhere, Category = "Zombie Wave", meta = (ClampMin = "100"))
	float MinSpawnDistance = 600.f;
	// 도착 컷신이 끝난 뒤 박스를 켜므로 하차 위치 안에 이미 있어도 발동한다.
	UPROPERTY(EditAnywhere, Category = "Zombie Wave|Story")
	TObjectPtr<ASynapseDormSlumIntroDirector> StartAfterIntro;
	UPROPERTY(EditAnywhere, Category = "Zombie Wave|Story")
	TObjectPtr<ASynapseDialogueNPC> CompletionNPC;
	UPROPERTY(EditAnywhere, Category = "Zombie Wave|Story")
	TArray<TObjectPtr<ASynapseZombieWaveTrigger>> RequiredClearedWaves;
	// 월드 좌표, 좀비 캡슐 중심 높이. 숨겨진 건물/골목에 배치한다.
	UPROPERTY(EditAnywhere, Category = "Zombie Wave")
	TArray<FVector> SpawnLocations;
	UPROPERTY(EditAnywhere, Category = "Zombie Wave", meta = (ClampMin = "0.1"))
	float SpawnInterval = 0.8f;
	// 비어 있지 않으면 이 웨이브에 처음 진입했을 때 기존 하단 대사 패널로 안내한다.
	UPROPERTY(EditAnywhere, Category = "Zombie Wave|UI")
	FText StartMessage;
	UPROPERTY(BlueprintAssignable, Category = "Zombie Wave")
	FSynapseZombieWaveCleared OnWaveCleared;
	UFUNCTION(BlueprintPure, Category = "Zombie Wave")
	int32 GetAliveZombieCount() const { return AliveCount; }

	UFUNCTION(BlueprintPure, Category = "Zombie Wave")
	bool IsWaveCompleted() const { return bCompleted; }

	// 모든 시체가 반환된 뒤 다시 쓸 수 있다. 제출용 배치는 기본적으로 한 번만 발동한다.
	UFUNCTION(BlueprintCallable, Category = "Zombie Wave")
	bool ResetWave();
	// 에디터에서 새 길찾기 볼륨을 배치한 뒤 경로 데이터를 생성한다.
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Zombie Wave")
	void RebuildWaveNavigation();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* Component, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
	                   int32 BodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	UFUNCTION()
	void HandleZombieDeath();
	UFUNCTION()
	void HandleIntroFinished(bool bCompletedIntro);
	UFUNCTION()
	void TryRevealCompletionNPC();
	// 초기화 책임 분리: roster 검증/순서 → 풀 생성 → 컷신·NPC 이벤트 연결.
	bool BuildPoolClasses(TArray<TSubclassOf<ASynapsePooledZombieCharacter>>& OutClasses) const;
	void CreateZombiePool(const TArray<TSubclassOf<ASynapsePooledZombieCharacter>>& Classes);
	void ConfigureStoryGates();
	void UnbindStoryGates();
	void StartWave(ACharacter* Player);
	void SetCompletionNPCAvailable(bool bAvailable);
	void SpawnNextZombie();
	bool ChooseHiddenSpawn(FVector& Location) const;
	UPROPERTY(Transient)
	TArray<TObjectPtr<ASynapsePooledZombieCharacter>> Pool;
	UPROPERTY(Transient)
	TArray<TObjectPtr<ASynapseEnemyCharacter>> WaveSpawnOrder;
	TWeakObjectPtr<AActor> WaveTarget;
	FTimerHandle SpawnTimer;
	int32 NextZombie = 0;
	int32 AliveCount = 0;
	bool bTriggered = false;
	bool bCompleted = false;
	bool bIntroReady = true;
	bool bNPCReleased = false;
	FTransform CompletionNPCTransform;
	bool bNPCOriginallyHidden = false;
	bool bNPCOriginallyCollisionEnabled = true;
	bool bNPCOriginallyTickEnabled = true;
	uint8 NPCOriginalMovementMode = 1;
	TArray<TPair<TWeakObjectPtr<AActor>, bool>> NPCChildVisibility;
};