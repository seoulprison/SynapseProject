// 파일 역할: 실제 한소라 Fire와 충돌/체력 이벤트로 근거리·원거리 피해 및 벽 차단을 검사한다.
// 실제 한소라 Fire와 충돌/체력 이벤트로 근거리·원거리 피해 및 벽 차단을 검사한다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Player/SynapseProjectCharacter.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapsePistolDistanceTest, "Synapse.Player.PistolDistance",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSynapsePistolDistanceTest::RunTest(const FString& Parameters)
{
	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	GI->InitializeStandalone();
	UWorld* World = GI->GetWorld();
	ON_SCOPE_EXIT
	{
		GI->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	};
	const FURL URL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute);
	World->SetGameMode(URL);
	UClass* PlayerClass = LoadClass<ASynapseProjectCharacter>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Characters/HanSora/BP_HanSoraCharacter.BP_HanSoraCharacter_C"));
	if (!TestNotNull(TEXT("HanSora Blueprint"), PlayerClass))
		return false;
	ASynapseProjectCharacter* Player = World->SpawnActor<ASynapseProjectCharacter>(PlayerClass);
	APlayerController* PC = World->SpawnActor<APlayerController>();
	ACameraActor* Camera = World->SpawnActor<ACameraActor>();
	if (!Player || !PC || !Camera)
		return false;
	PC->SetPlayer(NewObject<ULocalPlayer>(GEngine));
	World->InitializeActorsForPlay(URL);
	PC->Possess(Player);
	Player->DispatchBeginPlay();
	Player->bHasGunEquipped = true;
	Player->bIsEquipping = false;
	Player->bIsAiming = true;
	Player->PistolShotTailSound = nullptr;
	Player->PistolRange = 1000.f;
	Player->WeaponBalance.FireDamage = 25.f;
	Player->WeaponBalance.FireTraceDistance = 10000.f;
	if (!TestTrue(TEXT("Actual gun has muzzle"),
	              Player->EquippedGunMesh && Player->EquippedGunMesh->DoesSocketExist(TEXT("Muzzle"))))
		return false;
	const FVector Muzzle = Player->EquippedGunMesh->GetSocketLocation(TEXT("Muzzle"));
	Camera->SetActorLocation(Muzzle);
	Camera->SetActorRotation(FRotator::ZeroRotator);
	PC->SetViewTarget(Camera);
	PC->PlayerCameraManager->UpdateCamera(0.f);

	auto MakeBox = [&]()
	{
		AActor* Actor = World->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Actor);
		Actor->SetRootComponent(Box);
		Actor->AddInstanceComponent(Box);
		Box->SetBoxExtent(FVector(5, 40, 40));
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Box->RegisterComponent();
		return Actor;
	};
	AActor* Target = MakeBox();
	USynapseHealthComponent* Health = NewObject<USynapseHealthComponent>(Target);
	Target->AddInstanceComponent(Health);
	Health->RegisterComponent();
	Target->DispatchBeginPlay();
	Target->SetCanBeDamaged(true);
	auto Shoot = [&](float SurfaceDistance)
	{
		Health->ResetForReuse();
		Target->SetActorLocation(Muzzle + FVector(SurfaceDistance + 5.f, 0, 0));
		Player->PistolAmmo = 6;
		Player->NextPistolFireTime = 0;
		Player->bIsReloading = false;
		const float Before = Health->GetCurrentHealth();
		Player->Fire();
		TestEqual(TEXT("Actual distance shot consumes one round"), Player->PistolAmmo, 5);
		return Before - Health->GetCurrentHealth();
	};
	TestEqual(TEXT("5m preserves full damage"), Shoot(500.f), 25.f);
	TestEqual(TEXT("Just below 10m preserves full damage"), Shoot(999.f), 25.f);
	TestEqual(TEXT("Just above 10m hits with half damage"), Shoot(1001.f), 12.5f);
	TestEqual(TEXT("25m beyond old muzzle limit still hits"), Shoot(2500.f), 12.5f);
	TestEqual(TEXT("200m beyond old camera trace still hits"), Shoot(20000.f), 12.5f);

	AActor* Wall = MakeBox();
	Wall->SetActorLocation(Muzzle + FVector(250, 0, 0));
	TestEqual(TEXT("Wall still blocks a distant target"), Shoot(20000.f), 0.f);
	Wall->Destroy();

	// 기존 HumanFight의 3배 피해가 먼저 적용되고 원거리에서 그 절반이 들어가야 한다.
	World->Rename(nullptr, CreatePackage(TEXT("/Temp/SynapsePistolDistance/Lvl_HumanFight")),
	              REN_DontCreateRedirectors);
	Player->WeaponBalanceProfile = FDataTableRowHandle();
	Player->DefaultWeaponBalanceTable.Reset();
	Player->InitializeWeaponBalance();
	TestEqual(TEXT("HumanFight still triples base damage"), Player->WeaponBalance.FireDamage, 75.f);
	TestEqual(TEXT("HumanFight near damage remains 75"), Shoot(500.f), 75.f);
	TestEqual(TEXT("HumanFight distant damage is 37.5"), Shoot(20000.f), 37.5f);
	PC->UnPossess();
	return true;
}
#endif