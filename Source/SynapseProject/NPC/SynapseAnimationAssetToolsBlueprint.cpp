// 파일 역할: 블루프린트 배치 액터 교체·그래프 검사·이동 입력 보정 도구. 에디터 전용 변경은 저장과 별개다.
// 학습 안내: 애니메이션·블루프린트·내비·시험 입력 보조 함수들을 제공하는 정적 함수 모음이다.
// 연결해서 읽기: 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// 구분할 점: WITH_EDITOR 구간과 런타임 함수를 구분한다. MarkPackageDirty는 변경 표시이며 디스크 저장이 아니다.
// 구현 읽기: BP 그래프 전용 cpp: 기존 액터 교체, 그래프 조회, 입력 핀 연결/기본값 수정을 에디터 API로 수행한다.
// 구현 읽기: NewObject로 만드는 그래프 노드의 Outer는 Graph다. 반환 포인터를 얻었다고 호출자가 delete하는 객체가
// 아니다. 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새
// 객체를 만들지 않는다.

#include "SynapseAnimationAssetTools.h"
#if WITH_EDITOR
#include "Animation/AnimBlueprint.h"
#include "ActorFactories/ActorFactoryBlueprint.h"
#include "AssetRegistry/AssetData.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_VariableGet.h"
#include "K2Node_CallFunction.h"
#include "Kismet/KismetMathLibrary.h"
#include "Player/SynapseProjectCharacter.h"
#include "K2Node_CallParentFunction.h"
#include "EdGraph/EdGraphSchema.h"
#endif

// ==================================================
// 에디터 액터 교체
// 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// ==================================================
// 기능: 에디터 도구: 배치 액터를 블루프린트로 교체하되 외형의 월드 변환·이름·폴더·태그를 보존한다. 부모와 메시의 상대
// 변환 차이도 보정한다.
AActor* USynapseAnimationAssetTools::ReplacePlacedActor(AActor* Previous, UObject* BlueprintAsset)
{
#if WITH_EDITOR
	UBlueprint* Blueprint = Cast<UBlueprint>(BlueprintAsset);
	if (!IsValid(Previous) || !Blueprint || !Blueprint->GeneratedClass)
	{
		return nullptr;
	}
	USkeletalMeshComponent* OldMesh = Previous->FindComponentByClass<USkeletalMeshComponent>();
	const FTransform VisualTransform = OldMesh ? OldMesh->GetComponentTransform() : Previous->GetActorTransform();
	const FString Label = Previous->GetActorLabel();
	const FName Folder = Previous->GetFolderPath();
	const TArray<FName> Tags = Previous->Tags;
	// 학습 포인트: UObject 생성: NewObject로 만든 factory다. 일반 C++ new/delete와 달리 UObject 생성·GC 경로를 따른다.
	UActorFactoryBlueprint* Factory = NewObject<UActorFactoryBlueprint>();
	TArray<AActor*> Replacements;
	UEditorActorSubsystem::ReplaceActors(Factory, FAssetData(Blueprint), {Previous}, &Replacements, false);
	if (Replacements.Num() != 1)
	{
		return nullptr;
	}
	AActor* Result = Replacements[0];
	if (USkeletalMeshComponent* Mesh = Result->FindComponentByClass<USkeletalMeshComponent>())
	{
		const FTransform Relative = Mesh->GetComponentTransform().GetRelativeTransform(Result->GetActorTransform());
		Result->SetActorTransform(Relative.Inverse() * VisualTransform);
	}
	Result->SetActorLabel(Label);
	Result->SetFolderPath(Folder);
	Result->Tags = Tags;
	// 학습 포인트: 저장 경계: 패키지가 수정되었다고 표시할 뿐 여기서 디스크 저장까지 수행하지 않는다.
	Result->MarkPackageDirty();
	return Result;
#else
	return nullptr;
#endif
}

