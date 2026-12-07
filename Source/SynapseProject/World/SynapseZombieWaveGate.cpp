// 파일 역할: 웨이브 완료 수신·문짝 보간·통로 충돌 및 재시작 잠금을 관리한다.
#include "World/SynapseZombieWaveGate.h"
#include "Enemy/Zombie/SynapseZombieWaveTrigger.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "TimerManager.h"

ASynapseZombieWaveGate::ASynapseZombieWaveGate()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	GateRoot = CreateDefaultSubobject<USceneComponent>(TEXT("GateRoot"));
	SetRootComponent(GateRoot);
	PassageBlocker = CreateDefaultSubobject<UBoxComponent>(TEXT("PassageBlocker"));
	PassageBlocker->SetupAttachment(GateRoot);
	PassageBlocker->SetBoxExtent(FVector(28.f, 140.f, 165.f));
	PassageBlocker->SetCollisionProfileName(TEXT("BlockAll"));
	PassageBlocker->SetGenerateOverlapEvents(false);
	PassageBlocker->SetCanEverAffectNavigation(false);
}

// 기능: 기존 문짝을 닫고 완료 이벤트를 연결한다. 이미 완료된 웨이브도 검사한다.
void ASynapseZombieWaveGate::BeginPlay()
{
	Super::BeginPlay();
	OpenAmount = 0.f;
	bUnlocked = false;
	for (const FSynapseZombieGateLeaf& Leaf : DoorLeaves)
	{
		if (IsValid(Leaf.DoorActor))
		{
			if (USceneComponent* Root = Leaf.DoorActor->GetRootComponent())
				Root->SetMobility(EComponentMobility::Movable);
		}
	}
	ApplyDoorPose();
	for (ASynapseZombieWaveTrigger* Wave : RequiredClearedWaves)
		if (IsValid(Wave))
			Wave->OnWaveCleared.AddUniqueDynamic(this, &ASynapseZombieWaveGate::EvaluateWaveState);
	EvaluateWaveState();
	// ResetWave로 웨이브를 재사용할 때도 문을 다시 잠근다. 문짝 Tick은 보간 중에만 켠다.
	GetWorldTimerManager().SetTimer(WaveStateTimer, this, &ASynapseZombieWaveGate::EvaluateWaveState, 0.25f, true);
}

// 기능: 연결된 웨이브가 모두 완료되고 문짝 참조도 유효할 때만 열기 시작한다.
void ASynapseZombieWaveGate::EvaluateWaveState()
{
	const bool bReady = !RequiredClearedWaves.IsEmpty() && !DoorLeaves.IsEmpty() &&
	                    !DoorLeaves.ContainsByPredicate([](const FSynapseZombieGateLeaf& Leaf)
	                                                   { return !IsValid(Leaf.DoorActor); }) &&
	                    !RequiredClearedWaves.ContainsByPredicate([](const ASynapseZombieWaveTrigger* Wave)
	                                                             { return !IsValid(Wave) || !Wave->IsWaveCompleted(); });
	if (bReady != bUnlocked)
	{
		bUnlocked = bReady;
		SetActorTickEnabled(true);
		UE_LOG(LogTemp, Log, TEXT("[ZombieGate] %s %s"), *GetName(), bUnlocked ? TEXT("opening") : TEXT("locking"));
	}
	if (!bUnlocked || OpenAmount < 1.f)
		PassageBlocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}

// 기능: 실제 경첩 변환 사이를 부드럽게 보간하고 끝났을 때만 통로 충돌을 해제한다.
void ASynapseZombieWaveGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Direction = bUnlocked ? 1.f : -1.f;
	OpenAmount = FMath::Clamp(OpenAmount + Direction * DeltaSeconds / FMath::Max(0.1f, OpenSeconds), 0.f, 1.f);
	ApplyDoorPose();
	if ((bUnlocked && OpenAmount >= 1.f) || (!bUnlocked && OpenAmount <= 0.f))
	{
		PassageBlocker->SetCollisionEnabled(bUnlocked ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
		SetActorTickEnabled(false);
	}
}

void ASynapseZombieWaveGate::ApplyDoorPose()
{
	const float Alpha = OpenAmount * OpenAmount * (3.f - 2.f * OpenAmount);
	for (const FSynapseZombieGateLeaf& Leaf : DoorLeaves)
	{
		if (!IsValid(Leaf.DoorActor))
			continue;
		FTransform Pose;
		Pose.Blend(Leaf.ClosedTransform, Leaf.OpenTransform, Alpha);
		Leaf.DoorActor->SetActorTransform(Pose, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

bool ASynapseZombieWaveGate::IsGateBlocking() const
{
	return PassageBlocker->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
}

// 기능: 월드 종료 때 웨이브 delegate와 반복 검사 타이머를 해제한다.
void ASynapseZombieWaveGate::EndPlay(const EEndPlayReason::Type Reason)
{
	GetWorldTimerManager().ClearTimer(WaveStateTimer);
	for (ASynapseZombieWaveTrigger* Wave : RequiredClearedWaves)
		if (IsValid(Wave))
			Wave->OnWaveCleared.RemoveDynamic(this, &ASynapseZombieWaveGate::EvaluateWaveState);
	Super::EndPlay(Reason);
}
