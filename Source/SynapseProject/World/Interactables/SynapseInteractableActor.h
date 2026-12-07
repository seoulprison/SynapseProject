// 파일 역할: 상호작용 물체의 기본 메시·충돌·안내를 제공한다. 회복 아이템과 무기 아이템은 이를 상속하여 실행 내용을
// 확장한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/SynapseInteractable.h"
#include "SynapseInteractableActor.generated.h"

class UStaticMeshComponent;
class UWidgetComponent;

// Actor 수명/월드 기능을 상속하고 I 인터페이스의 계약을 구현한다. 두 부모가 별개의 아이템 객체를 뜻하지 않는다.
UCLASS(Blueprintable)
class SYNAPSEPROJECT_API ASynapseInteractableActor : public AActor, public ISynapseInteractable
{
	GENERATED_BODY()

public:
	// ── 기본 물체 구성과 인터페이스 구현 ──
	ASynapseInteractableActor();

	// 상호작용 허용 검사: 활성 상태이며 유효한 다른 액터가 요청했는지 확인한다.
	virtual bool CanInteract(AActor* InInteractor) const override;
	// 기본 실행: 조건을 확인한 뒤 화면과 로그에 요청을 표시한다. 실제 아이템 기능은 자식 클래스에서 확장한다.
	virtual bool Interact(AActor* InInteractor) override;
	// 안내 표시: 클래스 기본값의 이름·힌트를 위젯에 전달하고 표시 여부를 변경한다.
	virtual void SetInteractionPromptVisible(bool bVisible) override;

protected:
	// 기존 메시 컴포넌트 포인터를 반환한다. 호출자는 소유권을 얻거나 delete하지 않는다.
	UStaticMeshComponent* GetInteractableMesh() const { return InteractableMesh; }

protected:
	// ── 생성자가 만든 컴포넌트와 표시 설정 ──
	// TObjectPtr는 UPROPERTY 멤버로 추적된다. 이름/힌트 FText는 포인터가 아닌 표시 문자열 값이다.
	// 이 물체의 외형
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Componenets", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> InteractableMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> InteractionPromptComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Interaction")
	FText InteractionDisplayName;

	UPROPERTY(EditDefaultsOnly, Category = "Interaction")
	FText InteractionHint;
	// 표시 함수는 현재 인스턴스 대신 GetClass()->GetDefaultObject의 이름/힌트를 읽는다는 점을 cpp에서 확인한다.

	// 에디터에서 물체별로 상호작용 허용 여부 설정
	UPROPERTY(EditAnywhere, Category = "Interaction")
	bool bInteractionEnabled = true;
};