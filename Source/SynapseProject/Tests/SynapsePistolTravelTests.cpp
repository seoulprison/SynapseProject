// 파일 역할: 사격 후 탄약/빈 탄창/획득 대기 메시와 빙의 순서별 권총 복원을 회귀 검사한다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Player/SynapseProjectCharacter.h"
#include "Player/SynapsePlayerInventorySubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapsePistolTravelTest, "Synapse.Player.PistolTravel",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSynapsePistolTravelTest::RunTest(const FString& Parameters)
{
	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	GI->InitializeStandalone();
	UWorld* World = GI->GetWorld();
	const FURL URL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute);
	World->SetGameMode(URL);
	UClass* CharacterClass = LoadClass<ASynapseProjectCharacter>(
		nullptr, TEXT("/Game/_Assets/Synapse/Characters/HanSora/BP_HanSoraCharacter.BP_HanSoraCharacter_C"));
	ASynapseProjectCharacter* First = World->SpawnActor<ASynapseProjectCharacter>(CharacterClass);
	APlayerController* PC = World->SpawnActor<APlayerController>();
	PC->SetPlayer(NewObject<ULocalPlayer>(GEngine));
	World->InitializeActorsForPlay(URL);
	PC->Possess(First);
	First->DispatchBeginPlay();
	USynapsePlayerInventorySubsystem* Inventory = GI->GetSubsystem<USynapsePlayerInventorySubsystem>();
	TestFalse(TEXT("New session is unarmed"), First->HasGunEquipped());
	UStaticMesh* Gun = First->EquippedGunMesh->GetStaticMesh();
	First->EquipPistolMontage = nullptr;
	TestTrue(TEXT("Acquire authored pistol"), First->EquipGun(Gun));
	First->bIsAiming = true;
	for (int32 Shot = 0; Shot < 3; ++Shot)
	{
		// 간격 대기만 생략한다. 실제 Fire의 총구/피해/탄약 처리를 실행한다.
		First->NextPistolFireTime = 0;
		First->Fire();
	}
	TestEqual(TEXT("Three actual shots leave three rounds"), First->GetPistolAmmo(), 3);
	PC->UnPossess();
	TestTrue(TEXT("Session holds asset, not old actor"), Inventory->GetPistolMesh() == Gun);
	TestEqual(TEXT("Unpossess records remaining ammo"), Inventory->GetPistolAmmo(), 3);
	First->Destroy();

	ASynapseProjectCharacter* Second = World->SpawnActor<ASynapseProjectCharacter>(CharacterClass);
	PC->Possess(Second);
	Second->DispatchBeginPlay();
	TestTrue(TEXT("Possess before BeginPlay restores gun"), Second->HasGunEquipped());
	TestEqual(TEXT("BeginPlay does not refill saved magazine"), Second->GetPistolAmmo(), 3);
	TestTrue(TEXT("Restored gun is visible"), Second->EquippedGunMesh->IsVisible() &&
	                                          !Second->EquippedGunMesh->bHiddenInGame);
	TestFalse(TEXT("Restore does not replay equip montage"), Second->bIsEquipping);
	Second->bIsAiming = true;
	for (int32 Shot = 0; Shot < 3; ++Shot)
	{
		Second->NextPistolFireTime = 0;
		Second->Fire();
	}
	Second->CancelReload();
	TestEqual(TEXT("Remaining shots empty the magazine"), Second->GetPistolAmmo(), 0);
	PC->UnPossess();
	Second->Destroy();

	ASynapseProjectCharacter* Third = World->SpawnActor<ASynapseProjectCharacter>(CharacterClass);
	Third->DispatchBeginPlay();
	TestFalse(TEXT("Uncontrolled cinematic actor stays unarmed"), Third->HasGunEquipped());
	PC->Possess(Third);
	TestTrue(TEXT("Possess after BeginPlay restores gun"), Third->HasGunEquipped());
	TestEqual(TEXT("Empty magazine stays empty"), Third->GetPistolAmmo(), 0);
	Third->UnequipGun();
	// 획득 아이템이 소비됐지만 AttachWeapon 알림 전인 런타임 상태를 구성한다.
	Third->PendingGunMesh = Gun;
	Third->bIsEquipping = true;
	PC->UnPossess();
	TestTrue(TEXT("Pending acquisition survives handoff"), Inventory->GetPistolMesh() == Gun);
	Third->Destroy();
	Inventory->ResetForNewGame();
	ASynapseProjectCharacter* NewGame = World->SpawnActor<ASynapseProjectCharacter>(CharacterClass);
	PC->Possess(NewGame);
	NewGame->DispatchBeginPlay();
	TestFalse(TEXT("New game does not inherit pistol"), NewGame->HasGunEquipped());
	NewGame->Destroy();
	PC->Destroy();
	GI->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}
#endif