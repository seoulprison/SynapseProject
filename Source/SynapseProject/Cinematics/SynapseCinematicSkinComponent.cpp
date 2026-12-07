// 파일 역할: 컷신 MetaHuman 얼굴의 머리/목 월드 위치를 피부 마스크 재질에 전달한다.
#include "Cinematics/SynapseCinematicSkinComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

USynapseCinematicSkinComponent::USynapseCinematicSkinComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	bTickInEditor = true;
}

// 기능: 외형 등록 시 얼굴 컴포넌트 참조를 다시 찾아 마스크 값을 갱신한다.
void USynapseCinematicSkinComponent::OnRegister()
{
	Super::OnRegister();
	FaceComponent = nullptr;
	UpdateSkinMask();
}

// 기능: 얼굴 포즈 갱신 뒤 피부 마스크의 월드 위치 값을 갱신한다.
void USynapseCinematicSkinComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                                   FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateSkinMask();
}

// 기능: 대상 얼굴 재질만 찾아 현재 머리/목 뼈 위치를 동적 재질 파라미터에 반영한다.
void USynapseCinematicSkinComponent::UpdateSkinMask()
{
	if (!GetOwner())
		return;
	if (!FaceComponent)
	{
		TInlineComponentArray<USkeletalMeshComponent*> Components;
		GetOwner()->GetComponents(Components);
		for (USkeletalMeshComponent* Component : Components)
		{
			if (Component->GetFName() == TEXT("Face"))
			{
				FaceComponent = Component;
				AddTickPrerequisiteComponent(Component);
				break;
			}
		}
	}
	if (!FaceComponent || !FaceComponent->GetSkeletalMeshAsset())
		return;
	const FVector Head = FaceComponent->GetSocketLocation(TEXT("head"));
	const FVector Neck = FaceComponent->GetSocketLocation(TEXT("neck_02"));
	for (int32 Index = 0; Index < FaceComponent->GetNumMaterials(); ++Index)
	{
		UMaterialInterface* Material = FaceComponent->GetMaterial(Index);
		if (Material && Material->GetMaterial()->GetFName() == TEXT("M_ClientFace_BakedCovered"))
		{
			UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Material);
			if (!Dynamic)
				Dynamic = FaceComponent->CreateDynamicMaterialInstance(Index);
			if (!Dynamic)
				continue;
			Dynamic->SetVectorParameterValue(TEXT("ClientHeadWS"), FLinearColor(Head));
			Dynamic->SetVectorParameterValue(TEXT("ClientNeckWS"), FLinearColor(Neck));
		}
	}
}