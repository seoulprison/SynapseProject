// 파일 역할: 공용 체력 사망 이벤트 뒤 한소라의 이동 중단·사망 모션·마지막 프레임 유지를 검사한다.
// 학습 단위: 공용 체력 사망 이벤트 뒤 한소라의 이동 중단·사망 모션·마지막 프레임 유지를 검사한다.
// 아래 FSynapse... 타입은 자동 검사 매크로가 만드는 일반 C++ 검사 클래스이며 UObject/Actor가 아니다.
// WITH_DEV_AUTOMATION_TESTS/WITH_EDITOR 조건은 검사 코드가 포함되는 빌드를 제한한다. 게임 기능의 매 프레임 경로가
// 아니다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Player/HanSora/HanSoraCharacter.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSequence.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

// ==================================================
// Automation Registration
// 엔진 자동 검사 시스템에 이름과 실행 환경 플래그를 등록한다.
// ==================================================
// |는 이 위치에서 비트 OR: 두 실행 플래그를 결합한다. 포인터/참조 연산이 아니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseHanSoraDeathTest, "Synapse.Player.HanSoraDeath",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// 역할: 위에 등록한 시험 조건을 구성하고 실제 결과를 TestTrue/TestEqual 등에 기록한다.
// 호출 주체: Unreal Automation Framework. 호출 시점은 이 검사를 실행할 때이며 BeginPlay 훅이 아니다.
// 입력: Parameters는 FString의 읽기 전용 참조다. 문자열 전체 복사를 피하고 호출자의 값을 변경하지 않는다.
// 출력: RunTest의 bool 외에도 각 Test* 호출에 기록된 오류가 최종 성공 판정에 반영된다.
// 주의: 검사 소스에 기대값이 적혀 있다는 사실만으로 이번 실행이 성공했다는 뜻은 아니다.
bool FSynapseHanSoraDeathTest::RunTest(const FString& Parameters)
{
	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	GI->InitializeStandalone();
	UWorld* World = GI->GetWorld();
	const FURL URL(nullptr, TEXT("/Engine/Maps/Entry?game=/Script/Engine.GameModeBase"), TRAVEL_Absolute);
	World->SetGameMode(URL);
	UClass* Class = LoadClass<AHanSoraCharacter>(
	    nullptr, TEXT("/Game/_Assets/Synapse/Characters/HanSora/BP_HanSoraCharacter.BP_HanSoraCharacter_C"));
	AHanSoraCharacter* Player = World->SpawnActor<AHanSoraCharacter>(Class);
	World->InitializeActorsForPlay(URL);
	Player->DispatchBeginPlay();
	// ==================================================
	// Health to Death Playback
	// 컴포넌트 피해 계산에서 사망 이벤트와 캐릭터 모션 변경까지 이어지는 호출을 검사한다.
	// ==================================================
	// auto*의 실제 타입은 USynapseHealthComponent*. 기존 캐릭터의 컴포넌트를 조회하며 소유권을 넘겨받지 않는다.
	auto* Health = Player->FindComponentByClass<USynapseHealthComponent>();
	Health->ApplyDamage(10.f);
	TestEqual(TEXT("Nonfatal damage preserves locomotion"), Player->GetMesh()->GetAnimationMode(),
	          EAnimationMode::AnimationBlueprint);
	Health->ApplyDamage(1000.f);
	TestEqual(TEXT("Death disables movement"), Player->GetCharacterMovement()->MovementMode.GetValue(), MOVE_None);
	// Anim은 메시가 관리하는 재생 UObject의 주소다. null일 수 있어 TestNotNull 성공 범위 안에서만 ->로 접근한다.
	UAnimSingleNodeInstance* Anim = Player->GetMesh()->GetSingleNodeInstance();
	if (TestNotNull(TEXT("Death replaces locomotion with single-node playback"), Anim))
	{
		TestEqual(TEXT("Correct death clip"), Anim->GetCurrentAsset(),
		          static_cast<UAnimationAsset*>(Player->DeathAnimation));
		TestTrue(TEXT("Standing lead-in removed"),
		         FMath::IsNearlyEqual(Player->DeathAnimation->GetPlayLength(), 118.f / 30.f, .001f));
		TestFalse(TEXT("Death is not looping"), Anim->IsLooping());
		for (int32 I = 0; I < 55; ++I)
		{
			Player->GetMesh()->TickAnimation(.1f, false);
			Player->GetMesh()->RefreshBoneTransforms();
		}
		TestTrue(TEXT("Playback holds the final frame"),
		         FMath::IsNearlyEqual(Anim->GetCurrentTime(), Player->DeathAnimation->GetPlayLength(), .001f));
		const FVector Pelvis =
		    Player->GetMesh()
		        ->GetBoneTransform(Player->GetMesh()->GetBoneIndex(TEXT("pelvis")), FTransform::Identity)
		        .GetLocation();
		TestTrue(TEXT("Final pelvis is lying near ground"), Pelvis.Z < 35.f);
		Health->ApplyDamage(10.f);
		TestTrue(TEXT("Hits after death cannot restart it"),
		         FMath::IsNearlyEqual(Anim->GetCurrentTime(), Player->DeathAnimation->GetPlayLength(), .001f));
	}
	// ==================================================
	// Standalone World Cleanup
	// 시험 캐릭터, GameInstance, 월드 컨텍스트를 정리한다.
	// ==================================================
	Player->Destroy();
	GI->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}
#endif