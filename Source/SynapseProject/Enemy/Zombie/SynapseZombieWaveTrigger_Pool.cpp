// 파일 역할: 좀비 변종 순서와 인스턴스 풀·생존 상한·완료 집계·재사용을 관리한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Zombie/SynapseZombieWaveTrigger.h"
#include "Enemy/Zombie/SynapsePooledZombieCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Cinematics/SynapseDormSlumIntroDirector.h"
#include "NPC/SynapseDialogueNPC.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

// 기능: 단일 클래스 또는 변종 roster를 검증하고 정확한 수량 비율의 활성화 순서를 구성한다.
bool ASynapseZombieWaveTrigger::BuildPoolClasses(TArray<TSubclassOf<ASynapsePooledZombieCharacter>>& OutClasses) const
{
	if (ZombieRoster.IsEmpty())
		OutClasses.Init(ZombieClass, FMath::Clamp(PoolSize, 1, 24));
	else
	{
		int32 Total = 0;
		for (const FSynapseZombieWaveRosterEntry& Entry : ZombieRoster)
		{
			if (!Entry.ZombieClass || Entry.Count < 1)
				return false;
			Total += Entry.Count;
		}
		if (Total > 24)
		{
			UE_LOG(LogTemp, Error, TEXT("[ZombieWave] %s roster exceeds 24"), *GetName());
			return false;
		}
		TArray<int32> Used;
		Used.Init(0, ZombieRoster.Num());
		// 비율을 정확히 유지하면서 변종이 한 덩어리로만 나오지 않도록 분산한다.
		for (int32 Slot = 0; Slot < Total; ++Slot)
		{
			int32 Best = INDEX_NONE;
			float BestDeficit = -MAX_flt;
			for (int32 Index = 0; Index < ZombieRoster.Num(); ++Index)
			{
				if (Used[Index] >= ZombieRoster[Index].Count)
					continue;
				const float Deficit = float(ZombieRoster[Index].Count) * (Slot + 1) / Total - Used[Index];
				if (Deficit > BestDeficit)
				{
					BestDeficit = Deficit;
					Best = Index;
				}
			}
			OutClasses.Add(ZombieRoster[Best].ZombieClass);
			++Used[Best];
		}
	}
	return true;
}

// 기능: 배치 순서대로 좀비를 지하 대기 위치에 생성하고 사망 이벤트를 웨이브에 연결한다.
void ASynapseZombieWaveTrigger::CreateZombiePool(const TArray<TSubclassOf<ASynapsePooledZombieCharacter>>& Classes)
{
	for (const TSubclassOf<ASynapsePooledZombieCharacter>& Class : Classes)
	{
		const FTransform Parking(FRotator::ZeroRotator, GetActorLocation() - FVector(0, 0, 10000));
		ASynapsePooledZombieCharacter* Zombie = GetWorld()->SpawnActorDeferred<ASynapsePooledZombieCharacter>(
		    Class, Parking, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Zombie)
			continue;
		Zombie->FinishSpawning(Parking);
		Zombie->FindComponentByClass<USynapseHealthComponent>()->OnDied.AddUniqueDynamic(
		    this, &ASynapseZombieWaveTrigger::HandleZombieDeath);
		Pool.Add(Zombie);
	}
	// 직접 배치된 좀비도 시작부터 노출되지 않도록 대기시키고 같은 사망 집계에 연결한다.
	TSet<ASynapseEnemyCharacter*> Seen;
	PlacedZombies.RemoveAll(
	    [&Seen](ASynapseEnemyCharacter* Zombie)
	    {
		    if (!IsValid(Zombie) || Zombie->IsA<ASynapsePooledZombieCharacter>() || Seen.Contains(Zombie))
			    return true;
		    Seen.Add(Zombie);
		    return false;
	    });
	for (ASynapseEnemyCharacter* Zombie : PlacedZombies)
	{
		Zombie->DeactivateForWave();
		Zombie->FindComponentByClass<USynapseHealthComponent>()->OnDied.AddUniqueDynamic(
		    this, &ASynapseZombieWaveTrigger::HandleZombieDeath);
	}
	// 배치 좀비가 풀 전체 처치 뒤까지 기다리지 않도록 두 종류를 번갈아 활성화한다.
	WaveSpawnOrder.Reset();
	for (int32 Index = 0; Index < FMath::Max(Pool.Num(), PlacedZombies.Num()); ++Index)
	{
		if (PlacedZombies.IsValidIndex(Index))
			WaveSpawnOrder.Add(PlacedZombies[Index]);
		if (Pool.IsValidIndex(Index))
			WaveSpawnOrder.Add(Pool[Index]);
	}
}

