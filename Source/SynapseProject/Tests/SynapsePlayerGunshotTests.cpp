// 파일 역할: 실제 Fire → 엔진 청각 큐 → 인간 적 조사까지 검사한다. 감지 콜백을 직접 호출하지 않는다.
// 실제 Fire → 엔진 청각 큐 → 인간 적 조사까지 검사한다. 감지 콜백을 직접 호출하지 않는다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Player/SynapseProjectCharacter.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Enemy/Human/SynapseMetaHumanEnemyCharacter.h"
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionSystem.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "UObject/Package.h"
#include "Components/SynapseHealthComponent.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapsePlayerGunshotTest, "Synapse.HumanStealth.PlayerGunshot",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSynapsePlayerGunshotTest::RunTest(const FString& Parameters)
{
	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	GI->InitializeStandalone();
	UWorld* World = GI->GetWorld();
	// 격리된 시험 월드에 맵 이름을 부여해 HumanFight 전투 정책도 검사한다.
	World->Rename(nullptr, CreatePackage(TEXT("/Temp/SynapseGunshot/Lvl_HumanFight")), REN_DontCreateRedirectors);
	ON_SCOPE_EXIT
	{
		GI->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	};
	const FURL URL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute);
	World->SetGameMode(URL);
	World->CreateAISystem();
	UAIPerceptionSystem* System = UAIPerceptionSystem::GetCurrent(World);
	UClass* PlayerClass = LoadClass<ASynapseProjectCharacter>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Characters/HanSora/BP_HanSoraCharacter.BP_HanSoraCharacter_C"));
	if (!TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !TestNotNull(TEXT("Perception system"), System))
		return false;
	ASynapseProjectCharacter* Player = World->SpawnActor<ASynapseProjectCharacter>(PlayerClass);
	APlayerController* PC = World->SpawnActor<APlayerController>();
	APlayerState* PS = World->SpawnActor<APlayerState>();
	ASynapseHumanEnemyCharacter* Guard = World->SpawnActor<ASynapseMetaHumanEnemyCharacter>();
	ASynapseHumanEnemyAIController* AI = World->SpawnActor<ASynapseHumanEnemyAIController>();
	if (!Player || !PC || !PS || !Guard || !AI)
		return false;
	PC->SetPlayer(NewObject<ULocalPlayer>(GEngine));
	PS->SetOwner(PC);
	PS->SetIsABot(false);
	PC->SetPlayerState(PS);
	World->InitializeActorsForPlay(URL);
	PC->Possess(Player);
	Player->DispatchBeginPlay();
	Guard->DispatchBeginPlay();
	AI->Possess(Guard);
	TestEqual(TEXT("HumanFight triples configured player damage"), Player->WeaponBalance.FireDamage, 75.0f);
	UAIPerceptionComponent* Hearing = AI->GetPerceptionComponent();
	// 시각·발소리·이동을 진행하지 않아 청각 자체와 조사 상태 전환만 분리 검사한다.
	Hearing->SetSenseEnabled(UAISense_Sight::StaticClass(), false);
	Player->bHasGunEquipped = true;
	Player->bIsEquipping = false;
	Player->bIsAiming = true;
	Player->PistolShotVolume = 0.f;
	if (!TestTrue(TEXT("Actual weapon has muzzle"),
	              Player->EquippedGunMesh && Player->EquippedGunMesh->DoesSocketExist(TEXT("Muzzle"))))
		return false;
	const FVector Muzzle = Player->EquippedGunMesh->GetSocketLocation(TEXT("Muzzle"));
	Guard->SetActorLocation(Muzzle + FVector(0, 800, 0));
	TArray<ASynapseHumanEnemyAIController*> DistantGuards;
	for (int32 Index = 0; Index < 14; ++Index)
	{
		UClass* GuardClass = Index % 2 == 0 ? ASynapseMetaHumanEnemyCharacter::StaticClass()
		                                    : ASynapseHumanEnemyCharacter::StaticClass();
		ASynapseHumanEnemyCharacter* OtherGuard = World->SpawnActor<ASynapseHumanEnemyCharacter>(GuardClass);
		ASynapseHumanEnemyAIController* OtherAI = World->SpawnActor<ASynapseHumanEnemyAIController>();
		if (!OtherGuard || !OtherAI)
			return false;
		OtherGuard->DispatchBeginPlay();
		OtherGuard->SetActorLocation(Muzzle + FVector(0, 5000 + Index * 1000, 0));
		OtherAI->Possess(OtherGuard);
		OtherAI->GetPerceptionComponent()->SetSenseEnabled(UAISense_Sight::StaticClass(), false);
		DistantGuards.Add(OtherAI);
	}
	TestEqual(TEXT("Fifteen guards include the MetaHuman combat subclass"), DistantGuards.Num() + 1, 15);
	auto FlushHearing = [&]()
	{
		World->TimeSeconds += .05;
		System->Tick(.05f);
		World->TimeSeconds += .001;
		System->Tick(.001f);
	};
	auto HeardPlayer = [&]()
	{
		TArray<AActor*> Actors;
		Hearing->GetCurrentlyPerceivedActors(UAISense_Hearing::StaticClass(), Actors);
		return Actors.Contains(Player);
	};
	Player->Fire();
	FlushHearing();
	TestEqual(TEXT("Real shot consumes ammunition"), Player->PistolAmmo, 5);
	TestTrue(TEXT("Muted playback still generates AI hearing"), HeardPlayer());
	TestTrue(TEXT("Human guard investigates gunshot"), AI->GetHumanAIState() == ESynapseHumanAIState::Investigate);
	TestEqual(TEXT("Actual gunshot starts combat at full suspicion"), AI->GetSuspicionLevel(), 1.0f);
	for (ASynapseHumanEnemyAIController* OtherAI : DistantGuards)
	{
		TestEqual(TEXT("Every distant guard reaches one hundred percent"), OtherAI->GetSuspicionLevel(), 1.0f);
		TestTrue(TEXT("Every distant guard receives the shot position"),
		         OtherAI->GetLastKnownLocation().Equals(Muzzle, .01f));
		TestFalse(TEXT("Global alarm does not grant sight through walls"), OtherAI->HasVisualContact());
	}
	TestFalse(TEXT("Hearing does not grant visual contact"), AI->HasVisualContact());
	TestTrue(TEXT("Clue is muzzle location at shot time"), AI->GetLastKnownLocation().Equals(Muzzle, .01f));
	// 플레이어가 소리 뒤에 이동해도 이미 들은 단서가 따라 움직이면 안 된다.
	Player->SetActorLocation(Player->GetActorLocation() + FVector(500, 0, 0));
	TestTrue(TEXT("Clue does not track hidden player"), AI->GetLastKnownLocation().Equals(Muzzle, .01f));
	auto ExpectSilent = [&](const TCHAR* Label)
	{
		Hearing->ForgetAll();
		Player->Fire();
		FlushHearing();
		TestFalse(Label, HeardPlayer());
	};
	ExpectSilent(TEXT("Fire cooldown does not emit noise"));
	Player->NextPistolFireTime = 0;
	Player->bIsAiming = false;
	ExpectSilent(TEXT("Un-aimed click does not emit noise"));
	Player->bIsAiming = true;
	Player->bIsReloading = true;
	ExpectSilent(TEXT("Reload blocks gunshot noise"));
	Player->bIsReloading = false;
	Player->PistolAmmo = 0;
	ExpectSilent(TEXT("Empty magazine does not emit noise"));
	Player->bIsReloading = false;
	Player->bIsAiming = true;
	Player->PistolAmmo = 6;
	Player->PistolNoiseRange = 0;
	for (ASynapseHumanEnemyAIController* OtherAI : DistantGuards)
		OtherAI->SuspicionLevel = 0.0f;
	ExpectSilent(TEXT("Zero noise range disables event"));
	for (ASynapseHumanEnemyAIController* OtherAI : DistantGuards)
	{
		TestEqual(TEXT("Disabled local hearing range still starts global combat"), OtherAI->GetSuspicionLevel(), 1.0f);
	}
	Player->PistolNoiseRange = 2000;
	Player->NextPistolFireTime = 0;
	Guard->SetActorLocation(Player->GetActorLocation() + FVector(0, 2600, 0));
	ExpectSilent(TEXT("Guard outside hearing range cannot hear"));
	TestEqual(TEXT("Outside hearing range still receives combat alert"), AI->GetSuspicionLevel(), 1.0f);
	TestTrue(TEXT("Outside hearing range gets new shot location"),
	         AI->GetLastKnownLocation().Equals(Player->EquippedGunMesh->GetSocketLocation(TEXT("Muzzle")), .01f));
	for (int32 Step = 0; Step < 250; ++Step)
	{
		World->TimeSeconds += .2f;
		AI->UpdateBehaviour();
		for (ASynapseHumanEnemyAIController* OtherAI : DistantGuards)
			OtherAI->UpdateBehaviour();
	}
	TestEqual(TEXT("Full suspicion does not decay for fifty seconds"), AI->GetSuspicionLevel(), 1.0f);
	TestTrue(TEXT("Search continues beyond original timeout"), AI->GetHumanAIState() == ESynapseHumanAIState::Search);
	for (ASynapseHumanEnemyAIController* OtherAI : DistantGuards)
	{
		TestEqual(TEXT("Every distant guard keeps full suspicion"), OtherAI->GetSuspicionLevel(), 1.0f);
		TestTrue(TEXT("Every distant guard keeps searching"),
		         OtherAI->GetHumanAIState() == ESynapseHumanAIState::Search);
		OtherAI->UnPossess();
	}
	UGameplayStatics::ApplyDamage(Guard, 1000.f, PC, Player, nullptr);
	TestTrue(TEXT("Dead guard stops searching"), AI->GetHumanAIState() == ESynapseHumanAIState::Dead);
	AI->UnPossess();
	PC->UnPossess();
	return true;
}
#endif