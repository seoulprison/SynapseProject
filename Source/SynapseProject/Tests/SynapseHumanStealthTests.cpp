// 파일 역할: 이동 소음 생성과 엔진 청각 감지의 거리 경계를 실제 컴포넌트로 검사한다.
// 이동 소음 생성과 엔진 청각 감지의 거리 경계를 실제 컴포넌트로 검사한다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Tests/AutomationEditorCommon.h"
#include "Components/SceneComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/SynapseMovementNoiseComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionSystem.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISense_Hearing.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseMovementNoiseTest, "Synapse.HumanStealth.MovementNoise",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSynapseMovementNoiseTest::RunTest(const FString& Parameters)
{
	UWorld* World = FAutomationEditorCommonUtils::CreateNewMap();
	if (!TestNotNull(TEXT("Test world"), World))
		return false;
	World->CreateAISystem();
	UAIPerceptionSystem* PerceptionSystem = UAIPerceptionSystem::GetCurrent(World);
	if (!TestNotNull(TEXT("Engine perception system"), PerceptionSystem))
		return false;

	ACharacter* Player = World->SpawnActor<ACharacter>(FVector(0, 0, 100), FRotator::ZeroRotator);
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	APlayerState* PlayerState = World->SpawnActor<APlayerState>();
	AActor* Listener = World->SpawnActor<AActor>();
	ON_SCOPE_EXIT
	{
		if (IsValid(Controller))
		{
			Controller->UnPossess();
			Controller->SetPlayerState(nullptr);
		}
		for (AActor* Actor : {static_cast<AActor*>(Player), static_cast<AActor*>(Controller),
		                      static_cast<AActor*>(PlayerState), Listener})
		{
			if (IsValid(Actor))
			{
				if (Actor->HasActorBegunPlay())
					Actor->RouteEndPlay(EEndPlayReason::Destroyed);
				Actor->Destroy();
			}
		}
	};
	if (!TestNotNull(TEXT("Player character"), Player) || !TestNotNull(TEXT("Player controller"), Controller) ||
	    !TestNotNull(TEXT("Player state"), PlayerState) || !TestNotNull(TEXT("Hearing listener actor"), Listener))
		return false;

	Player->SetActorEnableCollision(false);
	USynapseHealthComponent* Health = NewObject<USynapseHealthComponent>(Player);
	Player->AddInstanceComponent(Health);
	Health->RegisterComponent();
	USynapseMovementNoiseComponent* Noise = NewObject<USynapseMovementNoiseComponent>(Player);
	Player->AddInstanceComponent(Noise);
	Noise->RegisterComponent();
	UCharacterMovementComponent* Movement = Player->GetCharacterMovement();
	Movement->SetMovementMode(MOVE_Walking);
	// Editor 월드에는 GameMode의 PlayerState 생성이 없다. UE5.8의 플레이어 판정은 이 상태를 읽는다.
	PlayerState->SetOwner(Controller);
	PlayerState->SetIsABot(false);
	Controller->SetPlayerState(PlayerState);
	Controller->Possess(Player);
	Player->DispatchBeginPlay();
	AddInfo(FString::Printf(TEXT("Movement mode after possession/BeginPlay before fixture ground setup: %d"),
	                        static_cast<int32>(Movement->MovementMode)));
	// Possess/Restart의 초기화가 끝난 뒤 지상 샘플 조건을 확정한다. 이 시험은 바닥 물리를 돌리지 않는다.
	Movement->SetMovementMode(MOVE_Walking);
	if (!TestTrue(TEXT("Possession links the actual controller"), Player->GetController() == Controller) ||
	    !TestTrue(TEXT("Possession supplies a human player state"), Player->GetPlayerState() == PlayerState) ||
	    !TestTrue(TEXT("Possessed by an actual player controller"), Player->IsPlayerControlled()) ||
	    !TestTrue(TEXT("Health initialized through BeginPlay"), Health->GetCurrentHealth() > 0.0f) ||
	    !TestTrue(TEXT("Noise initialized through BeginPlay"), Noise->HasBegunPlay()) ||
	    !TestTrue(TEXT("Fixture is grounded after possession and BeginPlay"), Movement->IsMovingOnGround()))
		return false;

	USceneComponent* ListenerRoot = NewObject<USceneComponent>(Listener);
	Listener->AddInstanceComponent(ListenerRoot);
	Listener->SetRootComponent(ListenerRoot);
	ListenerRoot->SetMobility(EComponentMobility::Movable);
	ListenerRoot->RegisterComponent();
	UAIPerceptionComponent* Hearing = NewObject<UAIPerceptionComponent>(Listener);
	Listener->AddInstanceComponent(Hearing);
	UAISenseConfig_Hearing* HearingConfig = NewObject<UAISenseConfig_Hearing>(Hearing);
	HearingConfig->HearingRange = Noise->SprintNoise.HearingRange * 2.0f;
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	Hearing->ConfigureSense(*HearingConfig);
	Hearing->RegisterComponent();
	Listener->SetActorLocation(FVector(1000000, 0, 100));

	// 월드 전체 Tick을 돌리지 않는다. 위치/속도 샘플과 청각 큐만 진행한다.
	// 엔진 청각의 지연 큐는 시간 비교가 엄격한 <이므로 다음 시간에 한 번 더 처리한다.
	auto Sample = [&](float Distance, float Speed)
	{
		Player->SetActorLocation(Player->GetActorLocation() + FVector(Distance, 0, 0));
		Movement->Velocity = FVector(Speed, 0, 0);
		Noise->TickComponent(0.05f, LEVELTICK_All, nullptr);
		World->TimeSeconds += 0.05;
		PerceptionSystem->Tick(0.05f);
		World->TimeSeconds += 0.001;
		PerceptionSystem->Tick(0.001f);
	};
	auto MoveDistance = [&](float Distance, float Speed)
	{
		while (Distance > KINDA_SMALL_NUMBER)
		{
			const float Part = FMath::Min(Distance, Speed * 0.05f);
			Sample(Part, Speed);
			Distance -= Part;
		}
	};
	auto HasHeardPlayer = [&]()
	{
		TArray<AActor*> HeardActors;
		Hearing->GetCurrentlyPerceivedActors(UAISense_Hearing::StaticClass(), HeardActors);
		return HeardActors.Contains(Player);
	};
	auto ExpectSilent = [&](const TCHAR* Label, int32 CountBefore)
	{
		TestEqual(Label, Noise->GetReportedNoiseCount(), CountBefore);
		TestEqual(TEXT("Silent sample has no current noise range"), Noise->GetCurrentNoiseRange(), 0.0f);
		TestTrue(TEXT("Silent sample clears gait"), Noise->GetCurrentNoiseGait() == ESynapseMovementNoiseGait::Silent);
	};

	for (int32 Index = 0; Index < 20; ++Index)
		Sample(0.0f, 0.0f);
	ExpectSilent(TEXT("Standing still emits no footsteps"), 0);
	for (int32 Index = 0; Index < 20; ++Index)
		Sample(0.0f, 500.0f);
	ExpectSilent(TEXT("Velocity without actual travel emits no footsteps"), 0);

	struct FGaitCase
	{
		const TCHAR* Label;
		bool bCrouched;
		float Speed;
		ESynapseMovementNoiseGait Gait;
		FSynapseMovementNoiseProfile Profile;
	};
	const FGaitCase Gaits[] = {{TEXT("Crouch"), true, 225.0f, ESynapseMovementNoiseGait::Crouch, Noise->CrouchNoise},
	                           {TEXT("Walk"), false, 200.0f, ESynapseMovementNoiseGait::Walk, Noise->WalkNoise},
	                           {TEXT("Run"), false, 500.0f, ESynapseMovementNoiseGait::Run, Noise->RunNoise},
	                           {TEXT("Sprint"), false, 700.0f, ESynapseMovementNoiseGait::Sprint, Noise->SprintNoise}};
	float PreviousRange = 0.0f;
	for (const FGaitCase& Gait : Gaits)
	{
		Sample(0.0f, 0.0f);
		Player->SetIsCrouched(Gait.bCrouched);
		const int32 CountBefore = Noise->GetReportedNoiseCount();
		MoveDistance(Gait.Profile.StepDistance - 1.0f, Gait.Speed);
		TestEqual(*FString::Printf(TEXT("%s waits for a full step"), Gait.Label), Noise->GetReportedNoiseCount(),
		          CountBefore);
		Sample(1.0f, Gait.Speed);
		TestEqual(*FString::Printf(TEXT("%s reports after actual step distance"), Gait.Label),
		          Noise->GetReportedNoiseCount(), CountBefore + 1);
		TestTrue(*FString::Printf(TEXT("%s selects its gait from posture and speed"), Gait.Label),
		         Noise->GetCurrentNoiseGait() == Gait.Gait);
		TestTrue(*FString::Printf(TEXT("%s is louder than previous gait"), Gait.Label),
		         Noise->GetCurrentNoiseRange() > PreviousRange);
		PreviousRange = Noise->GetCurrentNoiseRange();

		// 엔진에 실제 도착한 소음이 프로필 반경 안/밖에서 다르게 처리되는지 검사한다.
		for (const float Offset : {-1.0f, 1.0f})
		{
			Sample(0.0f, 0.0f);
			Hearing->ForgetAll();
			const FVector NextFootstep = Player->GetActorLocation() + FVector(Gait.Profile.StepDistance, 0, 0);
			const FVector ListenerLocation = NextFootstep + FVector(0, Gait.Profile.HearingRange + Offset, 0);
			if (!TestTrue(TEXT("Listener moves to the requested hearing boundary"),
			              Listener->SetActorLocation(ListenerLocation)))
				return false;
			FVector HearingLocation, HearingDirection;
			Hearing->GetLocationAndDirection(HearingLocation, HearingDirection);
			TestTrue(TEXT("Listener ears use the requested boundary position"),
			         HearingLocation.Equals(ListenerLocation, 0.01f));
			// 새 소음이 sense 갱신을 예약하면 PerceptionSystem이 위치 캐시부터 갱신한다.
			const int32 BoundaryCount = Noise->GetReportedNoiseCount();
			MoveDistance(Gait.Profile.StepDistance, Gait.Speed);
			TestEqual(TEXT("Boundary check emits exactly one real footstep"), Noise->GetReportedNoiseCount(),
			          BoundaryCount + 1);
			TestEqual(*FString::Printf(TEXT("%s listener %s noise range"), Gait.Label,
			                           Offset < 0 ? TEXT("inside") : TEXT("outside")),
			          HasHeardPlayer(), Offset < 0);
			if (Offset < 0)
			{
				FActorPerceptionBlueprintInfo Info;
				TestTrue(TEXT("Engine stores footstep perception"), Hearing->GetActorsPerception(Player, Info));
				bool bFootstepAtReportedLocation = false;
				for (const FAIStimulus& Stimulus : Info.LastSensedStimuli)
				{
					bFootstepAtReportedLocation |= Stimulus.WasSuccessfullySensed() &&
					                               Stimulus.Tag == TEXT("MovementFootstep") &&
					                               Stimulus.StimulusLocation.Equals(NextFootstep, 0.01f);
				}
				TestTrue(TEXT("Received stimulus retains the footstep tag and source location"),
				         bFootstepAtReportedLocation);
			}
		}
	}

	Player->SetIsCrouched(false);
	Sample(0.0f, 0.0f);
	const int32 BeforeSuppressed = Noise->GetReportedNoiseCount();
	Movement->SetMovementMode(MOVE_Falling);
	MoveDistance(1000.0f, 700.0f);
	ExpectSilent(TEXT("Airborne travel emits no footsteps"), BeforeSuppressed);
	Movement->SetMovementMode(MOVE_Walking);
	Sample(10.0f, 200.0f);
	ExpectSilent(TEXT("Landing does not count the preceding airborne distance"), BeforeSuppressed);
	Sample(10000.0f, 500.0f);
	ExpectSilent(TEXT("Teleport distance emits no footsteps"), BeforeSuppressed);
	MoveDistance(Noise->WalkNoise.StepDistance, 200.0f);
	TestEqual(TEXT("Normal footsteps resume after teleport"), Noise->GetReportedNoiseCount(), BeforeSuppressed + 1);

	Sample(0.0f, 0.0f);
	int32 Before = Noise->GetReportedNoiseCount();
	Controller->UnPossess();
	MoveDistance(Noise->WalkNoise.StepDistance * 2.0f, 200.0f);
	ExpectSilent(TEXT("Unpossessed character emits no player footsteps"), Before);
	Controller->Possess(Player);
	Movement->SetMovementMode(MOVE_Walking);
	Noise->bNoiseEnabled = false;
	MoveDistance(Noise->WalkNoise.StepDistance * 2.0f, 200.0f);
	ExpectSilent(TEXT("Disabled component noise emits no footsteps"), Before);
	Noise->bNoiseEnabled = true;

	Hearing->ForgetAll();
	Noise->WalkNoise.HearingRange = 0.0f;
	Listener->SetActorLocation(Player->GetActorLocation() + FVector(Noise->WalkNoise.StepDistance * 2.0f, 0, 0));
	MoveDistance(Noise->WalkNoise.StepDistance * 2.0f, 200.0f);
	TestEqual(TEXT("Zero configured range suppresses the event instead of becoming unlimited hearing"),
	          Noise->GetReportedNoiseCount(), Before);
	TestFalse(TEXT("Zero range produces no engine hearing stimulus"), HasHeardPlayer());
	Noise->WalkNoise.HearingRange = Gaits[1].Profile.HearingRange;

	Sample(0.0f, 0.0f);
	MoveDistance(Noise->WalkNoise.StepDistance, 200.0f);
	TestEqual(TEXT("Repossessed living character resumes footsteps with range restored"),
	          Noise->GetReportedNoiseCount(), Before + 1);
	Sample(0.0f, 0.0f);
	TestTrue(TEXT("Lethal damage was applied through health component"),
	         Health->ApplyDamage(Health->GetCurrentHealth()) > 0.0f);
	Before = Noise->GetReportedNoiseCount();
	MoveDistance(Noise->SprintNoise.StepDistance * 2.0f, 700.0f);
	ExpectSilent(TEXT("Dead character cannot generate footsteps even with velocity and displacement"), Before);
	return true;
}

#endif