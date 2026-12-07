// 학습 단위: 이전 수평 돌진 전투 검사와 저장된 보스 BP의 기본 메시 참조 검사를 등록한다.
// 아래 FSynapse... 타입은 자동 검사 매크로가 만드는 일반 C++ 검사 클래스이며 UObject/Actor가 아니다.
// WITH_DEV_AUTOMATION_TESTS/WITH_EDITOR 조건은 검사 코드가 포함되는 빌드를 제한한다. 게임 기능의 매 프레임 경로가
// 아니다. 파일 역할: 보스 전투와 저장 에셋을 검사하는 개발용 자동 테스트. 전투 테스트는 이전 수평 돌진 기반이며 도약
// 물리 검증을 위한 후속 수정이 필요하다.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimSequence.h"
#include "UObject/UnrealType.h"

// ==================================================
// Automation Registration
// 엔진 자동 검사 시스템에 이름과 실행 환경 플래그를 등록한다.
// ==================================================
// |는 이 위치에서 비트 OR: 두 실행 플래그를 결합한다. 포인터/참조 연산이 아니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseDemogorgonCombatTest, "Synapse.Boss.Demogorgon.Combat",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// 기능: 전투 자동 검사: 시험 월드와 바닥·대상을 만들고 피해·회피·벽 차단·사망을 확인한다. 현재 직접 Tick을 호출하는
// 수평 돌진 기준이므로 실제 도약/착지 검증으로의 개편이 필요하다. 역할: 위에 등록한 시험 조건을 구성하고 실제 결과를
// TestTrue/TestEqual 등에 기록한다. 호출 주체: Unreal Automation Framework. 호출 시점은 이 검사를 실행할 때이며
// BeginPlay 훅이 아니다. 입력: Parameters는 FString의 읽기 전용 참조다. 문자열 전체 복사를 피하고 호출자의 값을
// 변경하지 않는다. 출력: RunTest의 bool 외에도 각 Test* 호출에 기록된 오류가 최종 성공 판정에 반영된다. 주의: 검사
// 소스에 기대값이 적혀 있다는 사실만으로 이번 실행이 성공했다는 뜻은 아니다.
bool FSynapseDemogorgonCombatTest::RunTest(const FString& Parameters)
{
	// ==================================================
	// Legacy Combat Test World
	// 이전 수평 돌진을 전제로 직접 Tick을 호출한다. 현재 도약의 전체 동작 근거로 사용하지 않는다.
	// ==================================================
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	World->SetGameInstance(NewObject<UGameInstance>(World));
	World->SetGameMode(FURL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute));
	AActor* Floor = World->SpawnActor<AActor>();
	UBoxComponent* Ground = NewObject<UBoxComponent>(Floor);
	Floor->SetRootComponent(Ground);
	Ground->SetBoxExtent(FVector(5000, 5000, 20));
	Ground->SetCollisionProfileName(TEXT("BlockAll"));
	Ground->RegisterComponent();
	Floor->SetActorLocation(FVector(0, 0, -20));

	auto* Boss = World->SpawnActor<ASynapseDemogorgonBoss>(FVector(0, 0, 142), FRotator::ZeroRotator);
	auto* Target = World->SpawnActor<ACharacter>(FVector(900, 0, 142), FRotator::ZeroRotator);
	auto* TargetHealth = NewObject<USynapseHealthComponent>(Target);
	Target->AddInstanceComponent(TargetHealth);
	TargetHealth->RegisterComponent();
	Target->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	World->InitializeActorsForPlay(
	    FURL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute));
	Boss->DispatchBeginPlay();
	Target->DispatchBeginPlay();
	UAnimSequence* HitClip = LoadObject<UAnimSequence>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Bosses/Demogorgon/demogorgon_with_dbd_animations/SkeletalMeshes/"
	                  "demogorgon_with_dbd_animationsDemo_QK_Pounce_Hit.demogorgon_with_dbd_animationsDemo_"
	                  "QK_Pounce_Hit"));
	if (!TestNotNull(TEXT("Hit animation exists"), HitClip))
	{
		World->DestroyWorld(false);
		return false;
	}
	FindFProperty<FObjectPropertyBase>(Boss->GetClass(), TEXT("ChargeHitAnimation"))
	    ->SetObjectPropertyValue_InContainer(Boss, HitClip);
	Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	TestTrue(TEXT("Start encounter"), Boss->StartEncounter(Target));
	Boss->Tick(.01f);
	TestTrue(TEXT("Readable windup before rush"), Boss->GetBossState() == ESynapseDemogorgonState::Windup);
	Boss->Tick(1.f);
	TestTrue(TEXT("Rush starts"), Boss->GetBossState() == ESynapseDemogorgonState::Charging);
	UGameplayStatics::ApplyDamage(Boss, 25, nullptr, Target, nullptr);
	TestEqual(TEXT("Gun damage reaches shared health"), Boss->GetHealthComponent()->GetCurrentHealth(), 75.f);
	TestTrue(TEXT("One bullet does not cancel rush"), Boss->GetBossState() == ESynapseDemogorgonState::Charging);
	Boss->Tick(.6f);
	TestEqual(TEXT("Swept rush hits even at low frame rate"), TargetHealth->GetCurrentHealth(), 70.f);
	TestTrue(TEXT("Hit opens recovery window"), Boss->GetBossState() == ESynapseDemogorgonState::Recovering);
	Boss->Tick(.1f);
	TestEqual(TEXT("No repeated rush damage"), TargetHealth->GetCurrentHealth(), 70.f);

	// 두 번째 전투: 돌진 방향 확정 후 옆으로 피한다. 이후 별도 상황에서 돌진 중 사망도 검사한다.
	Boss->StopEncounter();
	Boss->SetActorLocation(FVector(0, 0, 142));
	Target->SetActorLocation(FVector(900, 0, 142));
	Boss->StartEncounter(Target);
	Boss->Tick(5.f);
	Boss->Tick(1.f);
	Target->SetActorLocation(FVector(900, 500, 142));
	Boss->Tick(.3f);
	TestTrue(TEXT("Charge cannot home after target sidesteps"), FMath::Abs(Boss->GetActorLocation().Y) < 1.f);
	TestEqual(TEXT("Sidestep avoids damage"), TargetHealth->GetCurrentHealth(), 70.f);
	Boss->Tick(.6f);
	TestTrue(TEXT("A missed rush also recovers"), Boss->GetBossState() == ESynapseDemogorgonState::Recovering);

	Boss->StopEncounter();
	Boss->SetActorLocation(FVector(0, 0, 142));
	Target->SetActorLocation(FVector(900, 0, 142));
	Boss->StartEncounter(Target);
	Boss->Tick(5.f);
	Boss->Tick(1.f);
	AActor* Wall = World->SpawnActor<AActor>();
	UBoxComponent* Barrier = NewObject<UBoxComponent>(Wall);
	Wall->SetRootComponent(Barrier);
	Barrier->SetBoxExtent(FVector(20, 300, 300));
	Barrier->SetCollisionProfileName(TEXT("BlockAll"));
	Barrier->RegisterComponent();
	Wall->SetActorLocation(FVector(500, 0, 300));
	Boss->Tick(.6f);
	TestTrue(TEXT("Wall stops swept charge"),
	         Boss->GetActorLocation().X < 500 && Boss->GetBossState() == ESynapseDemogorgonState::Recovering);
	TestEqual(TEXT("Wall protects target"), TargetHealth->GetCurrentHealth(), 70.f);
	Wall->SetActorEnableCollision(false);
	// 한소라의 실제 캡슐은 Pawn 충돌을 무시한다. 겹침 응답 설정도 함께 검사한다.
	for (ECollisionResponse Response : {ECR_Ignore, ECR_Overlap})
	{
		TargetHealth->Heal(100.f);
		Target->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, Response);
		Boss->StopEncounter();
		Boss->SetActorLocation(FVector(0, 0, 142));
		Target->SetActorLocation(FVector(900, 0, 142));
		Boss->StartEncounter(Target);
		Boss->Tick(5.f);
		Boss->Tick(1.f);
		Boss->Tick(.6f);
		TestEqual(TEXT("Capsule hit despite Ignore/Overlap Pawn response"), TargetHealth->GetCurrentHealth(), 70.f);
		TestTrue(TEXT("Capsule hit selects Hit animation"),
		         FindFProperty<FObjectPropertyBase>(Boss->GetClass(), TEXT("CurrentAnimation"))
		                 ->GetObjectPropertyValue_InContainer(Boss) == HitClip);
		Boss->Tick(.01f);
		TestEqual(TEXT("No duplicate damage from sweep and events"), TargetHealth->GetCurrentHealth(), 70.f);
		Boss->StopEncounter();
		Boss->SetActorLocation(FVector(0, 0, 142));
		Boss->StartEncounter(Target);
		Boss->Tick(5.f);
		Boss->Tick(1.f);
		Wall->SetActorEnableCollision(true);
		Boss->Tick(.6f);
		TestEqual(TEXT("Wall protects even Ignore/Overlap target"), TargetHealth->GetCurrentHealth(), 70.f);
		Wall->SetActorEnableCollision(false);
	}
	// 플레이어가 돌진 중인 보스에 닿는 경우를 검사한다. 치명타여도 명중 반응이 유지되어야 한다.
	TargetHealth->ApplyDamage(60.f);
	Boss->StopEncounter();
	Boss->SetActorLocation(FVector(0, 0, 142));
	Target->SetActorLocation(FVector(900, 0, 142));
	Boss->StartEncounter(Target);
	Boss->Tick(5.f);
	Boss->Tick(1.f);
	Boss->GetCapsuleComponent()->OnComponentHit.Broadcast(
	    Boss->GetCapsuleComponent(), Target, Target->GetCapsuleComponent(), FVector::ZeroVector, FHitResult());
	TestEqual(TEXT("Player-initiated capsule contact damages"), TargetHealth->GetCurrentHealth(), 0.f);
	Boss->Tick(.01f);
	TestTrue(TEXT("Lethal hit keeps recovery animation"), Boss->GetBossState() == ESynapseDemogorgonState::Recovering);
	Target->SetActorEnableCollision(false);
	// 보스 사망 시 공격 중단 검사에는 새로 만든 살아 있는 대상을 사용한다.
	Target = World->SpawnActor<ACharacter>(FVector(900, 0, 142), FRotator::ZeroRotator);
	TargetHealth = NewObject<USynapseHealthComponent>(Target);
	Target->AddInstanceComponent(TargetHealth);
	TargetHealth->RegisterComponent();
	Target->DispatchBeginPlay();
	Boss->StopEncounter();
	Boss->SetActorLocation(FVector(0, 0, 142));
	Boss->StartEncounter(Target);
	Boss->Tick(5.f);
	Boss->Tick(1.f);
	UGameplayStatics::ApplyDamage(Boss, 1000, nullptr, Target, nullptr);
	const FVector DeathLocation = Boss->GetActorLocation();
	Boss->Tick(1.f);
	TestTrue(TEXT("Death stops charge"),
	         Boss->GetBossState() == ESynapseDemogorgonState::Dead && Boss->GetActorLocation().Equals(DeathLocation));
	TestFalse(TEXT("Dead boss cannot restart"), Boss->StartEncounter(Target));
	World->DestroyWorld(false);
	return true;
}

