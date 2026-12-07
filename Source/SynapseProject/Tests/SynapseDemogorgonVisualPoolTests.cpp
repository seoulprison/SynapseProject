// 파일 역할: 포탈/가시/데칼 재사용·동시 사용량 초과 시 확장·보스 종료 시 정리를 검사한다.
// 학습 단위: 포탈/가시/데칼 재사용·동시 사용량 초과 시 확장·보스 종료 시 정리를 검사한다.
// 아래 FSynapse... 타입은 자동 검사 매크로가 만드는 일반 C++ 검사 클래스이며 UObject/Actor가 아니다.
// WITH_DEV_AUTOMATION_TESTS/WITH_EDITOR 조건은 검사 코드가 포함되는 빌드를 제한한다. 게임 기능의 매 프레임 경로가
// 아니다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "Enemy/Demogorgon/Portal/SynapseBurrowPortal.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "UObject/Script.h"

// ==================================================
// Automation Registration
// 엔진 자동 검사 시스템에 이름과 실행 환경 플래그를 등록한다.
// ==================================================
// |는 이 위치에서 비트 OR: 두 실행 플래그를 결합한다. 포인터/참조 연산이 아니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseDemogorgonVisualPoolTest, "Synapse.Boss.Demogorgon.VisualPool",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// 역할: 위에 등록한 시험 조건을 구성하고 실제 결과를 TestTrue/TestEqual 등에 기록한다.
// 호출 주체: Unreal Automation Framework. 호출 시점은 이 검사를 실행할 때이며 BeginPlay 훅이 아니다.
// 입력: Parameters는 FString의 읽기 전용 참조다. 문자열 전체 복사를 피하고 호출자의 값을 변경하지 않는다.
// 출력: RunTest의 bool 외에도 각 Test* 호출에 기록된 오류가 최종 성공 판정에 반영된다.
// 주의: 검사 소스에 기대값이 적혀 있다는 사실만으로 이번 실행이 성공했다는 뜻은 아니다.
bool FSynapseDemogorgonVisualPoolTest::RunTest(const FString& Parameters)
{
	FEditorScriptExecutionGuard ScriptGuard;
	UWorld* World = FAutomationEditorCommonUtils::CreateNewMap();
	UClass* BossClass = LoadClass<ASynapseDemogorgonBoss>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Bosses/Demogorgon/BP_DemogorgonBoss.BP_DemogorgonBoss_C"));
	if (!TestNotNull(TEXT("World"), World) || !TestNotNull(TEXT("Boss asset"), BossClass))
		return false;
	World->SetGameInstance(NewObject<UGameInstance>(World));
	const FURL TestURL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute);
	World->SetGameMode(TestURL);
	auto* Boss = World->SpawnActor<ASynapseDemogorgonBoss>(BossClass);
	if (!TestNotNull(TEXT("Boss"), Boss))
		return false;
	Boss->bAutoEngage = false;
	World->InitializeActorsForPlay(TestURL);
	Boss->DispatchBeginPlay();
	// ==================================================
	// Warmup and Identity Checks
	// 개수뿐 아니라 같은 객체 주소인지 비교해 실제 재사용 여부를 검사한다.
	// ==================================================
	const int32 SpikeCount = Boss->SpikePool.Num();
	const int32 DecalCount = Boss->DecalPool.Num();
	TestTrue(TEXT("Spikes prewarmed"), SpikeCount > 0);
	TestTrue(TEXT("Decals prewarmed"), DecalCount > 0);
	TestEqual(TEXT("Three portals prewarmed"), Boss->PortalPool.Num(), 3);
	if (SpikeCount == 0 || DecalCount == 0 || Boss->PortalPool.Num() != 3)
		return false;
	auto* FirstSpike = Boss->SpikePool[0].Get();
	auto* FirstPortal = Boss->PortalPool[0].Get();
	auto* FirstDecal = Boss->DecalPool[0].Get();
	// 배열은 값 객체지만 요소는 포탈 소유의 기존 컴포넌트 주소다. 배열을 복사해도 컴포넌트를 복제하지 않는다.
	TArray<USkeletalMeshComponent*> OriginalParts;
	FirstPortal->GetComponents(OriginalParts);
	TestTrue(TEXT("Portal meshes loaded"), OriginalParts.Num() > 0);
	for (int32 Cycle = 0; Cycle < 30; ++Cycle)
	{
		Boss->SpawnGroundSpike(FVector(Cycle * 10, 0, 0), 1.f, 0.f);
		TestTrue(TEXT("Spike reused"), Boss->ActiveGroundBurstSpikes[0].Actor.Get() == FirstSpike);
		Boss->TickGroundBurstSpikes(30.f);
		TestTrue(TEXT("Expired spike returned"), FirstSpike->IsHidden());
		TestEqual(TEXT("No spike allocation after warmup"), Boss->SpikePool.Num(), SpikeCount);
		auto* Portal = Boss->SpawnBurrowPortal(FVector(Cycle * 10, 0, 0));
		TestTrue(TEXT("Portal reused"), Portal == FirstPortal);
		Portal->ClosePortal();
		TestFalse(TEXT("Closing portal cannot be acquired"), Portal->IsAvailable());
		Portal->Tick(100.f);
		TestTrue(TEXT("Closed portal returned and idle"),
		         Portal->IsAvailable() && Portal->IsHidden() && !Portal->IsActorTickEnabled());
		TArray<USkeletalMeshComponent*> CurrentParts;
		Portal->GetComponents(CurrentParts);
		TestTrue(TEXT("Skeletal components reused"), CurrentParts == OriginalParts);
		for (auto* Part : CurrentParts)
			TestFalse(TEXT("Pooled skeletal tick disabled"), Part->IsComponentTickEnabled());
		Boss->ShowPooledDecal(World, Boss->GroundBurstMaterial, FVector(100), FVector(Cycle, 0, 0),
		                      FRotator::ZeroRotator, 1.f);
		TestTrue(TEXT("Decal reused"), FirstDecal->IsVisible());
		Boss->SetActorHiddenInGame(true);
		TestFalse(TEXT("Burrow does not hide decal owner"), FirstDecal->GetOwner()->IsHidden());
		Boss->DecalExpiry[0] = World->GetTimeSeconds() + .01;
		World->Tick(LEVELTICK_All, .02f);
		Boss->Tick(.02f);
		TestFalse(TEXT("Expired decal hidden"), FirstDecal->IsVisible());
		Boss->SetActorHiddenInGame(false);
		TestEqual(TEXT("No decal allocation after warmup"), Boss->DecalPool.Num(), DecalCount);
	}
	// 동시 사용량이 준비 수량을 넘으면 사용 중인 외형을 빼앗지 않고 확장한다.
	for (int32 Index = 0; Index < SpikeCount + 1; ++Index)
		Boss->SpawnGroundSpike(FVector(Index * 10, 0, 0), 1.f, 0.f);
	TestEqual(TEXT("Spike overflow grows pool"), Boss->SpikePool.Num(), SpikeCount + 1);
	Boss->ClearGroundBurstSpikes();
	for (int32 Index = 0; Index < 4; ++Index)
		Boss->SpawnBurrowPortal(FVector(Index * 10, 0, 0));
	TestEqual(TEXT("Portal overflow grows pool"), Boss->PortalPool.Num(), 4);
	// ==================================================
	// Owner Teardown
	// 풀 참조 목록을 복사해 두고 보스 종료 뒤 실제 객체들의 종료 상태를 검사한다.
	// ==================================================
	// auto Spikes는 TArray<TObjectPtr<AStaticMeshActor>> 값 복사다. 지역 배열은 UPROPERTY가 아니므로 독립 GC 루트가
	// 되지 않는다.
	auto Spikes = Boss->SpikePool;
	auto Portals = Boss->PortalPool;
	AActor* DecalOwner = Boss->DecalPoolOwner;
	Boss->Destroy();
	for (AStaticMeshActor* Spike : Spikes)
		TestTrue(TEXT("Spike destroyed with boss"), !IsValid(Spike) || Spike->IsActorBeingDestroyed());
	for (ASynapseBurrowPortal* Portal : Portals)
		TestTrue(TEXT("Portal destroyed with boss"), !IsValid(Portal) || Portal->IsActorBeingDestroyed());
	TestTrue(TEXT("Decal owner destroyed with boss"), !IsValid(DecalOwner) || DecalOwner->IsActorBeingDestroyed());
	return true;
}
#endif