// 파일 역할: 장애물 지형에서 파쿠르용 난간 변환을 읽고 캐릭터의 traversal 허용 조건을 제공한다.
#include "SynapseTraversalLibrary.h"
#include "Components/PrimitiveComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"
#include "UObject/Stack.h"

namespace
{
	// UserDefinedStruct 필드 뒤의 GUID는 에디터가 붙인다. 이름 앞부분과 타입을 모두 검사한다.
	template <class PropertyType> PropertyType* Field(UScriptStruct* Struct, const TCHAR* Name)
	{
		for (TFieldIterator<FProperty> It(Struct); It; ++It)
		{
			if (It->GetName().StartsWith(FString(Name) + TEXT("_")))
				return CastField<PropertyType>(*It);
		}
		return nullptr;
	}

	void CalculateLedges(UPrimitiveComponent* Component, const FVector& Hit, const FVector& Actor,
	                     UScriptStruct* Struct, void* Data)
	{
		FBoolProperty* HasFront = Field<FBoolProperty>(Struct, TEXT("HasFrontLedge"));
		FBoolProperty* HasBack = Field<FBoolProperty>(Struct, TEXT("HasBackLedge"));
		FStructProperty* Front = Field<FStructProperty>(Struct, TEXT("FrontLedgeLocation"));
		FStructProperty* FrontNormal = Field<FStructProperty>(Struct, TEXT("FrontLedgeNormal"));
		FStructProperty* Back = Field<FStructProperty>(Struct, TEXT("BackLedgeLocation"));
		FStructProperty* BackNormal = Field<FStructProperty>(Struct, TEXT("BackLedgeNormal"));
		if (!HasFront || !HasBack || !Front || !FrontNormal || !Back || !BackNormal)
			return;
		for (FStructProperty* Property : {Front, FrontNormal, Back, BackNormal})
			if (Property->Struct != TBaseStructure<FVector>::Get())
				return;
		HasFront->SetPropertyValue_InContainer(Data, false);
		HasBack->SetPropertyValue_InContainer(Data, false);
		if (!IsValid(Component) || !Component->ComponentHasTag(TEXT("SynapseParkour")) ||
		    Component->Mobility != EComponentMobility::Static || Component->ComponentHasTag(TEXT("SynapseNoParkour")) ||
		    Component->GetOwner()->ActorHasTag(TEXT("SynapseNoParkour")) ||
		    !USynapseTraversalLibrary::IsTraversalAllowed(Component))
			return;

		const FVector Direction = (Hit - Actor).GetSafeNormal2D();
		if (Direction.IsNearlyZero())
			return;
		const FVector Side(-Direction.Y, Direction.X, 0);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SynapseParkourSurface), true);
		// 이 메시만 검사한다. 물/뒤쪽 건물의 윗면을 현재 장애물로 오인하지 않는다.
		auto TopAt = [&](const FVector& XY, FHitResult& Result)
		{
			return Component->LineTraceComponent(Result, FVector(XY.X, XY.Y, Actor.Z + 160.f),
			                                     FVector(XY.X, XY.Y, Actor.Z - 55.f), Params) &&
			       Result.ImpactNormal.Z >= .75f;
		};
		FHitResult Top, Left, Right;
		bool bFoundTop = false;
		// 배럴/파손된 벽의 가장자리에서는 옆 표본이 곡면에 닿을 수 있다.
		// 폭·경사 기준을 낮추지 않고 안쪽으로 최대 52cm까지만 평평한 윗면을 찾는다.
		for (float Inset = 12.f; Inset <= 52.f; Inset += 10.f)
		{
			const FVector Inside = Hit + Direction * Inset;
			if (TopAt(Inside, Top) && TopAt(Inside + Side * 25.f, Left) && TopAt(Inside - Side * 25.f, Right) &&
			    FMath::Abs(Left.ImpactPoint.Z - Top.ImpactPoint.Z) <= 12.f &&
			    FMath::Abs(Right.ImpactPoint.Z - Top.ImpactPoint.Z) <= 12.f)
			{
				bFoundTop = true;
				break;
			}
		}
		if (!bFoundTop)
			return;
		// ActorLocation은 샘플 캐릭터 캡슐 중심이다. 너무 낮은 단차/높은 벽은 기본 점프에 넘긴다.
		const float ApproxHeight = Top.ImpactPoint.Z - (Actor.Z - 88.f);
		if (ApproxHeight < 40.f || ApproxHeight > 235.f)
			return;
		const FVector FrontPoint(Hit.X, Hit.Y, Top.ImpactPoint.Z);
		*Front->ContainerPtrToValuePtr<FVector>(Data) = FrontPoint;
		*FrontNormal->ContainerPtrToValuePtr<FVector>(Data) = -Direction;
		HasFront->SetPropertyValue_InContainer(Data, true);

		// 넓은 지붕은 올라서기만 허용한다. 얇은 장애물은 뒤 모서리도 제공하여 넘기기를 고른다.
		// 뒤쪽 탐색은 최대 30회와 경계 보정 6회다. Tick/맵 전체 순회가 없다.
		for (float Depth = 22.f; Depth <= 300.f; Depth += 10.f)
		{
			FHitResult Next;
			if (!TopAt(Hit + Direction * Depth, Next) || FMath::Abs(Next.ImpactPoint.Z - Top.ImpactPoint.Z) > 20.f)
			{
				if (Depth >= 42.f)
				{
					// 모서리를 안쪽으로 추정하면 착지 캡슐이 장애물에 몇 cm 겹쳐 넘기가 탈락한다.
					// 실제 윗면의 마지막 지점을 좁혀 바깥쪽 경계 + 0.5cm를 전달한다.
					float InsideDepth = Depth - 10.f, OutsideDepth = Depth;
					for (int32 Refine = 0; Refine < 6; ++Refine)
					{
						const float Mid = (InsideDepth + OutsideDepth) * .5f;
						FHitResult Boundary;
						if (TopAt(Hit + Direction * Mid, Boundary) &&
						    FMath::Abs(Boundary.ImpactPoint.Z - Top.ImpactPoint.Z) <= 20.f)
							InsideDepth = Mid;
						else
							OutsideDepth = Mid;
					}
					*Back->ContainerPtrToValuePtr<FVector>(Data) = FrontPoint + Direction * (OutsideDepth + .5f);
					*BackNormal->ContainerPtrToValuePtr<FVector>(Data) = Direction;
					HasBack->SetPropertyValue_InContainer(Data, true);
				}
				break;
			}
		}
	}
}