// ==================================================
// Saved Asset References
// 로드한 BP 클래스의 CDO와 메시 참조를 검사한다. 실제 보스 전투 인스턴스를 플레이하는 검사가 아니다.
// ==================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseDemogorgonAssetTest, "Synapse.Boss.Demogorgon.Asset",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// 기능: 에셋 자동 검사: 저장된 보스 블루프린트가 로드되는지, 네 신체 메시가 유지되는지 확인한다. 화면에서의 모션 품질을
// 검사하는 테스트는 아니다. 역할: 위에 등록한 시험 조건을 구성하고 실제 결과를 TestTrue/TestEqual 등에 기록한다. 호출
// 주체: Unreal Automation Framework. 호출 시점은 이 검사를 실행할 때이며 BeginPlay 훅이 아니다. 입력: Parameters는
// FString의 읽기 전용 참조다. 문자열 전체 복사를 피하고 호출자의 값을 변경하지 않는다. 출력: RunTest의 bool 외에도 각
// Test* 호출에 기록된 오류가 최종 성공 판정에 반영된다. 주의: 검사 소스에 기대값이 적혀 있다는 사실만으로 이번 실행이
// 성공했다는 뜻은 아니다.
bool FSynapseDemogorgonAssetTest::RunTest(const FString& Parameters)
{
	UClass* BossClass = LoadClass<ASynapseDemogorgonBoss>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Bosses/Demogorgon/BP_DemogorgonBoss.BP_DemogorgonBoss_C"));
	if (!TestNotNull(TEXT("Saved boss Blueprint reloads"), BossClass))
	{
		return false;
	}
	// GetDefaultObject 결과는 클래스 기본 객체(CDO)의 const 포인터다. 여기서 새 플레이 액터를 생성하지 않는다.
	const auto* Defaults = BossClass->GetDefaultObject<ASynapseDemogorgonBoss>();
	TestNotNull(TEXT("Body mesh persisted"), Defaults->GetMesh()->GetSkeletalMeshAsset());
	// Parts는 작은 배열 최적화가 있는 값 컨테이너이며 요소는 기존 컴포넌트 포인터다. GetComponents가 출력 배열을
	// 채운다.
	TInlineComponentArray<USkeletalMeshComponent*> Parts;
	Defaults->GetComponents(Parts);
	TestEqual(TEXT("Four imported mesh parts"), Parts.Num(), 4);
	for (auto* Part : Parts)
	{
		TestNotNull(*FString::Printf(TEXT("%s mesh persisted"), *Part->GetName()), Part->GetSkeletalMeshAsset());
	}
	return true;
}
#endif