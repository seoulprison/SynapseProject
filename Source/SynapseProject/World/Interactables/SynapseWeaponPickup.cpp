// 파일 역할: 월드의 총 메시를 플레이어 장착 요청으로 전달한다. 장착 요청이 성공해야 바닥의 아이템을 제거한다.
#include "SynapseWeaponPickup.h"

#include "Components/StaticMeshComponent.h"
#include "Player/SynapseProjectCharacter.h"

// ==================================================
// 권총 아이템 기본 안내
// 부모 표시 기본값을 권총 이름과 획득 힌트로 지정한다.
// ==================================================
// 기능: 권총 아이템의 표시 이름과 획득 안내 문구를 설정한다.
ASynapseWeaponPickup::ASynapseWeaponPickup()
{
	InteractionDisplayName = NSLOCTEXT("SynapseInteraction", "M1911Name", "M1911 권총");
	InteractionHint = NSLOCTEXT("SynapseInteraction", "PickupHint", "[E] 획득");
}

// ==================================================
// 장착 요청과 월드 아이템 소비
// 메시 에셋을 플레이어에게 전달하고 요청 수락 후 물체를 제거한다.
// ==================================================
// 기능: 총 획득: 플레이어의 장착 요청이 성공한 경우에만 안내·충돌·외형을 숨기고 월드 아이템을 제거한다.
bool ASynapseWeaponPickup::Interact(AActor* InInteractor)
{
	if (!CanInteract(InInteractor))
	{
		return false;
	}

	// 두 지역 포인터는 기존 요청 캐릭터/아이템 메시를 빌려 쓴다. Cast가 실패하면 아래 IsValid가 걸러 준다.
	ASynapseProjectCharacter* Character = Cast<ASynapseProjectCharacter>(InInteractor);
	UStaticMeshComponent* PickupMesh = GetInteractableMesh();
	if (!IsValid(Character) || !IsValid(PickupMesh) || !Character->EquipGun(PickupMesh->GetStaticMesh()))
	{
		return false;
	}

	// EquipGun의 성공은 장착 요청 수락이다. 몽타주가 있으면 실제 부착은 이후 notify/종료 콜백에서 확정된다.
	SetInteractionPromptVisible(false);
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	Destroy();
	return true;
}