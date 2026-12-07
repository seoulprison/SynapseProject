// 파일 역할: 시험 GameInstance/오디오 월드에서 보스 모션 구간별 음향 시작·중복 방지·부착 위치를 검사한다.
// 학습 단위: 시험 GameInstance/오디오 월드에서 보스 모션 구간별 음향 시작·중복 방지·부착 위치를 검사한다.
// 아래 FSynapse... 타입은 자동 검사 매크로가 만드는 일반 C++ 검사 클래스이며 UObject/Actor가 아니다.
// WITH_DEV_AUTOMATION_TESTS/WITH_EDITOR 조건은 검사 코드가 포함되는 빌드를 제한한다. 게임 기능의 매 프레임 경로가
// 아니다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "Audio/AudioManagerSubsystem.h"
#include "AudioDevice.h"
#include "AudioDeviceManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "UObject/UObjectIterator.h"

// ==================================================
// Automation Registration
// 엔진 자동 검사 시스템에 이름과 실행 환경 플래그를 등록한다.
// ==================================================
// |는 이 위치에서 비트 OR: 두 실행 플래그를 결합한다. 포인터/참조 연산이 아니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseDemogorgonAudioTimingTest, "Synapse.Boss.Demogorgon.AudioTiming",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// 역할: 위에 등록한 시험 조건을 구성하고 실제 결과를 TestTrue/TestEqual 등에 기록한다.
// 호출 주체: Unreal Automation Framework. 호출 시점은 이 검사를 실행할 때이며 BeginPlay 훅이 아니다.
// 입력: Parameters는 FString의 읽기 전용 참조다. 문자열 전체 복사를 피하고 호출자의 값을 변경하지 않는다.
// 출력: RunTest의 bool 외에도 각 Test* 호출에 기록된 오류가 최종 성공 판정에 반영된다.
// 주의: 검사 소스에 기대값이 적혀 있다는 사실만으로 이번 실행이 성공했다는 뜻은 아니다.
bool FSynapseDemogorgonAudioTimingTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	FAudioDeviceParams AudioParams;
	AudioParams.AssociatedWorld = World;
	AudioParams.Scope = EAudioDeviceScope::Shared;
	World->SetAudioDevice(GEngine->GetAudioDeviceManager()->RequestAudioDevice(AudioParams));
	World->bAllowAudioPlayback = true;
	const FURL URL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute);
	World->SetGameMode(URL);
	UClass* BossClass = LoadClass<ASynapseDemogorgonBoss>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Bosses/Demogorgon/BP_DemogorgonBoss.BP_DemogorgonBoss_C"));
	ASynapseDemogorgonBoss* Boss = World->SpawnActor<ASynapseDemogorgonBoss>(BossClass);
	ACharacter* Target = World->SpawnActor<ACharacter>(FVector(5000, 0, 100), FRotator::ZeroRotator);
	USynapseHealthComponent* TargetHealth = NewObject<USynapseHealthComponent>(Target);
	Target->AddInstanceComponent(TargetHealth);
	TargetHealth->RegisterComponent();
	World->InitializeActorsForPlay(URL);
	Boss->bAutoEngage = false;
	Boss->DispatchBeginPlay();
	Target->DispatchBeginPlay();
	Boss->CombatTarget = Target;
	TestTrue(TEXT("Test target is alive before attacking"), Boss->IsTargetAlive(Target));

	// This suite isolates animation cues; the StateTree suite separately tests selection and transitions.
	// Execute the same phase adapter used by the native tree task, without advancing a different tree leaf.
	// 이 시험은 모션/음향을 분리하려고 단계 어댑터를 직접 진행한다. 실제 트리 전환 검사는 StateTreeTests에 있다.
	// [&]는 주변 지역 변수를 참조로 캡처한다. 이 람다는 RunTest 안에서 동기적으로 사용된다.
	auto AdvancePhase = [&](float Dt)
	{
		Boss->Tick(Dt);
		if (Boss->bDeathRequested)
			Boss->EnterTreePhase(ESynapseDemogorgonState::Dead);
		else
			Boss->TickTreePhase(Boss->State, Dt);
	};

	// ==================================================
	// Audio Object Observation
	// 현재 시험 월드에서 재생 중인 컴포넌트만 모아 시작 횟수를 비교한다.
	// ==================================================
	// TObjectIterator는 반복자 값이다. It->는 반복자의 연산자, *It는 현재 UObject 포인터를 얻는 연산자다.
	// 지역 TArray<UAudioComponent*>에 주소를 모으는 것이 오디오 객체의 소유권을 얻는 뜻은 아니다.
	auto AttackComponents = [&]()
	{
		TArray<UAudioComponent*> Result;
		for (TObjectIterator<UAudioComponent> It; It; ++It)
		{
			if (It->GetWorld() == World && It->IsPlaying() && Boss->AttackSounds.Contains(It->Sound.Get()))
				Result.Add(*It);
		}
		return Result;
	};
	auto ClearAttackAudio = [&]()
	{
		for (UAudioComponent* Component : AttackComponents())
			Component->Stop();
	};

	// First prove that this test world can actually create playing audio components.
	Boss->PlayAttackSound();
	const bool bAudioAvailable = TestEqual(TEXT("Audio test world plays sound"), AttackComponents().Num(), 1);
	ClearAttackAudio();
	if (bAudioAvailable)
	{
		TestNotNull(TEXT("Pre-pounce mouth sound is assigned"), Boss->ChargeWindupSound.Get());
		auto WindupComponents = [&]()
		{
			TArray<UAudioComponent*> Result;
			for (TObjectIterator<UAudioComponent> It; It; ++It)
				if (It->GetWorld() == World && It->IsPlaying() && It->Sound == Boss->ChargeWindupSound)
					Result.Add(*It);
			return Result;
		};
		Boss->SetState(ESynapseDemogorgonState::Windup, 0.5f);
		TestEqual(TEXT("Mouth sound starts once before pounce"), WindupComponents().Num(), 1);
		AdvancePhase(0.01f);
		TestEqual(TEXT("Mouth sound does not repeat on windup ticks"), WindupComponents().Num(), 1);
		for (UAudioComponent* Component : WindupComponents())
			Component->Stop();
		Boss->SetState(ESynapseDemogorgonState::Idle);
		for (const ESynapseDemogorgonState Attack : {ESynapseDemogorgonState::GroundSlamWindUp})
		{
			Boss->CombatTarget = Target;
			Boss->SetState(Attack, 0.5f);
			TestEqual(TEXT("Other attacks do not start pre-pounce mouth sound"), WindupComponents().Num(), 0);
			if (Attack == ESynapseDemogorgonState::GroundBurstWindUp)
			{
				// The empty test world has no floor traces; use three known eruption positions.
				Boss->GroundBurstLocations = {FVector(0), FVector(100, 0, 0), FVector(200, 0, 0)};
			}
			TestEqual(TEXT("Silent during attack windup"), AttackComponents().Num(), 0);
			const float BeforeImpact = Boss->StateTimeRemaining - 0.01f;
			AdvancePhase(BeforeImpact);
			TestEqual(TEXT("Still silent just before impact"), AttackComponents().Num(), 0);
			AdvancePhase(0.02f);
			TestEqual(TEXT("One sound at impact even when target is out of range"), AttackComponents().Num(), 1);
			if (Attack == ESynapseDemogorgonState::MeleeWindup)
				TestTrue(TEXT("Melee recovery keeps melee animation"), Boss->CurrentAnimation == Boss->MeleeAnimation);
			AdvancePhase(0.01f);
			TestEqual(TEXT("No duplicate attack sound next tick"), AttackComponents().Num(), 1);
			Boss->SetState(ESynapseDemogorgonState::Idle);
			ClearAttackAudio();
		}
		for (const ESynapseDemogorgonState Attack :
		     {ESynapseDemogorgonState::MeleeWindup, ESynapseDemogorgonState::GroundCrackWindUp,
		      ESynapseDemogorgonState::GroundBurstWindUp})
		{
			Boss->SetState(Attack, 5.f);
			Boss->StateTimeRemaining = 5.f;
			const FVector2D Cues = Boss->ActiveSwingSoundTimes;
			TestEqual(TEXT("Swing entry is silent"), AttackComponents().Num(), 0);
			Boss->GetMesh()->SetPosition(Cues.X - 0.01f, false);
			AdvancePhase(0.01f);
			TestEqual(TEXT("Before first arm swing is silent"), AttackComponents().Num(), 0);
			Boss->GetMesh()->SetPosition(Cues.X + 0.001f, false);
			AdvancePhase(0.01f);
			TestEqual(TEXT("First arm swing plays once"), AttackComponents().Num(), 1);
			const ESynapseDemogorgonState Recovery = Attack == ESynapseDemogorgonState::MeleeWindup
			                                             ? ESynapseDemogorgonState::Recovering
			                                             : (Attack == ESynapseDemogorgonState::GroundCrackWindUp
			                                                    ? ESynapseDemogorgonState::GroundCrackRecovery
			                                                    : ESynapseDemogorgonState::GroundBurstRecovery);
			Boss->SetState(Recovery, 5.f);
			Boss->GetMesh()->SetPosition(Cues.Y - 0.01f, false);
			AdvancePhase(0.01f);
			TestEqual(TEXT("Before second swing still only one sound"), AttackComponents().Num(), 1);
			Boss->GetMesh()->SetPosition(Cues.Y + 0.001f, false);
			AdvancePhase(0.01f);
			TestEqual(TEXT("Second swing plays during recovery"), AttackComponents().Num(), 2);
			AdvancePhase(0.01f);
			TestEqual(TEXT("No repeated sounds at same animation position"), AttackComponents().Num(), 2);
			ClearAttackAudio();
			Boss->SetState(Attack, 5.f);
			Boss->SetState(ESynapseDemogorgonState::Idle);
			Boss->GetMesh()->SetPosition(Cues.Y + 0.1f, false);
			AdvancePhase(0.01f);
			TestEqual(TEXT("Cancelled swing has no delayed sounds"), AttackComponents().Num(), 0);
		}
		Boss->SetState(ESynapseDemogorgonState::Charging);
		TestEqual(TEXT("Pounce sound still starts at launch"), AttackComponents().Num(), 1);
		ClearAttackAudio();
		Boss->SetState(ESynapseDemogorgonState::GroundSlamWindUp);
		Boss->SetState(ESynapseDemogorgonState::Idle);
		AdvancePhase(2.f);
		TestEqual(TEXT("Cancelled windup cannot emit a late impact sound"), AttackComponents().Num(), 0);

		Boss->CombatTarget = Target;
		Boss->bChargeHitTarget = true;
		Boss->SetState(ESynapseDemogorgonState::Recovering, 3.75f);
		TestFalse(TEXT("Success roar is not immediate on hit"), IsValid(Boss->AttackSuccessRoarComponent));
		Boss->GetMesh()->SetPosition(Boss->AttackSuccessRoarStartTime - 0.01f, false);
		AdvancePhase(0.01f);
		TestFalse(TEXT("Roar waits for animation position"), IsValid(Boss->AttackSuccessRoarComponent));
		Boss->GetMesh()->SetPosition(Boss->AttackSuccessRoarStartTime + 0.01f, false);
		AdvancePhase(0.01f);
		UAudioComponent* Roar = Boss->AttackSuccessRoarComponent;
		TestTrue(TEXT("One random roar plays at the mouth-opening cue"),
		         IsValid(Roar) && Roar->IsPlaying() && Boss->AttackSuccessRoars.Contains(Roar->Sound.Get()));
		AdvancePhase(0.01f);
		TestTrue(TEXT("Roar is not restarted next tick"), Boss->AttackSuccessRoarComponent == Roar);
		Boss->SetState(ESynapseDemogorgonState::Idle);
		TestTrue(TEXT("Leaving recovery stops roar"), !IsValid(Roar) || !Roar->IsPlaying());
		Boss->bChargeHitTarget = true;
		Boss->SetState(ESynapseDemogorgonState::Recovering, 3.75f);
		Boss->SetState(ESynapseDemogorgonState::Idle);
		TestFalse(TEXT("Interrupted recovery cancels pending roar"), Boss->bAttackSuccessRoarPending);
		Boss->SetState(ESynapseDemogorgonState::Recovering, 3.75f);
		Boss->GetMesh()->SetPosition(2.f, false);
		AdvancePhase(0.01f);
		TestFalse(TEXT("Miss recovery cannot play success roar"), IsValid(Boss->AttackSuccessRoarComponent));
	}
	// ==================================================
	// Spatial Sound and Spike Reuse
	// 충돌 바닥으로 이펙트 위치를 만들고 월드 고정/액터 부착 음향의 차이를 검사한다.
	// ==================================================
	// A real floor hit anchors 99 to the decal, while 100 follows the boss root.
	AActor* Floor = World->SpawnActor<AActor>();
	UBoxComponent* FloorBox = NewObject<UBoxComponent>(Floor);
	Floor->SetRootComponent(FloorBox);
	Floor->AddInstanceComponent(FloorBox);
	FloorBox->SetBoxExtent(FVector(10000.f, 10000.f, 10.f));
	FloorBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	FloorBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	FloorBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	FloorBox->RegisterComponent();
	Floor->SetActorLocation(FVector(0.f, 0.f, -150.f));
	auto SlamComponents = [&](USoundBase* Sound)
	{
		TArray<UAudioComponent*> Result;
		for (TObjectIterator<UAudioComponent> It; It; ++It)
			if (It->GetWorld() == World && It->IsPlaying() && It->Sound == Sound)
				Result.Add(*It);
		return Result;
	};
	TestNotNull(TEXT("Slam 99 assigned"), Boss->GroundSlamEffectSound.Get());
	TestNotNull(TEXT("Slam 100 assigned"), Boss->GroundSlamVoice.Get());
	for (UAudioComponent* Component : SlamComponents(Boss->GroundSlamVoice))
		Component->Stop();
	Boss->CombatTarget = Target;
	Boss->SetState(ESynapseDemogorgonState::GroundSlamWindUp);
	TestEqual(TEXT("99 silent before impact"), SlamComponents(Boss->GroundSlamEffectSound).Num(), 0);
	TestEqual(TEXT("100 silent before impact"), SlamComponents(Boss->GroundSlamVoice).Num(), 0);
	AdvancePhase(Boss->StateTimeRemaining + 0.01f);
	auto Effects = SlamComponents(Boss->GroundSlamEffectSound);
	auto Voices = SlamComponents(Boss->GroundSlamVoice);
	TestEqual(TEXT("One 99 at effect impact"), Effects.Num(), 1);
	TestEqual(TEXT("One 100 at boss impact"), Voices.Num(), 1);
	if (Effects.Num() == 1 && Voices.Num() == 1)
	{
		const FVector EffectLocation = Effects[0]->GetComponentLocation();
		TestTrue(TEXT("99 originates at floor decal height"), FMath::IsNearlyEqual(EffectLocation.Z, -138.f, 1.f));
		TestNull(TEXT("99 does not attach to boss"), Effects[0]->GetAttachParent());
		TestTrue(TEXT("100 attaches to boss"), Voices[0]->GetAttachParent() == Boss->GetRootComponent());
		Boss->AddActorWorldOffset(FVector(100.f, 0.f, 0.f));
		TestTrue(TEXT("99 remains at effect position"), Effects[0]->GetComponentLocation().Equals(EffectLocation));
		TestTrue(TEXT("100 follows boss"), Voices[0]->GetComponentLocation().Equals(Boss->GetActorLocation()));
		AdvancePhase(0.01f);
		TestEqual(TEXT("99 not duplicated"), SlamComponents(Boss->GroundSlamEffectSound).Num(), 1);
		TestEqual(TEXT("100 not duplicated"), SlamComponents(Boss->GroundSlamVoice).Num(), 1);
		Effects[0]->Stop();
		Voices[0]->Stop();
	}
	TestNotNull(TEXT("Ground crack explosion assigned"), Boss->GroundCrackExplosionSound.Get());
	Boss->CombatTarget = Target;
	Boss->SetState(ESynapseDemogorgonState::GroundCrackWindUp);
	TestEqual(TEXT("Crack preparation has no explosion"), SlamComponents(Boss->GroundCrackExplosionSound).Num(), 0);
	FVector CrackImpact;
	TestTrue(TEXT("Crack test has ground impact"), Boss->TraceGroundCrackImpact(CrackImpact));
	AdvancePhase(Boss->StateTimeRemaining + 0.01f);
	auto CrackSounds = SlamComponents(Boss->GroundCrackExplosionSound);
	TestEqual(TEXT("Crack impact plays one explosion"), CrackSounds.Num(), 1);
	if (CrackSounds.Num() == 1)
		TestTrue(TEXT("Explosion originates at crack effect"),
		         CrackSounds[0]->GetComponentLocation().Equals(CrackImpact));
	AdvancePhase(0.01f);
	TestEqual(TEXT("Crack explosion does not repeat"), SlamComponents(Boss->GroundCrackExplosionSound).Num(), 1);
	for (UAudioComponent* Component : CrackSounds)
		Component->Stop();
	Boss->SetState(ESynapseDemogorgonState::GroundCrackWindUp);
	Boss->SetState(ESynapseDemogorgonState::Idle);
	AdvancePhase(2.f);
	TestEqual(TEXT("Cancelled crack has no explosion"), SlamComponents(Boss->GroundCrackExplosionSound).Num(), 0);
	Floor->Destroy();
	Boss->ClearGroundBurstSpikes();
	for (UAudioComponent* Component : SlamComponents(Boss->GroundBurstExplosionSound))
		Component->Stop();
	TestEqual(TEXT("Three eruption sound candidates"), Boss->GroundBurstRiseSounds.Num(), 3);
	TestNotNull(TEXT("Explosion 54 is assigned"), Boss->GroundBurstExplosionSound.Get());
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FVector BurstLocation(300.f * Index, 0.f, 0.f);
		Boss->SpawnGroundBurstSpike(BurstLocation);
		TestEqual(TEXT("One new spike per eruption"), Boss->ActiveGroundBurstSpikes.Num(), Index + 1);
		if (Boss->ActiveGroundBurstSpikes.Num() != Index + 1)
			break;
		// 선언의 &는 배열 안 런타임 기록을 복사하지 않는 const 참조다. 기록 내부 Actor/RiseAudio는 약한 UObject 참조다.
		const FGroundBurstSpikeRuntime& Spike = Boss->ActiveGroundBurstSpikes.Last();
		UAudioComponent* Rise = Spike.RiseAudio.Get();
		TestTrue(TEXT("Each spike plays one of the three random sounds"),
		         IsValid(Rise) && Rise->IsPlaying() && Boss->GroundBurstRiseSounds.Contains(Rise->Sound.Get()));
		if (IsValid(Rise))
		{
			TestTrue(TEXT("Rise sound attaches to its own spike"),
			         Rise->GetAttachParent() == Spike.Actor->GetRootComponent());
			Spike.Actor->AddActorWorldOffset(FVector(0.f, 0.f, 20.f));
			TestTrue(TEXT("Rise sound follows spike movement"),
			         Rise->GetComponentLocation().Equals(Spike.Actor->GetActorLocation()));
		}
		TestEqual(TEXT("Individual spikes never repeat roar 54"), SlamComponents(Boss->GroundBurstExplosionSound).Num(),
		          0);
	}
	TArray<TWeakObjectPtr<UAudioComponent>> RiseComponents;
	for (const FGroundBurstSpikeRuntime& Spike : Boss->ActiveGroundBurstSpikes)
		RiseComponents.Add(Spike.RiseAudio);
	Boss->TickGroundBurstSpikes(100.f);
	TestEqual(TEXT("Expired spikes returned to pool"), Boss->ActiveGroundBurstSpikes.Num(), 0);
	for (const auto& Rise : RiseComponents)
		TestTrue(TEXT("Pooled spike cannot keep old sound playing"), !Rise.IsValid() || !Rise->IsPlaying());
	Boss->SpawnGroundBurstSpike(FVector::ZeroVector);
	const TWeakObjectPtr<UAudioComponent> ReusedRise =
	    Boss->ActiveGroundBurstSpikes.IsEmpty() ? nullptr : Boss->ActiveGroundBurstSpikes.Last().RiseAudio;
	Boss->ClearGroundBurstSpikes();
	TestTrue(TEXT("Clearing spikes stops attached sound"), !ReusedRise.IsValid() || !ReusedRise->IsPlaying());
	Boss->CombatTarget = Target;
	Boss->SetState(ESynapseDemogorgonState::GroundBurstWindUp);
	Boss->GroundBurstLocations = {FVector(0), FVector(300, 0, 0), FVector(600, 0, 0)};
	TestEqual(TEXT("No burst roar during preparation"), SlamComponents(Boss->GroundBurstExplosionSound).Num(), 0);
	AdvancePhase(Boss->StateTimeRemaining + 0.01f);
	auto BurstRoars = SlamComponents(Boss->GroundBurstExplosionSound);
	TestEqual(TEXT("One boss roar when sequence begins"), BurstRoars.Num(), 1);
	if (BurstRoars.Num() == 1)
		TestTrue(TEXT("Burst roar belongs to boss"), BurstRoars[0]->GetAttachParent() == Boss->GetRootComponent());
	AdvancePhase(Boss->GroundBurstIntervalSeconds * 3.f);
	TestEqual(TEXT("Entire eruption sequence still has only one roar"),
	          SlamComponents(Boss->GroundBurstExplosionSound).Num(), 1);
	Boss->ClearGroundBurstSpikes();
	Boss->GroundSlamSpikeLocations = {FVector(0), FVector(300, 0, 0), FVector(600, 0, 0)};
	Boss->SpawnGroundSlamSpikeRing();
	TestEqual(TEXT("Slam ring creates three test spikes"), Boss->ActiveGroundBurstSpikes.Num(), 3);
	for (const FGroundBurstSpikeRuntime& Spike : Boss->ActiveGroundBurstSpikes)
	{
		UAudioComponent* Rise = Spike.RiseAudio.Get();
		TestTrue(TEXT("Each slam spike uses the same random rise sounds"),
		         IsValid(Rise) && Rise->IsPlaying() && Boss->GroundBurstRiseSounds.Contains(Rise->Sound.Get()));
		if (IsValid(Rise))
			TestTrue(TEXT("Slam rise sound follows its spike"),
			         Rise->GetAttachParent() == Spike.Actor->GetRootComponent());
	}
	TestNotNull(TEXT("Defeat 79 assigned"), Boss->DefeatSound.Get());
	Boss->HandleDeath();
	AdvancePhase(.001f);
	auto DefeatSounds = SlamComponents(Boss->DefeatSound);
	TestEqual(TEXT("Defeat starts one 79"), DefeatSounds.Num(), 1);
	TestTrue(TEXT("Defeat animation is playing"), Boss->CurrentAnimation == Boss->DeathAnimation);
	if (DefeatSounds.Num() == 1)
		TestTrue(TEXT("Defeat voice follows boss"), DefeatSounds[0]->GetAttachParent() == Boss->GetRootComponent());
	Boss->HandleDeath();
	AdvancePhase(0.01f);
	TestEqual(TEXT("Repeated death and tick do not repeat 79"), SlamComponents(Boss->DefeatSound).Num(), 1);
	// ==================================================
	// Test World Teardown
	// 시험 액터와 GameInstance/월드 컨텍스트를 명시적으로 정리한다.
	// ==================================================
	// Destroy/Shutdown은 엔진 생명주기 요청이다. raw 포인터 변수에 delete를 적용하지 않는다.
	Boss->Destroy();
	Target->Destroy();
	GameInstance->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}
#endif