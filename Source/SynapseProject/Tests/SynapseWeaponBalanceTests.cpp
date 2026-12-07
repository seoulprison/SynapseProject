// 파일 역할: 무기 행 유효성·커스텀 피해/탄창·재장전·HUD·무효 데이터 기본값 복귀를 검사한다.
// 학습 단위: 무기 행 유효성·커스텀 피해/탄창·재장전·HUD·무효 데이터 기본값 복귀를 검사한다.
// 아래 FSynapse... 타입은 자동 검사 매크로가 만드는 일반 C++ 검사 클래스이며 UObject/Actor가 아니다.
// WITH_DEV_AUTOMATION_TESTS/WITH_EDITOR 조건은 검사 코드가 포함되는 빌드를 제한한다. 게임 기능의 매 프레임 경로가
// 아니다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Player/SynapseProjectCharacter.h"
#include "UI/SynapseHUDWidget.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include <limits>

// ==================================================
// Automation Registration
// 엔진 자동 검사 시스템에 이름과 실행 환경 플래그를 등록한다.
// ==================================================
// |는 이 위치에서 비트 OR: 두 실행 플래그를 결합한다. 포인터/참조 연산이 아니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseWeaponBalanceTest, "Synapse.Player.WeaponBalance",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// 역할: 위에 등록한 시험 조건을 구성하고 실제 결과를 TestTrue/TestEqual 등에 기록한다.
// 호출 주체: Unreal Automation Framework. 호출 시점은 이 검사를 실행할 때이며 BeginPlay 훅이 아니다.
// 입력: Parameters는 FString의 읽기 전용 참조다. 문자열 전체 복사를 피하고 호출자의 값을 변경하지 않는다.
// 출력: RunTest의 bool 외에도 각 Test* 호출에 기록된 오류가 최종 성공 판정에 반영된다.
// 주의: 검사 소스에 기대값이 적혀 있다는 사실만으로 이번 실행이 성공했다는 뜻은 아니다.
bool FSynapseWeaponBalanceTest::RunTest(const FString& Parameters)
{
	// ==================================================
	// Weapon Row Validation
	// 값 구조체의 NaN/무한대/탄창 경계 검사. Error 참조 인자에 실패 설명이 기록된다.
	// ==================================================
	FString Error;
	const FSynapseWeaponBalanceRow Defaults;
	TestTrue(TEXT("Default weapon row is valid"), Defaults.Validate(Error));
	FSynapseWeaponBalanceRow Invalid = Defaults;
	Invalid.FireDamage = std::numeric_limits<float>::quiet_NaN();
	TestFalse(TEXT("NaN damage is rejected"), Invalid.Validate(Error));
	Invalid = Defaults;
	Invalid.FireTraceDistance = std::numeric_limits<float>::infinity();
	TestFalse(TEXT("Infinite trace distance is rejected"), Invalid.Validate(Error));
	Invalid = Defaults;
	Invalid.MagazineCapacity = 0;
	TestFalse(TEXT("Empty magazine capacity is rejected"), Invalid.Validate(Error));

	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	GI->InitializeStandalone();
	UWorld* World = GI->GetWorld();
	ASynapseProjectCharacter* Player = nullptr;
	APlayerController* Controller = nullptr;
	AActor* Target = nullptr;
	// ==================================================
	// Scoped World Teardown
	// 시험 함수의 조기 종료에서도 생성된 액터/월드 정리를 수행한다.
	// ==================================================
	// 지역 raw 포인터는 초기 nullptr로 시작하고 IsValid 확인 뒤 Destroy한다. delete로 UObject 메모리를 직접 해제하지
	// 않는다.
	ON_SCOPE_EXIT
	{
		if (IsValid(Target))
			Target->Destroy();
		if (IsValid(Player))
			Player->Destroy();
		if (IsValid(Controller))
			Controller->Destroy();
		GI->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	};

	const FURL URL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute);
	World->SetGameMode(URL);
	UClass* PlayerClass = LoadClass<ASynapseProjectCharacter>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Characters/HanSora/BP_HanSoraCharacter.BP_HanSoraCharacter_C"));
	if (!TestNotNull(TEXT("Player Blueprint loads"), PlayerClass))
		return false;
	Player = World->SpawnActor<ASynapseProjectCharacter>(PlayerClass);
	Controller = World->SpawnActor<APlayerController>();
	if (!TestNotNull(TEXT("Player spawns"), Player) || !TestNotNull(TEXT("Controller spawns"), Controller))
		return false;
	Controller->SetPlayer(NewObject<ULocalPlayer>(GEngine));

	// ==================================================
	// Custom Data and Gameplay Consumers
	// 시험용 표의 숫자가 시작 탄약·실제 총격 피해·재장전·HUD까지 전달되는지 검사한다.
	// ==================================================
	// Table은 NewObject가 만든 UObject 포인터, Custom은 일반 구조체 값이다. AddRow는 행 데이터를 표로 복사한다.
	// NewObject의 Outer는 Player지만 Outer 하나만으로 객체의 GC 생존이 보장되는 것은 아니다. Player의 반영된 표 참조도
	// 함께 읽는다.
	UDataTable* Table = NewObject<UDataTable>(Player);
	Table->RowStruct = FSynapseWeaponBalanceRow::StaticStruct();
	FSynapseWeaponBalanceRow Custom;
	Custom.FireDamage = 9.f;
	Custom.FireTraceDistance = 1400.f;
	Custom.MagazineCapacity = 3;
	Table->AddRow(TEXT("Custom"), Custom);
	FSynapseWeaponBalanceRow TableDefault = Custom;
	TableDefault.FireDamage = 17.f;
	TableDefault.MagazineCapacity = 8;
	Table->AddRow(TEXT("Pistol"), TableDefault);
	Player->DefaultWeaponBalanceTable = Table;
	Player->WeaponBalanceProfile.DataTable = Table;
	Player->WeaponBalanceProfile.RowName = TEXT("Custom");
	Player->PistolRange = 1234.f;
	Player->PistolFireInterval = 0.45f;
	Player->PistolShotTailSound = nullptr;
	World->InitializeActorsForPlay(URL);
	Controller->Possess(Player);
	Player->DispatchBeginPlay();
	Player->bHasGunEquipped = true;
	Player->bIsEquipping = false;
	Player->bIsAiming = true;
	Player->bFocusHeld = false;
	TestEqual(TEXT("BeginPlay uses table damage"), Player->WeaponBalance.FireDamage, Custom.FireDamage);
	TestEqual(TEXT("BeginPlay uses table aiming trace"), Player->WeaponBalance.FireTraceDistance,
	          Custom.FireTraceDistance);
	TestEqual(TEXT("BeginPlay fills custom magazine"), Player->GetPistolAmmo(), Custom.MagazineCapacity);
	TestEqual(TEXT("Existing muzzle range override survives"), Player->PistolRange, 1234.f);
	TestEqual(TEXT("Existing fire interval override survives"), Player->PistolFireInterval, 0.45f);
	Player->ReloadPistol();
	TestFalse(TEXT("Full custom magazine cannot reload"), Player->bIsReloading);

	// ViewLocation/ViewRotation은 지역 값 객체다. GetPlayerViewPoint가 비const 참조 출력 인자로 원본들을 채운다.
	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	Target = World->SpawnActor<AActor>();
	UBoxComponent* TargetCollision = NewObject<UBoxComponent>(Target);
	Target->SetRootComponent(TargetCollision);
	Target->AddInstanceComponent(TargetCollision);
	TargetCollision->SetBoxExtent(FVector(200.f));
	TargetCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TargetCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	TargetCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	TargetCollision->RegisterComponent();
	Target->SetActorLocation(ViewLocation + ViewRotation.Vector() * 600.f);
	USynapseHealthComponent* TargetHealth = NewObject<USynapseHealthComponent>(Target);
	Target->AddInstanceComponent(TargetHealth);
	TargetHealth->RegisterComponent();
	Target->DispatchBeginPlay();
	const float HealthBeforeShot = TargetHealth->GetCurrentHealth();
	Player->Fire();
	TestEqual(TEXT("Actual shot consumes one custom round"), Player->PistolAmmo, 2);
	TestEqual(TEXT("Actual shot applies table damage"), HealthBeforeShot - TargetHealth->GetCurrentHealth(),
	          Custom.FireDamage);
	for (int32 Shot = 1; Shot < Custom.MagazineCapacity; ++Shot)
	{
		Player->NextPistolFireTime = 0.0;
		Player->Fire();
	}
	TestEqual(TEXT("Custom number of shots empties magazine"), Player->PistolAmmo, 0);
	Player->NextPistolFireTime = 0.0;
	Player->Tick(0.01f);
	TestTrue(TEXT("Empty custom magazine starts auto reload"), Player->bIsReloading);
	for (int32 Frame = 0; Frame < 30; ++Frame)
	{
		Player->GetMesh()->TickAnimation(0.1f, false);
		Player->GetMesh()->RefreshBoneTransforms();
	}
	TestFalse(TEXT("Actual reload animation completes"), Player->bIsReloading);
	TestEqual(TEXT("Completed reload fills custom capacity"), Player->PistolAmmo, Custom.MagazineCapacity);

	Player->WeaponBalanceProfile = FDataTableRowHandle();
	Player->InitializeWeaponBalance();
	TestEqual(TEXT("No explicit profile loads the default soft table Pistol row"), Player->WeaponBalance.FireDamage,
	          TableDefault.FireDamage);
	TestEqual(TEXT("Default table supports capacity greater than six"), Player->GetPistolMagazineCapacity(),
	          TableDefault.MagazineCapacity);
	USynapseHUDWidget* HUD = CreateWidget<USynapseHUDWidget>(Controller, USynapseHUDWidget::StaticClass());
	if (!TestNotNull(TEXT("HUD widget creates"), HUD))
		return false;
	HUD->NativeTick(FGeometry(), 0.01f);
	TestEqual(TEXT("HUD shows all eight rounds"), HUD->DisplayedAmmo, TableDefault.MagazineCapacity);
	TestEqual(TEXT("HUD shows table magazine capacity"), HUD->DisplayedMagazineCapacity, TableDefault.MagazineCapacity);

	// ==================================================
	// Invalid Data Fallback
	// 무효 행·누락 행·잘못된 RowStruct·표 없음에서 숫자 일부가 섞이지 않고 기본 프로필로 복귀하는지 검사한다.
	// ==================================================
	Invalid = Custom;
	Invalid.FireDamage = 77.f;
	Invalid.FireTraceDistance = 55.f;
	Invalid.MagazineCapacity = 0;
	Table->AddRow(TEXT("Invalid"), Invalid);
	Player->WeaponBalanceProfile.DataTable = Table;
	Player->WeaponBalanceProfile.RowName = TEXT("Invalid");
	AddExpectedMessage(TEXT("weapon profile 'Invalid' ignored"), EAutomationExpectedMessageFlags::Contains, 1);
	Player->InitializeWeaponBalance();
	TestEqual(TEXT("Invalid row restores default damage atomically"), Player->WeaponBalance.FireDamage,
	          Defaults.FireDamage);
	TestEqual(TEXT("Invalid row restores default trace atomically"), Player->WeaponBalance.FireTraceDistance,
	          Defaults.FireTraceDistance);
	TestEqual(TEXT("Invalid row restores default magazine"), Player->PistolAmmo, Defaults.MagazineCapacity);
	HUD->NativeTick(FGeometry(), 0.01f);
	TestEqual(TEXT("HUD updates after invalid profile fallback"), HUD->DisplayedMagazineCapacity,
	          Defaults.MagazineCapacity);
	Player->WeaponBalanceProfile.RowName = TEXT("Missing");
	AddExpectedMessage(TEXT("weapon profile 'Missing' ignored"), EAutomationExpectedMessageFlags::Contains, 1);
	Player->InitializeWeaponBalance();
	TestEqual(TEXT("Missing row falls back to default magazine"), Player->PistolAmmo, Defaults.MagazineCapacity);
	UDataTable* WrongTypeTable = NewObject<UDataTable>(Player);
	WrongTypeTable->RowStruct = FTableRowBase::StaticStruct();
	Player->WeaponBalanceProfile.DataTable = WrongTypeTable;
	Player->WeaponBalanceProfile.RowName = TEXT("Pistol");
	AddExpectedMessage(TEXT("weapon profile 'Pistol' ignored"), EAutomationExpectedMessageFlags::Contains, 1);
	Player->InitializeWeaponBalance();
	TestEqual(TEXT("Wrong row struct safely falls back"), Player->PistolAmmo, Defaults.MagazineCapacity);
	Player->WeaponBalanceProfile = FDataTableRowHandle();
	Player->DefaultWeaponBalanceTable.Reset();
	Player->InitializeWeaponBalance();
	TestEqual(TEXT("No tables keeps original pistol capacity"), Player->PistolAmmo, Defaults.MagazineCapacity);
	return true;
}
#endif