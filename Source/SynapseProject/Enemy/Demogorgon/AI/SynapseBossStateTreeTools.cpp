// 파일 역할: UBlueprintFunctionLibrary의 에디터 도구. 없는 기본 StateTree를 생성하며 기존 에셋은 덮어쓰지 않는다.
// 학습 안내: UBlueprintFunctionLibrary의 에디터 도구. 없는 기본 StateTree를 생성하며 기존 에셋은 덮어쓰지 않는다.
// 함께 읽기: Docs/Study/07_Boss_StateTree_KO.md (실제 호출 흐름과 확인 문제).
#include "Enemy/Demogorgon/AI/SynapseBossStateTreeTools.h"

#if WITH_EDITOR
// 이 전처리 구역의 트리 편집/저장 API는 에디터 구성에서만 컴파일한다.
#include "Enemy/Demogorgon/AI/SynapseBossStateTreeNodes.h"
#include "StateTree.h"
#include "StateTreeEditorData.h"
#include "StateTreeEditorSchema.h"
#include "StateTreeEditorModule.h"
#include "StateTreeCompiler.h"
#include "StateTreeCompilerLog.h"
#include "Components/StateTreeComponentSchema.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#endif

// ==================================================
// 기본 StateTree 생성 도구
// 에디터에서 기존 에셋을 보존하고, 없는 기본 트리만 구성·컴파일·저장한다.
// ==================================================
// 호출 가능 경로: 에디터 BlueprintCallable 도구. 기존 에셋 확인 → 없을 때 트리/상태/조건 구성 → 컴파일 → 저장.
// WITH_EDITOR 밖에서는 false다. 생성 코드가 현재 저장된 바이너리 에셋 그래프의 내용을 보증하지 않는다.
bool USynapseBossStateTreeTools::CreateDefaultBossStateTree()
{
#if WITH_EDITOR
	const FString PackageName = TEXT("/Game/_Assets/Synapse/Bosses/Demogorgon/AI/ST_Demogorgon");
	if (FPackageName::DoesPackageExist(PackageName))
	{
		UE_LOG(LogTemp, Warning, TEXT("StateTree already exists; preserving user edits: %s"), *PackageName);
		return false;
	}
	UPackage* Package = CreatePackage(*PackageName);
	UStateTree* Tree =
	    NewObject<UStateTree>(Package, TEXT("ST_Demogorgon"), RF_Public | RF_Standalone | RF_Transactional);
	UStateTreeEditorData* Data = NewObject<UStateTreeEditorData>(Tree, NAME_None, RF_Transactional);
	Tree->EditorData = Data;
	Data->Schema = NewObject<UStateTreeComponentSchema>(Data, NAME_None, RF_Transactional);
	Data->EditorSchema = NewObject<UStateTreeEditorSchema>(
	    Data, FStateTreeEditorModule::GetModule().GetEditorSchemaClass(UStateTreeComponentSchema::StaticClass()),
	    NAME_None, RF_Transactional);

	UStateTreeState& Root = Data->AddSubTree(TEXT("Demogorgon"));
	// &는 트리에 속한 실제 상태 객체의 별칭이다. 지역 변수 Root로 별도 상태 복사본을 만들지 않는다.
	auto AddPhase = [](UStateTreeState& Parent, const TCHAR* Name, ESynapseDemogorgonState Phase) -> UStateTreeState&
	{
		UStateTreeState& State = Parent.AddChildState(FName(Name));
		State.AddTask<FSynapseBossPhaseTask>().GetNode().Phase = Phase;
		return State;
	};
	auto Link = [](UStateTreeState& From, UStateTreeState& To,
	               EStateTreeTransitionTrigger Trigger =
	                   EStateTreeTransitionTrigger::OnStateSucceeded) -> FStateTreeTransition&
	{ return From.AddTransition(Trigger, EStateTreeTransitionType::GotoState, &To); };
	using S = ESynapseDemogorgonState;
	UStateTreeState& Idle = AddPhase(Root, TEXT("Idle - Wait For Encounter"), S::Idle);
	UStateTreeState& Combat = Root.AddChildState(TEXT("Combat"));
	UStateTreeState& Stalk = AddPhase(Combat, TEXT("Stalking - Select Attack"), S::Stalking);
	UStateTreeState& Dead = AddPhase(Root, TEXT("Dead"), S::Dead);
	Link(Idle, Stalk);
	// An invalid/cancelled encounter cannot leave a failed leaf with no route out.
	Link(Stalk, Idle, EStateTreeTransitionTrigger::OnStateFailed);

	// Priority is the order of these transitions in Stalking; editable in the asset.
	auto AddAttack = [&](const TCHAR* Name, std::initializer_list<S> Phases)
	// [&]는 외부 지역 변수들을 참조로 캡처한다. 이 생성 함수 안에서 즉시 사용하는 람다다.
	{
		UStateTreeState& Group = Combat.AddChildState(FName(Name));
		UStateTreeState* Previous = nullptr;
		for (S Phase : Phases)
		{
			UStateTreeState& State =
			    AddPhase(Group, *StaticEnum<S>()->GetNameStringByValue(static_cast<int64>(Phase)), Phase);
			if (Previous)
				Link(*Previous, State);
			Link(State, Stalk, EStateTreeTransitionTrigger::OnStateFailed);
			Previous = &State;
		}
		Link(*Previous, Stalk);
		auto& Transition = Link(Stalk, Group, EStateTreeTransitionTrigger::OnTick);
		auto& Check = Transition.AddConditionWithOuter<FSynapseBossCondition>(&Stalk).GetNode();
		Check.Check = ESynapseBossTreeCheck::AttackReady;
		Check.Attack = *Phases.begin();
	};
	AddAttack(TEXT("Burrow"), {S::BurrowEntering, S::BurrowUnderground, S::BurrowEmerging});
	AddAttack(TEXT("Ground Crack"), {S::GroundCrackWindUp, S::GroundCrackRecovery});
	AddAttack(TEXT("Ground Slam"), {S::GroundSlamWindUp, S::GroundSlamRecovery});
	AddAttack(TEXT("Ground Burst"), {S::GroundBurstWindUp, S::GroundBurstRecovery});
	AddAttack(TEXT("Melee"), {S::MeleeWindup, S::Recovering});
	AddAttack(TEXT("Pounce"), {S::Windup, S::Charging, S::Recovering});

	auto& Stop = Link(Root, Idle, EStateTreeTransitionTrigger::OnTick);
	Stop.Priority = EStateTreeTransitionPriority::High;
	Stop.AddConditionWithOuter<FSynapseBossCondition>(&Root).GetNode().Check = ESynapseBossTreeCheck::ShouldStop;
	auto& Death = Link(Root, Dead, EStateTreeTransitionTrigger::OnTick);
	Death.Priority = EStateTreeTransitionPriority::Critical;
	Death.AddConditionWithOuter<FSynapseBossCondition>(&Root).GetNode().Check = ESynapseBossTreeCheck::Defeated;

	FStateTreeCompilerLog Log;
	FStateTreeCompiler Compiler(Log);
	if (!Compiler.Compile(*Tree) || !Tree->IsReadyToRun())
	{
		Log.DumpToLog(LogTemp);
		return false;
	}
	FAssetRegistryModule::AssetCreated(Tree);
	Tree->MarkPackageDirty();
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	Args.SaveFlags = SAVE_NoError;
	const FString Filename =
	    FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	return UPackage::SavePackage(Package, Tree, *Filename, Args);
#else
	return false;
#endif
}