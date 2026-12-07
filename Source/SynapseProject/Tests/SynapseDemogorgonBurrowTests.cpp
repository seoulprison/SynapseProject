// 파일 역할: 시험 바닥/NavMesh와 StateTree로 땅굴 전환·피해 허용·회복·취소 복구를 검사한다.
// 학습 단위: 시험 바닥/NavMesh와 StateTree로 땅굴 전환·피해 허용·회복·취소 복구를 검사한다.
// 아래 FSynapse... 타입은 자동 검사 매크로가 만드는 일반 C++ 검사 클래스이며 UObject/Actor가 아니다.
// WITH_DEV_AUTOMATION_TESTS/WITH_EDITOR 조건은 검사 코드가 포함되는 빌드를 제한한다. 게임 기능의 매 프레임 경로가
// 아니다. 실제 바닥·NavMesh와 저장된 보스 에셋으로 땅굴 상태 및 복구를 검증한다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "Components/StateTreeComponent.h"
#include "Enemy/Demogorgon/Portal/SynapseBurrowPortal.h"
#include "UObject/Script.h"
#include "NPC/SynapseAnimationAssetTools.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "NavigationData.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimSequence.h"
#include "AssetCompilingManager.h"

// ==================================================
// Automation Registration
// 엔진 자동 검사 시스템에 이름과 실행 환경 플래그를 등록한다.
// ==================================================
// |는 이 위치에서 비트 OR: 두 실행 플래그를 결합한다. 포인터/참조 연산이 아니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseDemogorgonBurrowTest, "Synapse.Boss.Demogorgon.Burrow",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// 역할: 위에 등록한 시험 조건을 구성하고 실제 결과를 TestTrue/TestEqual 등에 기록한다.
// 호출 주체: Unreal Automation Framework. 호출 시점은 이 검사를 실행할 때이며 BeginPlay 훅이 아니다.
// 입력: Parameters는 FString의 읽기 전용 참조다. 문자열 전체 복사를 피하고 호출자의 값을 변경하지 않는다.
// 출력: RunTest의 bool 외에도 각 Test* 호출에 기록된 오류가 최종 성공 판정에 반영된다.
// 주의: 검사 소스에 기대값이 적혀 있다는 사실만으로 이번 실행이 성공했다는 뜻은 아니다.
bool FSynapseDemogorgonBurrowTest::RunTest(const FString& Parameters)
{
	// 에디터 테스트에서 공통 유지 Tick과 실제 StateTree 컴포넌트 Tick을 순서대로 진행한다.
	// TestTrue/TestEqual은 기대한 상태와 실제 결과를 비교해 테스트 보고서에 기록한다.
	// 에디터 월드에서도 UFUNCTION에 연결된 피해·사망 델리게이트를 실행한다.
	FEditorScriptExecutionGuard ScriptGuard;
	UWorld* World = FAutomationEditorCommonUtils::CreateNewMap();
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	// Pawn의 실제 TakeDamage 경로에는 권한 GameMode가 필요하다.
	World->SetGameInstance(NewObject<UGameInstance>(World));
	World->SetGameMode(FURL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute));
	if (!TestNotNull(TEXT("Damage authority GameMode"), World->GetAuthGameMode()))
		return false;
	// 1. 시험용 바닥과 NavMesh를 만들어 실제 지면·목적지 검사를 사용할 수 있게 한다.
	auto* Floor = World->SpawnActor<AStaticMeshActor>();
	Floor->GetStaticMeshComponent()->SetStaticMesh(
	    LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Floor->SetActorScale3D(FVector(100, 100, 1));
	Floor->SetActorLocation(FVector(0, 0, -50));
	Floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
	// *World는 UWorld*가 가리키는 실제 객체를 역참조한다. 이 API의 UWorld& 인자에 넘기며 새 월드를 복사하지 않는다.
	FNavigationSystem::AddNavigationSystemToWorld(*World, FNavigationSystemRunMode::EditorMode);
	auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!TestNotNull(TEXT("Navigation system"), Nav))
	{
		return false;
	}
	// 동기 테스트에서는 에디터의 다음 프레임을 기다리지 않고 에셋 로드 잠금을 해제한다.
	FlushAsyncLoading();
	FAssetCompilingManager::Get().FinishAllCompilation();
	Nav->RemoveNavigationBuildLock(ENavigationBuildLock::AsyncLoadLock,
	                               UNavigationSystemV1::ELockRemovalRebuildAction::NoRebuild);
	USynapseAnimationAssetTools::AddReviewNavBounds(World);
	Nav->Build();
	for (const auto& Data : Nav->NavDataSet)
	{
		if (Data)
		{
			Data->EnsureBuildCompletion();
		}
	}

	// 2. 저장된 보스 BP를 읽는다. 코드뿐 아니라 BP에 연결한 애니메이션도 함께 검증한다.
	UClass* BossClass = LoadClass<ASynapseDemogorgonBoss>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Bosses/Demogorgon/BP_DemogorgonBoss.BP_DemogorgonBoss_C"));
	if (!TestNotNull(TEXT("Boss Blueprint"), BossClass))
	{
		return false;
	}
	auto* Boss = World->SpawnActor<ASynapseDemogorgonBoss>(BossClass, FVector(0, 0, 142), FRotator::ZeroRotator);
	auto* Target = World->SpawnActor<ACharacter>(FVector(2000, 0, 100), FRotator::ZeroRotator);
	auto* Health = NewObject<USynapseHealthComponent>(Target);
	Target->AddInstanceComponent(Health);
	Health->RegisterComponent();
	Target->GetCapsuleComponent()->SetCanEverAffectNavigation(false);
	Target->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Boss->GetCapsuleComponent()->SetCanEverAffectNavigation(false);
	Boss->DispatchBeginPlay();
	Target->DispatchBeginPlay();
	Boss->bAutoEngage = false;
	Boss->BurrowHealFraction = .1f;
	Boss->BurrowUndergroundSeconds = .2f;
	if (!TestNotNull(TEXT("Entry clip assigned"), Boss->BurrowEnterAnimation.Get()) ||
	    !TestNotNull(TEXT("Exit clip assigned"), Boss->BurrowExitAnimation.Get()))
	{
		return false;
	}
	if (!TestTrue(TEXT("StateTree running"), Boss->BossStateTree->IsRunning()))
		return false;
	// ==================================================
	// StateTree Time Advancement
	// 보스의 공통 유지 Tick과 실제 StateTree 컴포넌트 Tick을 같은 시험 시간으로 진행한다.
	// ==================================================
	// [&] 캡처는 시험 스코프의 Boss를 참조한다. 실제 런타임 타이머를 등록하는 문법이 아니다.
	auto Advance = [&](float Dt)
	{
		Boss->Tick(Dt);
		Boss->BossStateTree->TickComponent(Dt, LEVELTICK_All, nullptr);
	};
	const auto Collision = Boss->GetCapsuleComponent()->GetCollisionEnabled();
	const float InitialHealth = Boss->HealthComponent->GetCurrentHealth();
	// 3. 반복되는 준비 과정을 람다로 묶는다. [&]는 바깥의 Boss와 Target 등을 참조한다.
	auto Prepare = [&]()
	{
		Boss->StopEncounter();
		Advance(.001f);
		Boss->SetActorLocation(FVector(0, 0, 142));
		Target->SetActorLocation(FVector(2000, 0, 100));
		Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		Boss->StartEncounter(Target);
		Advance(.001f);
		Boss->BurrowCooldownRemaining = 0.f;
	};
	// 4. 가까운 대상도 거리 유지 없이 진입하며, 쿨다운은 계속 지킨다.
	Prepare();
	Target->SetActorLocation(FVector(200, 0, 100));
	Boss->BurrowCooldownRemaining = 1.f;
	TestFalse(TEXT("Cooldown blocks close-range burrow"), Boss->TryBeginBurrow());
	Boss->BurrowCooldownRemaining = 0.f;
	Advance(.1f);
	if (!TestTrue(TEXT("Automatic entry via real NavMesh"), Boss->State == ESynapseDemogorgonState::BurrowEntering))
	{
		return false;
	}
	const FVector Destination = Boss->SavedBurrowGroundLocation;
	UGameplayStatics::ApplyDamage(Boss, 1.f, nullptr, Target, nullptr);
	TestEqual(TEXT("Early entry vulnerable"), Boss->HealthComponent->GetCurrentHealth(), InitialHealth - 1.f);
	Advance(Boss->BurrowEnterAnimation->GetPlayLength() * .7f);
	UGameplayStatics::ApplyDamage(Boss, 1.f, nullptr, Target, nullptr);
	TestEqual(TEXT("Submerging invulnerable"), Boss->HealthComponent->GetCurrentHealth(), InitialHealth - 1.f);
	Target->SetActorLocation(FVector(2500, 500, 100));
	Advance(Boss->BurrowEnterAnimation->GetPlayLength());
	TestTrue(TEXT("Underground hidden"), Boss->IsHidden());
	TestTrue(TEXT("Warning survives hidden boss"),
	         IsValid(Boss->BurrowWarningActor) && !Boss->BurrowWarningActor->IsHidden());
	Advance(.21f);
	TestTrue(TEXT("Emerging"), Boss->State == ESynapseDemogorgonState::BurrowEmerging);
	TestTrue(TEXT("Stored destination does not home"), FVector::Dist2D(Boss->GetActorLocation(), Destination) < 10.f);
	TestFalse(TEXT("Visible on emergence"), Boss->IsHidden());
	Advance(Boss->BurrowExitAnimation->GetPlayLength() * .5f);
	TestTrue(TEXT("Damage enabled during exit"), Boss->CanBeDamaged());
	TestEqual(TEXT("No healing before emergence completes"), Boss->HealthComponent->GetCurrentHealth(),
	          InitialHealth - 1.f);
	Advance(Boss->BurrowExitAnimation->GetPlayLength() + 2.f);
	TestEqual(TEXT("Healing capped at maximum health"), Boss->HealthComponent->GetCurrentHealth(), InitialHealth);
	TestTrue(TEXT("Returns to stalking"), Boss->State == ESynapseDemogorgonState::Stalking);
	TestEqual(TEXT("Collision restored"), Boss->GetCapsuleComponent()->GetCollisionEnabled(), Collision);
	TestTrue(TEXT("Cooldown set"), Boss->BurrowCooldownRemaining > 0.f);
	TestFalse(TEXT("Saved settings cleared"), Boss->bBurrowSettingsSaved);
	TestFalse(TEXT("Warning removed"), IsValid(Boss->BurrowWarningActor));

	// ==================================================
	// Healing and Cancellation
	// 정상 출현 완료 시 회복과 도중 취소/대상 소실/사망의 복구 차이를 검사한다.
	// ==================================================
	// 잃은 체력 비율이 아니라 최대 체력의 10%를 정확히 한 번 회복한다.
	Prepare();
	Boss->HealthComponent->ApplyDamage(InitialHealth * .5f);
	Advance(.1f);
	Advance(Boss->BurrowEnterAnimation->GetPlayLength() + .1f);
	Target->SetActorLocation(FVector(2500, 500, 100));
	Advance(.21f);
	Advance(Boss->BurrowExitAnimation->GetPlayLength() + 2.f);
	TestTrue(TEXT("Heals ten percent of maximum"),
	         FMath::IsNearlyEqual(Boss->HealthComponent->GetCurrentHealth(), InitialHealth * .6f));
	Advance(.01f);
	TestTrue(TEXT("Healing does not repeat next tick"),
	         FMath::IsNearlyEqual(Boss->HealthComponent->GetCurrentHealth(), InitialHealth * .6f));

	// Pawn 응답을 무시하는 플레이어가 목적지에 남으면 원위치로 복귀한다.
	Prepare();
	Advance(.21f);
	Advance(Boss->BurrowEnterAnimation->GetPlayLength() + .1f);
	Advance(.21f);
	TestTrue(TEXT("Occupied destination falls back to origin"), Boss->GetActorLocation().Size2D() < 20.f);
	Boss->StopEncounter();
	Advance(.001f);
	TestTrue(TEXT("Interrupted emergence restores settings"),
	         !Boss->IsHidden() && Boss->CanBeDamaged() && !Boss->bBurrowSettingsSaved);
	TestTrue(TEXT("Interrupted emergence does not heal"),
	         FMath::IsNearlyEqual(Boss->HealthComponent->GetCurrentHealth(), InitialHealth * .6f));

	// 지하에서 대상이 사라져도 보스와 전조가 남아있지 않는다.
	Prepare();
	Advance(.21f);
	Advance(Boss->BurrowEnterAnimation->GetPlayLength() + .1f);
	Boss->CombatTarget.Reset();
	Advance(.01f);
	TestTrue(TEXT("Target loss cancels underground"),
	         Boss->State == ESynapseDemogorgonState::Idle && !Boss->IsHidden());
	TestTrue(TEXT("Target loss restores collision and damage"),
	         Boss->CanBeDamaged() && Boss->GetCapsuleComponent()->GetCollisionEnabled() == Collision);
	TestTrue(TEXT("Target loss does not heal"),
	         FMath::IsNearlyEqual(Boss->HealthComponent->GetCurrentHealth(), InitialHealth * .6f));

	Prepare();
	Advance(.21f);
	Boss->StopEncounter();
	Advance(.001f);
	TestTrue(TEXT("Entry cancellation resets orientation"), Boss->GetCharacterMovement()->bOrientRotationToMovement);
	Prepare();
	Advance(.21f);
	Advance(Boss->BurrowEnterAnimation->GetPlayLength() + .1f);
	// 강제 처치 경로도 사망 상태를 다시 활성화하지 않아야 한다.
	Boss->HealthComponent->ApplyDamage(100000.f);
	Advance(.001f);
	TestTrue(TEXT("Death remains terminal"), Boss->State == ESynapseDemogorgonState::Dead && !Boss->CanBeDamaged());
	TestFalse(TEXT("Death does not leave hidden body"), Boss->IsHidden());
	TestTrue(TEXT("Death collision remains disabled"),
	         Boss->GetCapsuleComponent()->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
	TestFalse(TEXT("Death removes warning"), IsValid(Boss->BurrowWarningActor));
	Advance(20.f);
	TestEqual(TEXT("Dead boss never heals"), Boss->HealthComponent->GetCurrentHealth(), 0.f);
	Boss->Destroy();
	Target->Destroy();
	return true;
}
#endif