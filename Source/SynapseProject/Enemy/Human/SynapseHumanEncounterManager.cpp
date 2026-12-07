// 파일 역할: 등록된 인간 적의 실제 체력 사망을 집계하고 남은 적 수와 전투 완료를 알린다.
#include "Enemy/Human/SynapseHumanEncounterManager.h"

#include "Components/SceneComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "TimerManager.h"

ASynapseHumanEncounterManager::ASynapseHumanEncounterManager()
{
	// 사망 이벤트로만 집계하므로 매 프레임 검사할 필요가 없다.
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("EncounterRoot")));
}

void ASynapseHumanEncounterManager::BeginPlay()
{
	Super::BeginPlay();
	// 배치된 적들의 BeginPlay와 체력 초기화가 끝난 뒤 등록한다.
	InitializationTimer =
	    GetWorldTimerManager().SetTimerForNextTick(this, &ASynapseHumanEncounterManager::InitializeEncounter);
}

// 기능: 참여 적 설정을 모두 검증한 뒤 중복 없이 체력 사망 이벤트를 등록한다.
void ASynapseHumanEncounterManager::InitializeEncounter()
{
	if (bInitialized || IsActorBeingDestroyed())
		return;
	if (EncounterEnemies.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[HumanEncounter] %s: 참여 적을 지정해야 합니다."), *GetName());
		return; // 적을 지정하지 않은 상태를 전투 완료로 오인하지 않는다.
	}

	TArray<TWeakObjectPtr<USynapseHealthComponent>> ValidatedHealth;
	for (ASynapseHumanEnemyCharacter* Enemy : EncounterEnemies)
	{
		if (!IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->GetWorld() != GetWorld())
		{
			UE_LOG(LogTemp, Error, TEXT("[HumanEncounter] %s: 참여 적 목록에 유효하지 않은 항목이 있습니다."),
			       *GetName());
			return;
		}
		USynapseHealthComponent* Health = Enemy->FindComponentByClass<USynapseHealthComponent>();
		if (!IsValid(Health))
		{
			UE_LOG(LogTemp, Error, TEXT("[HumanEncounter] %s: %s에 HealthComponent가 없습니다."), *GetName(),
			       *Enemy->GetName());
			return;
		}
		// 같은 적을 두 번 지정해도 한 명으로만 등록한다.
		ValidatedHealth.AddUnique(TWeakObjectPtr<USynapseHealthComponent>(Health));
	}

	// 모두 검증한 다음 한 번에 연결한다. 잘못된 설정으로 일부 적만 집계하지 않는다.
	RegisteredHealth = MoveTemp(ValidatedHealth);
	LivingHealth = RegisteredHealth;
	bInitialized = true;
	for (const auto& Reference : RegisteredHealth)
	{
		Reference.Get()->OnDied.AddUniqueDynamic(this, &ASynapseHumanEncounterManager::HandleEnemyDied);
	}
	// 등록 전에 이미 죽은 적도 반영하고 초기 인원도 UI에 알린다.
	RefreshRemainingEnemies(true);
}

// 기능: 사망 알림을 현재 체력에 기반한 남은 적 수 집계로 전달한다.
void ASynapseHumanEncounterManager::HandleEnemyDied()
{
	RefreshRemainingEnemies(false);
}

// 기능: 체력 0인 적만 목록에서 제거하고 수량 변경·완료 알림을 중복 없이 보낸다.
void ASynapseHumanEncounterManager::RefreshRemainingEnemies(bool bForceNotification)
{
	if (!bInitialized || bEncounterCompleted || IsActorBeingDestroyed())
		return;
	LivingHealth.RemoveAll(
	    [](const TWeakObjectPtr<USynapseHealthComponent>& Reference)
	    {
		    const USynapseHealthComponent* Health = Reference.Get();
		    // 실제 체력 0만 처치로 인정한다. 이벤트 없이 삭제된 적은 처치로 계산하지 않는다.
		    // 이미 제거한 적은 목록에 없으므로 사망 알림이 반복돼도 중복 차감되지 않는다.
		    return IsValid(Health) && Health->GetCurrentHealth() <= 0.0f;
	    });

	const int32 NewCount = LivingHealth.Num();
	if (bForceNotification || RemainingEnemyCount != NewCount)
	{
		RemainingEnemyCount = NewCount;
		UE_LOG(LogTemp, Log, TEXT("[HumanEncounter] %s 남은 적: %d"), *GetName(), RemainingEnemyCount);
		OnRemainingEnemiesChanged.Broadcast(RemainingEnemyCount);
	}
	// 수신자가 다른 적을 처치하거나 관리자를 제거해도 완료 알림은 한 번만 발생한다.
	if (RemainingEnemyCount == 0 && !bEncounterCompleted && bInitialized && !IsActorBeingDestroyed())
	{
		bEncounterCompleted = true;
		UE_LOG(LogTemp, Log, TEXT("[HumanEncounter] %s 전원 처치! 전투 완료"), *GetName());
		OnEncounterCompleted.Broadcast();
	}
}

void ASynapseHumanEncounterManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bInitialized = false;
	GetWorldTimerManager().ClearTimer(InitializationTimer);
	for (const auto& Reference : RegisteredHealth)
	{
		if (USynapseHealthComponent* Health = Reference.Get())
		{
			Health->OnDied.RemoveDynamic(this, &ASynapseHumanEncounterManager::HandleEnemyDied);
		}
	}
	RegisteredHealth.Reset();
	LivingHealth.Reset();
	Super::EndPlay(EndPlayReason);
}