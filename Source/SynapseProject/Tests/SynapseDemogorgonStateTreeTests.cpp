// 파일 역할: 저장된 보스 BP와 StateTree 컴포넌트를 진행해 전투 시작·공격 선택·사망 전환을 검사한다.
// 학습 단위: 저장된 보스 BP와 StateTree 컴포넌트를 진행해 전투 시작·공격 선택·사망 전환을 검사한다.
// 아래 FSynapse... 타입은 자동 검사 매크로가 만드는 일반 C++ 검사 클래스이며 UObject/Actor가 아니다.
// WITH_DEV_AUTOMATION_TESTS/WITH_EDITOR 조건은 검사 코드가 포함되는 빌드를 제한한다. 게임 기능의 매 프레임 경로가
// 아니다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "Components/StateTreeComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimSequence.h"
#include "UObject/Script.h"
#include "Misc/ScopeExit.h"
#include "AudioDevice.h"

// ==================================================
// Automation Registration
// 엔진 자동 검사 시스템에 이름과 실행 환경 플래그를 등록한다.
// ==================================================
// |는 이 위치에서 비트 OR: 두 실행 플래그를 결합한다. 포인터/참조 연산이 아니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseDemogorgonStateTreeTest, "Synapse.Boss.Demogorgon.StateTree",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// 역할: 위에 등록한 시험 조건을 구성하고 실제 결과를 TestTrue/TestEqual 등에 기록한다.
// 호출 주체: Unreal Automation Framework. 호출 시점은 이 검사를 실행할 때이며 BeginPlay 훅이 아니다.
// 입력: Parameters는 FString의 읽기 전용 참조다. 문자열 전체 복사를 피하고 호출자의 값을 변경하지 않는다.
// 출력: RunTest의 bool 외에도 각 Test* 호출에 기록된 오류가 최종 성공 판정에 반영된다.
// 주의: 검사 소스에 기대값이 적혀 있다는 사실만으로 이번 실행이 성공했다는 뜻은 아니다.
bool FSynapseDemogorgonStateTreeTest::RunTest(const FString& Parameters)
{
	FEditorScriptExecutionGuard ScriptGuard;
	UWorld* World = FAutomationEditorCommonUtils::CreateNewMap();
	World->SetGameInstance(NewObject<UGameInstance>(World));
	World->SetGameMode(FURL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute));
	AActor* Floor = World->SpawnActor<AActor>();
	auto* Ground = NewObject<UBoxComponent>(Floor);
	Floor->SetRootComponent(Ground);
	Ground->SetBoxExtent(FVector(5000, 5000, 20));
	Ground->SetCollisionProfileName(TEXT("BlockAll"));
	Ground->RegisterComponent();
	Floor->SetActorLocation(FVector(0, 0, -20));
	UClass* BossClass = LoadClass<ASynapseDemogorgonBoss>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Bosses/Demogorgon/BP_DemogorgonBoss.BP_DemogorgonBoss_C"));
	if (!TestNotNull(TEXT("Existing boss Blueprint"), BossClass))
		return false;
	auto* Boss = World->SpawnActor<ASynapseDemogorgonBoss>(BossClass, FVector(0, 0, 142), FRotator::ZeroRotator);
	auto* Target = World->SpawnActor<ACharacter>(FVector(900, 0, 100), FRotator::ZeroRotator);
	auto* Health = NewObject<USynapseHealthComponent>(Target);
	Target->AddInstanceComponent(Health);
	Health->RegisterComponent();
	Target->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Boss->bAutoEngage = false;
	Boss->SetActorHiddenInGame(true);
	Boss->SetActorEnableCollision(false);
	Boss->GetCharacterMovement()->DisableMovement();
	Boss->DispatchBeginPlay();
	Target->DispatchBeginPlay();
	// ==================================================
	// Scoped Cleanup
	// 이후 조기 return 경로에서도 아래 종료 처리가 실행되도록 범위 종료 도우미를 둔다.
	// ==================================================
	// ON_SCOPE_EXIT는 C++ 범위 종료 시 정리하는 도우미다. Timer/Delegate의 지연 호출과는 다르다.
	ON_SCOPE_EXIT
	{
		// Editor test worlds do not run normal game-world teardown when an actor is destroyed.
		Boss->RouteEndPlay(EEndPlayReason::Destroyed);
		Target->RouteEndPlay(EEndPlayReason::Destroyed);
		if (FAudioDeviceHandle Audio = World->GetAudioDevice())
			Audio->Flush(World);
		Boss->Destroy();
		Target->Destroy();
		Floor->Destroy();
	};
	if (!TestTrue(TEXT("Compiled StateTree runs on existing BP without resaving it"), Boss->BossStateTree->IsRunning()))
		return false;
	// ==================================================
	// Actual Tree Progression
	// Actor Tick만으로 공격이 선택되지 않는지, StateTree Tick으로 원하는 상태에 도달하는지 검사한다.
	// ==================================================
	// auto 람다 변수는 값 객체다. [&]는 바깥 지역 변수의 참조 캡처이며 RunTest 범위에서만 사용된다.
	auto Advance = [&](float Dt)
	{
		Boss->Tick(Dt);
		Boss->BossStateTree->TickComponent(Dt, LEVELTICK_All, nullptr);
	};
	auto Until = [&](ESynapseDemogorgonState Expected, float Limit = 12.f)
	{
		for (float T = 0.f; T < Limit && Boss->State != Expected; T += .02f)
			Advance(.02f);
		return TestTrue(
		    *FString::Printf(TEXT("Tree reaches %s (actual %s)"),
		                     *StaticEnum<ESynapseDemogorgonState>()->GetNameStringByValue((int64)Expected),
		                     *StaticEnum<ESynapseDemogorgonState>()->GetNameStringByValue((int64)Boss->State)),
		    Boss->State == Expected);
	};
	Advance(2.f);
	TestTrue(TEXT("Cinematic idle stays hidden"), Boss->IsHidden());
	TestFalse(TEXT("Cinematic idle preserves disabled collision"), Boss->GetActorEnableCollision());
	TestEqual(TEXT("Cinematic idle does not enable movement"), (int32)Boss->GetCharacterMovement()->MovementMode,
	          (int32)MOVE_None);
	TestTrue(TEXT("Idle before StartEncounter"), Boss->State == ESynapseDemogorgonState::Idle);
	Boss->SetActorHiddenInGame(false);
	Boss->SetActorEnableCollision(true);
	Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	// Isolate pounce while still using real tree conditions and transitions.
	Boss->GroundSlamCooldownRemaining = Boss->GroundCrackCooldownRemaining = Boss->GroundBurstCooldownRemaining =
	    1000.f;
	Boss->BurrowCooldown = 1000.f;
	Boss->ChargeCooldownRemaining = 0.f;
	TestTrue(TEXT("Existing cutscene API accepts encounter"), Boss->StartEncounter(Target));
	TestFalse(TEXT("Duplicate encounter rejected"), Boss->StartEncounter(Target));
	Boss->Tick(.1f);
	TestTrue(TEXT("Actor tick cannot select attacks on its own"), Boss->State == ESynapseDemogorgonState::Idle);
	if (!Until(ESynapseDemogorgonState::Windup) || !Until(ESynapseDemogorgonState::Charging))
		return false;
	const float Before = Health->GetCurrentHealth();
	Boss->GetCapsuleComponent()->OnComponentHit.Broadcast(
	    Boss->GetCapsuleComponent(), Target, Target->GetCapsuleComponent(), FVector::ZeroVector, FHitResult());
	Boss->GetCapsuleComponent()->OnComponentHit.Broadcast(
	    Boss->GetCapsuleComponent(), Target, Target->GetCapsuleComponent(), FVector::ZeroVector, FHitResult());
	TestEqual(TEXT("Collision events apply pounce damage once"), Health->GetCurrentHealth(),
	          Before - Boss->ChargeDamage);
	if (!Until(ESynapseDemogorgonState::Recovering))
		return false;
	TestTrue(TEXT("Hit recovery preserves configured animation"), Boss->CurrentAnimation == Boss->ChargeHitAnimation);
	Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (!Until(ESynapseDemogorgonState::Stalking))
		return false;

	// ==================================================
	// Attack and Death Transitions
	// 공격별 준비/회복 및 치명타 뒤 착지 대기·사망의 상태 흐름을 검사한다.
	// ==================================================
	// Default priority and each ground attack's windup/recovery are driven by asset transitions.
	for (ESynapseDemogorgonState Attack :
	     {ESynapseDemogorgonState::GroundCrackWindUp, ESynapseDemogorgonState::GroundSlamWindUp,
	      ESynapseDemogorgonState::GroundBurstWindUp, ESynapseDemogorgonState::MeleeWindup})
	{
		Boss->StopEncounter();
		Advance(.01f);
		Health->Heal(1000.f);
		Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		Target->SetActorLocation(FVector(Attack == ESynapseDemogorgonState::GroundCrackWindUp ? 500.f : 180.f, 0, 100));
		Boss->GroundCrackCooldownRemaining = Attack == ESynapseDemogorgonState::GroundCrackWindUp ? 0.f : 1000.f;
		Boss->GroundSlamCooldownRemaining = Attack == ESynapseDemogorgonState::GroundSlamWindUp ? 0.f : 1000.f;
		Boss->GroundBurstCooldownRemaining = Attack == ESynapseDemogorgonState::GroundBurstWindUp ? 0.f : 1000.f;
		Boss->ChargeCooldownRemaining = 1000.f;
		TestTrue(TEXT("Restart encounter from idle"), Boss->StartEncounter(Target));
		if (!Until(Attack))
			return false;
		ESynapseDemogorgonState Recovery = ESynapseDemogorgonState::Recovering;
		if (Attack == ESynapseDemogorgonState::GroundCrackWindUp)
			Recovery = ESynapseDemogorgonState::GroundCrackRecovery;
		if (Attack == ESynapseDemogorgonState::GroundSlamWindUp)
			Recovery = ESynapseDemogorgonState::GroundSlamRecovery;
		if (Attack == ESynapseDemogorgonState::GroundBurstWindUp)
			Recovery = ESynapseDemogorgonState::GroundBurstRecovery;
		if (!Until(Recovery) || !Until(ESynapseDemogorgonState::Stalking))
			return false;
	}
	Boss->StopEncounter();
	Advance(.01f);
	Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Target->SetActorLocation(FVector(900, 0, 100));
	Health->Heal(1000.f);
	Boss->ChargeCooldownRemaining = 0.f;
	Boss->GroundSlamCooldownRemaining = Boss->GroundCrackCooldownRemaining = Boss->GroundBurstCooldownRemaining =
	    1000.f;
	Boss->StartEncounter(Target);
	if (!Until(ESynapseDemogorgonState::Charging))
		return false;
	Health->ApplyDamage(Health->GetCurrentHealth() - 1.f);
	Boss->GetCapsuleComponent()->OnComponentHit.Broadcast(
	    Boss->GetCapsuleComponent(), Target, Target->GetCapsuleComponent(), FVector::ZeroVector, FHitResult());
	if (!Until(ESynapseDemogorgonState::Recovering))
		return false;
	Boss->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Advance(10.f);
	TestTrue(TEXT("Lethal pounce waits for landing"), Boss->State == ESynapseDemogorgonState::Recovering);
	Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (!Until(ESynapseDemogorgonState::Idle))
		return false;
	Boss->HealthComponent->ApplyDamage(100000.f);
	if (!Until(ESynapseDemogorgonState::Dead))
		return false;
	Advance(20.f);
	TestFalse(TEXT("Dead boss rejects encounters"), Boss->StartEncounter(Target));
	TestFalse(TEXT("Death leaves no damageable body"), Boss->CanBeDamaged());
	TestEqual(TEXT("Death collision remains disabled"), Boss->GetCapsuleComponent()->GetCollisionEnabled(),
	          ECollisionEnabled::NoCollision);
	return true;
}
#endif