void USynapseTraversalLibrary::GetGeometryLedgeTransforms(UPrimitiveComponent*, FVector, FVector, int32&)
{
	checkNoEntry(); // 실제 BP 호출은 아래 CustomThunk가 구조체 참조를 읽는다.
}

bool USynapseTraversalLibrary::IsTraversalAllowed(const UObject* WorldContextObject)
{
	if (!IsValid(WorldContextObject) || !WorldContextObject->GetWorld())
		return false;
	const FString MapName = UGameplayStatics::GetCurrentLevelName(WorldContextObject, true);
	// 현재 거점 맵은 Lvl_DormSlum이다. 향후 SlumBase라는 이름으로 바꿔도 제외한다.
	return !MapName.Equals(TEXT("Lvl_DormSlum"), ESearchCase::IgnoreCase) &&
	       !MapName.Equals(TEXT("SlumBase"), ESearchCase::IgnoreCase);
}

DEFINE_FUNCTION(USynapseTraversalLibrary::execGetGeometryLedgeTransforms)
{
	P_GET_OBJECT(UPrimitiveComponent, HitComponent);
	P_GET_STRUCT(FVector, HitLocation);
	P_GET_STRUCT(FVector, ActorLocation);
	Stack.MostRecentProperty = nullptr;
	Stack.StepCompiledIn<FStructProperty>(nullptr);
	FStructProperty* Property = CastField<FStructProperty>(Stack.MostRecentProperty);
	void* Address = Stack.MostRecentPropertyAddress;
	P_FINISH;
	P_NATIVE_BEGIN;
	if (Property && Address)
		CalculateLedges(HitComponent, HitLocation, ActorLocation, Property->Struct, Address);
	P_NATIVE_END;
}