// ==================================================
// 그래프 조회와 재장전 게이트
// BP 노드·핀 연결을 읽고 지정된 스프린트 조건에 재장전 검사 연결을 구성한다.
// ==================================================
// 기능: 읽기 도구: 블루프린트의 그래프·노드·핀 기본값과 연결을 문자열로 모은다. 그래프를 수정하지 않는다.
FString USynapseAnimationAssetTools::InspectBlueprintGraph(UObject* BlueprintAsset)
{
	FString Result;
#if WITH_EDITOR
	if (UBlueprint* Blueprint = Cast<UBlueprint>(BlueprintAsset))
	{
		TArray<UEdGraph*> Graphs;
		Blueprint->GetAllGraphs(Graphs);
		for (UEdGraph* Graph : Graphs)
		{
			for (UEdGraphNode* Node : Graph->Nodes)
			{
				Result += Graph->GetName() + TEXT(" | ") + Node->GetName() + TEXT(" | ") +
				          Node->GetNodeTitle(ENodeTitleType::FullTitle).ToString() + TEXT("\n");
				for (UEdGraphPin* Pin : Node->Pins)
				{
					Result += FString::Printf(TEXT("  %s %s [%s] default=%s orphan=%d -> "),
					                          Pin->Direction == EGPD_Input ? TEXT("IN") : TEXT("OUT"),
					                          *Pin->PinName.ToString(), *Pin->PinType.PinCategory.ToString(),
					                          *Pin->DefaultValue, Pin->bOrphanedPin);
					for (UEdGraphPin* Link : Pin->LinkedTo)
					{
						Result += Link->GetOwningNode()->GetName() + TEXT(".") + Link->PinName.ToString() + TEXT(" ");
					}
					Result += TEXT("\n");
				}
			}
		}
	}
#endif
	return Result;
}

bool USynapseAnimationAssetTools::ConfigureReloadSprintGate(UObject* BlueprintAsset)
{
#if WITH_EDITOR
	UBlueprint* BP = Cast<UBlueprint>(BlueprintAsset);
	if (!BP ||
	    BP->GetPathName() != TEXT("/Game/_Assets/Synapse/Characters/HanSora/GAS/BP_HanSoraMovement_GAS.BP_HanSoraMovement_GAS"))
		return false;
	TArray<UEdGraph*> Graphs;
	BP->GetAllGraphs(Graphs);
	for (UEdGraph* Graph : Graphs)
	{
		if (Graph->GetFName() != TEXT("CanSprint"))
			continue;
		UEdGraphPin* Result = nullptr;
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			if (Node->GetFName() == TEXT("ReloadSprintState"))
			{
				auto* Existing = CastChecked<UK2Node_VariableGet>(Node);
				Existing->Modify();
				Existing->VariableReference.SetSelfMember(TEXT("bIsReloading"));
				Existing->ReconstructNode();
				FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
				return true;
			}
			if (Node->GetFName() == TEXT("K2Node_FunctionResult_0"))
				Result = Node->FindPin(TEXT("ReturnValue"), EGPD_Input);
		}
		if (!Result || Result->LinkedTo.Num() != 1)
			return false;
		UEdGraphPin* Original = Result->LinkedTo[0];
		BP->Modify();
		Graph->Modify();
		Result->GetOwningNode()->Modify();
		auto* Reload = NewObject<UK2Node_VariableGet>(Graph, TEXT("ReloadSprintState"));
		Graph->AddNode(Reload, false, false);
		Reload->VariableReference.SetSelfMember(TEXT("bIsReloading"));
		Reload->CreateNewGuid();
		Reload->AllocateDefaultPins();
		Reload->NodePosX = 600;
		Reload->NodePosY = 500;
		auto AddCall = [Graph](const TCHAR* Name, const TCHAR* Function, int32 X)
		{
			auto* Node = NewObject<UK2Node_CallFunction>(Graph, FName(Name));
			Graph->AddNode(Node, false, false);
			Node->SetFromFunction(UKismetMathLibrary::StaticClass()->FindFunctionByName(FName(Function)));
			Node->CreateNewGuid();
			Node->AllocateDefaultPins();
			Node->NodePosX = X;
			Node->NodePosY = 500;
			return Node;
		};
		auto* Not = AddCall(TEXT("ReloadSprintAllowed"), TEXT("Not_PreBool"), 850);
		auto* And = AddCall(TEXT("ReloadSprintGate"), TEXT("BooleanAND"), 1100);
		const UEdGraphSchema* Schema = Graph->GetSchema();
		Result->BreakAllPinLinks();
		const bool bConnected =
		    Schema->TryCreateConnection(Reload->FindPinChecked(TEXT("bIsReloading")), Not->FindPinChecked(TEXT("A"))) &&
		    Schema->TryCreateConnection(Not->FindPinChecked(TEXT("ReturnValue")), And->FindPinChecked(TEXT("B"))) &&
		    Schema->TryCreateConnection(Original, And->FindPinChecked(TEXT("A"))) &&
		    Schema->TryCreateConnection(And->FindPinChecked(TEXT("ReturnValue")), Result);
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
		return bConnected;
	}
