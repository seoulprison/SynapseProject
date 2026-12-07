// 파일 역할: 좀비 웨이브의 생성/종료와 플레이어 진입·타이머 시작을 관리한다.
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
#include "Player/SynapseProjectPlayerController.h"

// 기능: 플레이어 겹침을 받는 웨이브 박스를 만들며 웨이브 진행은 타이머/사망 이벤트로 수행한다.
ASynapseZombieWaveTrigger::ASynapseZombieWaveTrigger()
{
	PrimaryActorTick.bCanEverTick = false;
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("WaveTrigger"));
	SetRootComponent(TriggerBox);
	TriggerBox->SetBoxExtent(FVector(200, 700, 220));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);
}

// 기능: 설정을 검증한 뒤 풀 생성 → 겹침 등록 → 컷신/NPC 잠금 설정 순서로 초기화한다.
void ASynapseZombieWaveTrigger::BeginPlay()
{
	Super::BeginPlay();
	if ((ZombieRoster.IsEmpty() && !ZombieClass) || SpawnLocations.IsEmpty())
	{
		UE_LOG(LogTemp, Error, TEXT("[ZombieWave] %s 클래스/스폰 위치 설정 필요"), *GetName());
		return;
	}
	TArray<TSubclassOf<ASynapsePooledZombieCharacter>> Classes;
	if (!BuildPoolClasses(Classes))
	{
		return;
	}
	CreateZombiePool(Classes);
	TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASynapseZombieWaveTrigger::HandleOverlap);
	ConfigureStoryGates();
}

// 기능: 겹친 캐릭터를 웨이브 시작 조건 검사로 전달한다.
void ASynapseZombieWaveTrigger::HandleOverlap(UPrimitiveComponent* Component, AActor* OtherActor,
                                              UPrimitiveComponent* OtherComponent, int32 BodyIndex, bool bFromSweep,
                                              const FHitResult& SweepResult)
{
	ACharacter* Player = Cast<ACharacter>(OtherActor);
	StartWave(Player);
}

// 기능: 플레이어 조종 여부·도입 종료·일회성 발동 조건을 검사해 활성화 타이머를 시작한다.
void ASynapseZombieWaveTrigger::StartWave(ACharacter* Player)
{
	if (!bIntroReady || bTriggered || Pool.IsEmpty() || !Player || !Player->IsPlayerControlled())
		return;
	WaveTarget = Player;
	bTriggered = true;
	if (!StartMessage.IsEmpty())
		if (auto* PC = Cast<ASynapseProjectPlayerController>(Player->GetController()))
			PC->ShowDialogue(StartMessage);
	UE_LOG(LogTemp, Log, TEXT("[ZombieWave] %s 진입, 풀 %d마리 활성화 시작"), *GetName(), Pool.Num());
	GetWorldTimerManager().SetTimer(SpawnTimer, this, &ASynapseZombieWaveTrigger::SpawnNextZombie,
	                                FMath::Max(0.1f, SpawnInterval), true, 0.1f);
}

// 기능: 월드 종료나 액터 제거 시 타이머와 외부 이벤트 연결을 해제한다.
void ASynapseZombieWaveTrigger::EndPlay(const EEndPlayReason::Type Reason)
{
	GetWorldTimerManager().ClearTimer(SpawnTimer);
	TriggerBox->OnComponentBeginOverlap.RemoveDynamic(this, &ASynapseZombieWaveTrigger::HandleOverlap);
	UnbindStoryGates();
	for (ASynapsePooledZombieCharacter* Zombie : Pool)
	{
		if (!IsValid(Zombie))
			continue;
		Zombie->FindComponentByClass<USynapseHealthComponent>()->OnDied.RemoveDynamic(
			this, &ASynapseZombieWaveTrigger::HandleZombieDeath);
		Zombie->Destroy();
	}
	for (ASynapseEnemyCharacter* Zombie : PlacedZombies)
		if (IsValid(Zombie))
			Zombie->FindComponentByClass<USynapseHealthComponent>()->OnDied.RemoveDynamic(
				this, &ASynapseZombieWaveTrigger::HandleZombieDeath);
	Super::EndPlay(Reason);
}