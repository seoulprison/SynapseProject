// 파일 역할: 살아 있고 체력이 부족한 대상만 획득 가능한 회복 아이템. 실제 회복에 성공했을 때만 소모한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
#pragma once

#include "CoreMinimal.h"
#include "World/Interactables/SynapseInteractableActor.h"
#include "SynapseHealthPickup.generated.h"

// ==================================================
// 회복 아이템 계약과 상태
// 허용·실행 함수와 회복량·소비 플래그를 선언한다.
// ==================================================
// 부모가 메시/안내/공통 조건을 담당하고 이 클래스는 HealthComponent에 실제 회복 요청을 전달한다.
UCLASS(Blueprintable)
class SYNAPSEPROJECT_API ASynapseHealthPickup : public ASynapseInteractableActor
{
	GENERATED_BODY()

public:
	// 회복 아이템 조건: 미사용 상태이고 살아 있으며 체력이 가득 차지 않은 대상만 허용한다. 회복량도 유효한 양수여야
	// 한다.
	virtual bool CanInteract(AActor* InInteractor) const override;
	// 회복 실행: 먼저 사용 중 표시로 중복 호출을 막는다. 실제 회복량이 있을 때만 충돌을 끄고 아이템을 제거한다.
	virtual bool Interact(AActor* InInteractor) override;

private:
	// 회복량과 소비 상태는 값 멤버다. 요청 액터의 체력 포인터는 cpp에서 잠시 조회하고 보관하지 않는다.
	// 아이템 하나가 회복시키는 체력
	UPROPERTY(EditAnywhere, Category = "Health", meta = (ClampMin = "0.0"))
	float HealAmount = 25.0f;

	// 같은 아이템이 여러 번 사용되는 것을 막는다.
	bool bConsumed = false;
};