#endif
	return false;
}

// ==================================================
// 입력 핀 복구와 기본값 수정
// 대상 BP의 부모 호출 입력 연결을 보완하고 연결되지 않은 핀의 기본값을 수정한다.
// ==================================================
// 기능: 에디터 보정: 지정된 이동 모드 블루프린트 경로만 대상으로 함수 입력과 부모 호출의 미연결 핀을 연결한다. 성공한
// 연결 수를 반환한다.
int32 USynapseAnimationAssetTools::RepairSampleMoverInputs(UObject* BlueprintAsset)
{
	int32 Count = 0;
#if WITH_EDITOR
	UBlueprint* BP = Cast<UBlueprint>(BlueprintAsset);
	if (!BP || !BP->GetPathName().StartsWith(TEXT("/Game/_Assets/Blueprints/MovementModes/BP_MovementMode_")))
	{
		return 0;
	}
	BP->Modify();
	TArray<UEdGraph*> Graphs;
	BP->GetAllGraphs(Graphs);
	for (UEdGraph* Graph : Graphs)
	{
		UK2Node_FunctionEntry* Entry = nullptr;
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			if (auto* E = Cast<UK2Node_FunctionEntry>(Node))
			{
				Entry = E;
			}
		}
		if (!Entry)
		{
			continue;
		}
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			if (auto* Parent = Cast<UK2Node_CallParentFunction>(Node))
			{
				for (const FName PinName : {FName(TEXT("SimContext")), FName(TEXT("DesiredFacing"))})
				{
					UEdGraphPin* Input = Parent->FindPin(PinName, EGPD_Input);
					UEdGraphPin* Output = Entry->FindPin(PinName, EGPD_Output);
					if (Input && Output && Input->LinkedTo.IsEmpty())
					{
						Parent->Modify();
						Entry->Modify();
						if (Graph->GetSchema()->TryCreateConnection(Output, Input))
						{
							++Count;
						}
					}
				}
			}
		}
	}
	if (Count)
	{
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	}
#endif
	return Count;
}

// 기능: 에디터 도구: 지정한 그래프·노드의 미연결 입력 핀 기본값만 변경한다. 이미 연결된 핀은 거절하고 저장 여부와
// 별개로 변경 표시를 남긴다.
bool USynapseAnimationAssetTools::SetBlueprintInputDefault(UObject* Asset, FName GraphName, FName NodeName,
                                                           FName PinName, const FString& Value)
{
#if WITH_EDITOR
	UBlueprint* BP = Cast<UBlueprint>(Asset);
	if (!BP)
	{
		return false;
	}
	TArray<UEdGraph*> Graphs;
	BP->GetAllGraphs(Graphs);
	for (UEdGraph* Graph : Graphs)
	{
		if (Graph->GetFName() == GraphName)
		{
			for (UEdGraphNode* Node : Graph->Nodes)
			{
				if (Node && Node->GetFName() == NodeName)
				{
					if (UEdGraphPin* Pin = Node->FindPin(PinName, EGPD_Input))
					{
						if (Pin->LinkedTo.Num())
						{
							return false;
						}
						BP->Modify();
						Node->Modify();
						Graph->GetSchema()->TrySetDefaultValue(*Pin, Value);
						FBlueprintEditorUtils::MarkBlueprintAsModified(BP);
						return Pin->DefaultValue == Value;
					}
				}
			}
		}
	}
#endif
	return false;
}