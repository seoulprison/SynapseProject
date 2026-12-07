// 파일 역할: 게임 월드의 충돌 지형과 추가 로드된 레벨을 파쿠르 검사 대상에 등록/해제한다.
#include "SynapseTraversalWorldSubsystem.h"

#include "SynapseTraversalLibrary.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

// 기능: 게임/PIE 월드에만 지형 자동 등록을 적용한다.
bool USynapseTraversalWorldSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// 기능: 기존 레벨의 지형을 등록하고 추가 레벨 로드 이벤트를 연결한다.
void USynapseTraversalWorldSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!USynapseTraversalLibrary::IsTraversalAllowed(&InWorld))
		return;
	LevelAddedHandle =
	    FWorldDelegates::LevelAddedToWorld.AddUObject(this, &USynapseTraversalWorldSubsystem::RegisterLevel);
	// BeginPlay에서 적용되는 메시 기본 충돌이 끝난 뒤 한 번만 등록한다.
	InWorld.GetTimerManager().SetTimerForNextTick(this, &USynapseTraversalWorldSubsystem::RegisterInitialLevels);
}

// 기능: 현재 월드에 로드된 레벨들을 traversal 지형으로 등록한다.
void USynapseTraversalWorldSubsystem::RegisterInitialLevels()
{
	if (UWorld* World = GetWorld())
		for (ULevel* Level : World->GetLevels())
			RegisterLevel(Level, World);
}

// 기능: 월드 종료 때 레벨 추가 이벤트 연결을 해제한다.
void USynapseTraversalWorldSubsystem::Deinitialize()
{
	FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);
	Super::Deinitialize();
}

// 기능: 해당 레벨의 충돌 지형을 순회해 파쿠르 검사 대상에 등록한다.
void USynapseTraversalWorldSubsystem::RegisterLevel(ULevel* Level, UWorld* World)
{
	if (!Level || World != GetWorld() || !USynapseTraversalLibrary::IsTraversalAllowed(World))
		return;
	const FName AllowedTag(TEXT("SynapseParkour"));
	const FName DeniedTag(TEXT("SynapseNoParkour"));
	for (AActor* Actor : Level->Actors)
	{
		if (!IsValid(Actor) || Actor->IsA<APawn>() || Actor->IsHidden() || Actor->ActorHasTag(DeniedTag))
			continue;
		TInlineComponentArray<UStaticMeshComponent*> Components(Actor);
		for (UStaticMeshComponent* Component : Components)
		{
			// 움직이는 물체, 장식, 보이지 않는 벽, 캐릭터와 비충돌 지형은 등록하지 않는다.
			if (!IsValid(Component) || !Component->GetStaticMesh() || !Component->IsRegistered() ||
			    Component->Mobility != EComponentMobility::Static || !Component->IsVisible() ||
			    Component->bHiddenInGame || Component->IsSimulatingPhysics() || !Component->IsQueryCollisionEnabled() ||
			    Component->ComponentHasTag(DeniedTag) ||
			    Component->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Block ||
			    Component->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Block)
				continue;
			Component->ComponentTags.AddUnique(AllowedTag);
			// 재등록/메시 갱신이 공유 에셋의 기본 반응으로 되돌리지 않도록 현재 반응을 유지한다.
			Component->bUseDefaultCollision = false;
			Component->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		}
	}
}