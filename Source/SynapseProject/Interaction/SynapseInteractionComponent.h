// 파일 역할: 아이템과 NPC를 주변 구체에서 찾고 장애물·인터페이스 조건을 검사한다. 안내 표시는 타이머, 실제 실행은 입력
// 시 요청으로 처리한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "SynapseInteractionComponent.generated.h"

// 공통 플레이어 생성자가 기본 하위 객체로 만든다. UActorComponent의 Owner는 플레이어 Pawn이며 this는 컴포넌트다.
// BlueprintSpawnableComponent는 BP에서 컴포넌트로 추가할 수 있게 한다. 실제 추가 여부는 BP 확인이 필요하다.
UCLASS(ClassGroup = (Synapse), meta = (BlueprintSpawnableComponent))
class SYNAPSEPROJECT_API USynapseInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// ── 생성과 입력에서 실행할 공개 요청 ──
	USynapseInteractionComponent();

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	// 상호작용 실행: 입력 순간 대상을 다시 검사한 뒤 인터페이스의 Interact를 호출하고 성공 여부를 반환한다.
	bool TryInteract();

protected:
	// 시작: 0.1초마다 안내 대상 탐색을 실행하는 반복 타이머를 등록한다.
	virtual void BeginPlay() override;

	// 종료: 안내 타이머를 해제하고 마지막 대상의 안내를 숨긴 뒤 약한 참조를 비운다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// ── 탐색 설정과 현재 안내 상태 ──
	// 거리들은 값이고 FTimerHandle은 예약 식별자다. CurrentPromptActor만 대상 UObject를 약하게 가리킨다.
	// 카메라에서 대상을 찾기 위한 탐색 길이
	UPROPERTY(EditAnywhere, Category = "Interaction", meta = (ClampMin = "1.0", Units = "cm"))
	float TraceDistance = 1000.0f;

	// 시야로 선택하는 기타 대상의 허용 거리. NPC와 아이템 범위는 캐릭터의 InteractionSphere 반경으로 조절한다.
	UPROPERTY(EditAnywhere, Category = "Interaction", meta = (ClampMin = "1.0", Units = "cm"))
	float MaxInteractionDistance = 250.0f;

	// 상호작용 가능한 대상을 찾는다. 없으면 nullptr를 반환한다.
	//  주변 구체에 겹친 NPC/아이템 중 가려지지 않은 가장 가까운 대상을 찾는다.
	AActor* FindInteractionTarget() const;

	// 주기적인 대상 검사를 제어할 타이머.
	FTimerHandle InteractionPromptTimer;

	// 현재 안내를 표시하고 있는 상호작용 대상
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> CurrentPromptActor;
	// 약한 참조는 아이템 Destroy/액터 수명 종료를 막지 않는다. 사용할 때 Get()과 타입 검사로 유효성을 확인한다.

	// 대상을 확인하고 안내를 갱신한다.
	//  안내 갱신: 선택 대상이 바뀔 때만 이전 안내를 숨기고 새 안내를 표시한다.
	void UpdateInteractionPrompt();
};