// 기능: 플레이어 체력과 생존 상한을 지키며 풀의 다음 좀비를 활성화하고 카운트를 갱신한다.
void ASynapseZombieWaveTrigger::SpawnNextZombie()
{
	if (!WaveTarget.IsValid() || NextZombie >= WaveSpawnOrder.Num())
	{
		GetWorldTimerManager().ClearTimer(SpawnTimer);
		return;
	}
	const USynapseHealthComponent* PlayerHealth = WaveTarget->FindComponentByClass<USynapseHealthComponent>();
	if (PlayerHealth && PlayerHealth->GetCurrentHealth() <= 0.0f)
		return;
	if (AliveCount >= FMath::Clamp(MaxActiveZombies, 1, 24))
		return;
	ASynapseEnemyCharacter* Zombie = WaveSpawnOrder[NextZombie];
	if (!IsValid(Zombie))
	{
		++NextZombie;
		HandleZombieDeath();
		return;
	}
	FVector Location;
	if (!ChooseHiddenSpawn(Location))
		return;
	bool bActivated = false;
	if (ASynapsePooledZombieCharacter* PooledZombie = Cast<ASynapsePooledZombieCharacter>(Zombie))
	{
		bActivated = PooledZombie->ActivateFromPool(Location, WaveTarget.Get());
	}
	else
	{
		Zombie->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
		bActivated = Zombie->ActivateForWave(WaveTarget.Get());
	}
	if (bActivated)
	{
		++NextZombie;
		++AliveCount;
		if (NextZombie >= WaveSpawnOrder.Num())
			GetWorldTimerManager().ClearTimer(SpawnTimer);
	}
}

// 기능: 실제 생존 풀 수를 다시 집계하고 전원 활성화/처치가 끝나면 완료를 한 번 알린다.
void ASynapseZombieWaveTrigger::HandleZombieDeath()
{
	AliveCount = 0;
	for (const ASynapsePooledZombieCharacter* Zombie : Pool)
	{
		if (IsValid(Zombie) && Zombie->IsPoolActive() &&
		    Zombie->FindComponentByClass<USynapseHealthComponent>()->GetCurrentHealth() > 0.0f)
			++AliveCount;
	}
	for (const ASynapseEnemyCharacter* Zombie : PlacedZombies)
	{
		if (IsValid(Zombie) && Zombie->IsGameplayActive() &&
		    Zombie->FindComponentByClass<USynapseHealthComponent>()->GetCurrentHealth() > 0.0f)
			++AliveCount;
	}
	if (bTriggered && !bCompleted && NextZombie == WaveSpawnOrder.Num() && AliveCount == 0)
	{
		bCompleted = true;
		UE_LOG(LogTemp, Log, TEXT("[ZombieWave] %s 전원 처치"), *GetName());
		OnWaveCleared.Broadcast();
		TryRevealCompletionNPC();
	}
}

// 기능: 완료된 웨이브의 모든 시체가 풀에 반환된 뒤에만 진행 상태와 NPC 잠금을 초기화한다.
bool ASynapseZombieWaveTrigger::ResetWave()
{
	if (!bCompleted || Pool.ContainsByPredicate([](const ASynapsePooledZombieCharacter* Z)
	                                            { return !IsValid(Z) || Z->IsPoolActive(); }))
		return false;
	WaveTarget.Reset();
	NextZombie = 0;
	AliveCount = 0;
	for (ASynapseEnemyCharacter* Zombie : PlacedZombies)
		if (IsValid(Zombie))
			Zombie->DeactivateForWave();
	bTriggered = false;
	bCompleted = false;
	if (IsValid(CompletionNPC))
	{
		bNPCReleased = false;
		SetCompletionNPCAvailable(false);
	}
	return true;
}
