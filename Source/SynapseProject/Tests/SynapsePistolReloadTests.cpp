// 파일 역할: 실제 발사/몽타주 완료로 재장전과 이동 보행 상태 제한을 검사한다.
// 학습 단위: 실제 발사/몽타주 완료로 재장전과 이동 보행 상태 제한을 검사한다.
// 아래 FSynapse... 타입은 자동 검사 매크로가 만드는 일반 C++ 검사 클래스이며 UObject/Actor가 아니다.
// WITH_DEV_AUTOMATION_TESTS/WITH_EDITOR 조건은 검사 코드가 포함되는 빌드를 제한한다. 게임 기능의 매 프레임 경로가
// 아니다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Player/SynapseProjectCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/UnrealType.h"

// ==================================================
// Automation Registration
// 엔진 자동 검사 시스템에 이름과 실행 환경 플래그를 등록한다.
// ==================================================
// |는 이 위치에서 비트 OR: 두 실행 플래그를 결합한다. 포인터/참조 연산이 아니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapsePistolReloadTest, "Synapse.Player.PistolReload",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// 역할: 위에 등록한 시험 조건을 구성하고 실제 결과를 TestTrue/TestEqual 등에 기록한다.
// 호출 주체: Unreal Automation Framework. 호출 시점은 이 검사를 실행할 때이며 BeginPlay 훅이 아니다.
// 입력: Parameters는 FString의 읽기 전용 참조다. 문자열 전체 복사를 피하고 호출자의 값을 변경하지 않는다.
// 출력: RunTest의 bool 외에도 각 Test* 호출에 기록된 오류가 최종 성공 판정에 반영된다.
// 주의: 검사 소스에 기대값이 적혀 있다는 사실만으로 이번 실행이 성공했다는 뜻은 아니다.
bool FSynapsePistolReloadTest::RunTest(const FString& Parameters)
{
	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	GI->InitializeStandalone();
	UWorld* World = GI->GetWorld();
	const FURL URL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute);
	World->SetGameMode(URL);
	UClass* Class = LoadClass<ASynapseProjectCharacter>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Characters/HanSora/BP_HanSoraCharacter.BP_HanSoraCharacter_C"));
	ASynapseProjectCharacter* Player = World->SpawnActor<ASynapseProjectCharacter>(Class);
	APlayerController* PC = World->SpawnActor<APlayerController>();
	PC->SetPlayer(NewObject<ULocalPlayer>(GEngine));
	World->InitializeActorsForPlay(URL);
	PC->Possess(Player);
	Player->DispatchBeginPlay();
	Player->bHasGunEquipped = true;
	Player->bIsEquipping = false;
	Player->bIsAiming = true;
	// Exercise the actual Blueprint gait path with sprint/walk requests.
	auto* InputProperty = FindFProperty<FStructProperty>(Class, TEXT("CharacterInputState"));
	// ==================================================
	// Blueprint Input Reflection
	// BP 입력 구조체의 bool 필드를 반영 정보로 찾아 실제 보행 조회 함수를 실행한다.
	// ==================================================
	// void* Input은 구조체 저장소 주소다. 타입 없는 주소이므로 FProperty가 실제 타입/위치를 해석한다. UObject 포인터나
	// 새 객체가 아니다.
	void* Input = InputProperty->ContainerPtrToValuePtr<void>(Player);
	FBoolProperty* Sprint = nullptr;
	FBoolProperty* Walk = nullptr;
	for (TFieldIterator<FBoolProperty> It(InputProperty->Struct); It; ++It)
	{
		if (It->GetName().StartsWith(TEXT("WantsToSprint_")))
			Sprint = *It;
		if (It->GetName().StartsWith(TEXT("WantsToWalk_")))
			Walk = *It;
	}
	if (!TestNotNull(TEXT("Sprint input field"), Sprint) || !TestNotNull(TEXT("Walk input field"), Walk))
		return false;
	// 람다의 지역 struct Args는 값 객체다. &Args는 주소 연산으로 ProcessEvent의 인자 저장소를 넘긴다.
	// Args.ReturnValue는 값 객체의 멤버라 .으로 읽는다. ProcessEvent의 실제 BP 함수 내용은 이 cpp에 없다.
	auto DesiredGait = [&]()
	{
		struct
		{
			uint8 ReturnValue = 255;
		} Args;
		Player->ProcessEvent(Player->FindFunctionChecked(TEXT("GetDesiredGait")), &Args);
		return Args.ReturnValue;
	};
	Player->GetCharacterMovement()->bOrientRotationToMovement = true;
	Sprint->SetPropertyValue_InContainer(Input, true);
	TestEqual(TEXT("Sprint available before reload"), DesiredGait(), uint8(2));
	TestTrue(TEXT("Fire test uses a local player"), PC->IsLocalController());
	TestTrue(TEXT("Test gun has muzzle"), Player->EquippedGunMesh->DoesSocketExist(TEXT("Muzzle")));
	TestEqual(TEXT("Starts with six rounds"), Player->PistolAmmo, 6);
	// ==================================================
	// Firing and Reload Restrictions
	// 기본 6발 전제의 발사 제한/자동 재장전 및 보행 제한을 검사한다. 데이터테이블의 가변 탄창은 WeaponBalanceTests가
	// 별도로 검사한다.
	// ==================================================
	Player->ReloadPistol();
	TestFalse(TEXT("Full magazine cannot reload"), Player->bIsReloading);
	Player->Fire();
	TestEqual(TEXT("Actual fire consumes one round"), Player->PistolAmmo, 5);
	TestTrue(TEXT("Accepted shot shows muzzle flame and light"), Player->PistolMuzzleBurst->IsVisible() &&
	                                                                 Player->PistolMuzzleBurstCross->IsVisible() &&
	                                                                 Player->PistolMuzzleLight->IsVisible());
	TestTrue(TEXT("Flash stays physically 12cm across independent of imported gun scale"),
	         Player->PistolMuzzleBurst->GetComponentScale().Equals(FVector(0.12f), 0.001f));
	TestTrue(TEXT("Flame sits 3cm in front of actual Muzzle socket"),
	         FMath::IsNearlyEqual(FVector::Distance(Player->PistolMuzzleBurst->GetComponentLocation(),
	                                                Player->EquippedGunMesh->GetSocketLocation(TEXT("Muzzle"))),
	                              3.0, 0.01));
	const double FirstFlashEnds = Player->PistolMuzzleFlashUntil;
	Player->Fire();
	TestEqual(TEXT("Rapid click cannot consume a round"), Player->PistolAmmo, 5);
	TestEqual(TEXT("Rejected click cannot prolong the muzzle flash"), Player->PistolMuzzleFlashUntil, FirstFlashEnds);
	World->Tick(LEVELTICK_TimeOnly, 0.08f);
	Player->Tick(0.f);
	TestFalse(TEXT("Normal tick clears the brief flash and light"), Player->PistolMuzzleBurst->IsVisible() ||
	                                                                    Player->PistolMuzzleBurstCross->IsVisible() ||
	                                                                    Player->PistolMuzzleLight->IsVisible());
	Player->Fire();
	TestFalse(TEXT("Cooldown click cannot relight expired muzzle flash"), Player->PistolMuzzleBurst->IsVisible());
	for (int32 I = 0; I < 5; ++I)
	{
		Player->NextPistolFireTime = 0;
		Player->Fire();
	}
	TestEqual(TEXT("Six shots empty magazine"), Player->PistolAmmo, 0);
	TestTrue(TEXT("Last shot schedules auto reload"), Player->bAutoReloadPending);
	Player->NextPistolFireTime = 0;
	Player->Tick(0.01f);
	TestTrue(TEXT("Empty magazine starts auto reload"), Player->bIsReloading);
	TestEqual(TEXT("Reload caps sprint request to Run"), DesiredGait(), uint8(1));
	Sprint->SetPropertyValue_InContainer(Input, false);
	Walk->SetPropertyValue_InContainer(Input, true);
	TestEqual(TEXT("Walk remains Walk during reload"), DesiredGait(), uint8(0));
	Walk->SetPropertyValue_InContainer(Input, false);
	TestEqual(TEXT("Normal Run remains Run during reload"), DesiredGait(), uint8(1));
	Sprint->SetPropertyValue_InContainer(Input, true);
	TestEqual(TEXT("Reload uses the spine-layered slot"), Player->ReloadPistolMontage->SlotAnimTracks[0].SlotName,
	          FName(TEXT("UpperBodyAim")));
	UAnimInstance* Anim = Player->GetMesh()->GetAnimInstance();
	TestTrue(TEXT("Reload montage is playing"), Anim && Anim->Montage_IsPlaying(Player->ReloadPistolMontage));
	Player->Fire();
	TestEqual(TEXT("Reload blocks firing"), Player->PistolAmmo, 0);
	const float Position = Anim->Montage_GetPosition(Player->ReloadPistolMontage);
	Player->ReloadPistol();
	TestEqual(TEXT("Repeated reload cannot restart montage"), Anim->Montage_GetPosition(Player->ReloadPistolMontage),
	          Position);
	// ==================================================
	// Montage Completion and Cancellation
	// 완료 함수를 직접 호출하지 않고 애니메이션 진행으로 완료 Delegate가 실행되는지 검사한다.
	// ==================================================
	// Advance the actual animation and its completion delegate, rather than invoking completion directly.
	for (int32 I = 0; I < 30; ++I)
	{
		Player->GetMesh()->TickAnimation(0.1f, false);
		Player->GetMesh()->RefreshBoneTransforms();
	}
	TestFalse(TEXT("Animation completion ends reload"), Player->bIsReloading);
	TestEqual(TEXT("Completed reload restores six rounds"), Player->PistolAmmo, 6);
	TestEqual(TEXT("Held sprint resumes after reload"), DesiredGait(), uint8(2));
	Player->PistolAmmo = 2;
	Player->ReloadPistol();
	TestTrue(TEXT("Partial magazine supports manual reload"), Player->bIsReloading);
	Player->UnequipGun();
	TestFalse(TEXT("Holstering clears muzzle effects immediately"), Player->PistolMuzzleBurst->IsVisible() ||
	                                                                    Player->PistolMuzzleBurstCross->IsVisible() ||
	                                                                    Player->PistolMuzzleLight->IsVisible());
	TestFalse(TEXT("Unequip cancels reload"), Player->bIsReloading);
	TestEqual(TEXT("Cancel removes sprint restriction"), DesiredGait(), uint8(2));
	TestEqual(TEXT("Cancelled reload does not grant ammunition"), Player->PistolAmmo, 2);
	Player->Destroy();
	PC->Destroy();
	GI->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}
#endif