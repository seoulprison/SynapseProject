// 파일 역할: 에디터 시험 월드의 내비게이션 범위 생성·빌드 도구.
// 학습 안내: 애니메이션·블루프린트·내비·시험 입력 보조 함수들을 제공하는 정적 함수 모음이다.
// 연결해서 읽기: 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// 구분할 점: WITH_EDITOR 구간과 런타임 함수를 구분한다. MarkPackageDirty는 변경 표시이며 디스크 저장이 아니다.
// 구현 읽기: 시험 내비 전용 cpp: 에디터 월드에 NavMeshBoundsVolume을 만들고 브러시 및 내비 빌드를 요청한다.
// 구현 읽기: IsGameWorld 검사로 게임 월드는 거절한다. UModel/UCubeBuilder의 Outer는 생성한 Volume이다.
// 생성 읽기: SpawnActor는 월드에 새 액터 인스턴스를 만든다. 반환 포인터를 받은 함수가 delete로 제거하는 구조가 아니다.

#include "SynapseAnimationAssetTools.h"
#if WITH_EDITOR
#include "NavMesh/NavMeshBoundsVolume.h"
#include "Builders/CubeBuilder.h"
#include "Model.h"
#include "Engine/Polys.h"
#include "Components/BrushComponent.h"
#include "NavigationSystem.h"
#include "Engine/World.h"
#endif

// ==================================================
// 시험용 내비 볼륨 구성
// 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// ==================================================
// 기능: 에디터 시험 도구: 게임 실행 월드가 아닌 곳에 고정 크기의 내비게이션 범위를 생성하고 빌드를 요청한다.
AActor* USynapseAnimationAssetTools::AddReviewNavBounds(UObject* WorldContext)
{
#if WITH_EDITOR
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World || World->IsGameWorld())
	{
		return nullptr;
	}
	ANavMeshBoundsVolume* Volume = World->SpawnActor<ANavMeshBoundsVolume>();
	if (!Volume)
	{
		return nullptr;
	}
	// 학습 포인트: Outer/소유 관계: 생성한 Volume을 Outer로 지정한 모델을 Volume의 브러시 참조에 연결한다.
	Volume->Brush = NewObject<UModel>(Volume, NAME_None, RF_Transactional);
	Volume->Brush->Initialize(nullptr, true);
	Volume->GetBrushComponent()->Brush = Volume->Brush;
	UCubeBuilder* Builder = NewObject<UCubeBuilder>(Volume);
	Builder->X = 9000;
	Builder->Y = 9000;
	Builder->Z = 600;
	Builder->Build(World, Volume);
	Volume->SetActorLocation(FVector(0, 0, 150));
	if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
	{
		Nav->RemoveNavigationBuildLock(ENavigationBuildLock::NoUpdateInEditor,
		                               UNavigationSystemV1::ELockRemovalRebuildAction::NoRebuild);
		Nav->OnNavigationBoundsUpdated(Volume);
		Nav->Build();
	}
	return Volume;
#else
	return nullptr;
#endif
}