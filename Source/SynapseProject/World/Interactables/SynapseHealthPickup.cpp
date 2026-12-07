// 파일 역할: 살아 있고 체력이 부족한 대상만 획득 가능한 회복 아이템. 실제 회복에 성공했을 때만 소모한다.
#include "SynapseHealthPickup.h"

#include "Components/SynapseHealthComponent.h"

// ==================================================
// 회복 아이템 허용 조건
// 소비 상태·회복량·생존·부족한 체력 검사를 부모 조건에 추가한다.
// ==================================================
// 기능: 회복 아이템 조건: 미사용 상태이고 살아 있으며 체력이 가득 차지 않은 대상만 허용한다. 회복량도 유효한 양수여야
// 한다.
bool ASynapseHealthPickup::CanInteract(AActor* InInteractor) const
{
	if (bConsumed || !Super::CanInteract(InInteractor) || !FMath::IsFinite(HealAmount) || HealAmount <= 0.0f)
	{
		return false;
	}

	// 부모 조건을 통과한 요청 액터에서 기존 체력을 읽는다. const 포인터이므로 CanInteract는 회복시키지 않는다.
	const USynapseHealthComponent* HealthComponent = InInteractor->FindComponentByClass<USynapseHealthComponent>();

	return IsValid(HealthComponent) && HealthComponent->GetCurrentHealth() > 0.0f &&
	       HealthComponent->GetHealthRatio() < 1.0f;
}

// ==================================================
// 실제 회복과 아이템 소비
// 중복 사용을 먼저 막고 실제 회복량이 있을 때만 물체를 제거한다.
// ==================================================
// 기능: 회복 실행: 먼저 사용 중 표시로 중복 호출을 막는다. 실제 회복량이 있을 때만 충돌을 끄고 아이템을 제거한다.
bool ASynapseHealthPickup::Interact(AActor* InInteractor)
{
	if (!CanInteract(InInteractor))
	{
		return false;
	}

	// 실행 단계에서는 수정 가능한 체력 포인터가 필요하다. 액터가 가진 컴포넌트이며 아이템이 소유하지 않는다.
	USynapseHealthComponent* HealthComponent = InInteractor->FindComponentByClass<USynapseHealthComponent>();

	if (!IsValid(HealthComponent))
	{
		return false;
	}

	// 회복 이벤트 처리 중에도 중복 사용되지 않게 먼저 표시한다.
	bConsumed = true;

	const float ActualHealing = HealthComponent->Heal(HealAmount);

	if (ActualHealing <= 0.0f)
	{
		bConsumed = false;
		return false;
	}

	SetActorEnableCollision(false);
	// Actor 제거를 월드에 요청한다. UObject 메모리를 C++ delete로 직접 해제하는 코드가 아니다.
	Destroy();

	return true;
}