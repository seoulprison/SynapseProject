// 파일 역할: 월드의 총 메시를 플레이어 장착 요청으로 전달한다. 장착 요청이 성공해야 바닥의 아이템을 제거한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
#pragma once

#include "CoreMinimal.h"
#include "World/Interactables/SynapseInteractableActor.h"
#include "SynapseWeaponPickup.generated.h"

// ==================================================
// 권총 획득의 설정과 계약
// 기본 안내 설정과 플레이어 장착 요청으로 이어지는 실행을 선언한다.
// ==================================================
// 부모의 메시 에셋을 공통 플레이어 EquipGun에 전달하는 물체다. 별도의 무기 Actor를 손에 부착하지 않는다.
UCLASS(Blueprintable)
class SYNAPSEPROJECT_API ASynapseWeaponPickup : public ASynapseInteractableActor
{
	GENERATED_BODY()

public:
	// 생성자는 표시 기본값, Interact는 실제 전달/소비를 담당한다. 부모의 CanInteract도 사용한다.
	ASynapseWeaponPickup();
	// 총 획득: 플레이어의 장착 요청이 성공한 경우에만 안내·충돌·외형을 숨기고 월드 아이템을 제거한다.
	virtual bool Interact(AActor* InInteractor) override;
};