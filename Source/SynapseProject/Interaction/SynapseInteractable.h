// 파일 역할: 상호작용 가능 여부·실행·안내 표시의 공통 약속. 플레이어는 대상의 구체적인 NPC/아이템 종류를 몰라도
// 인터페이스로 요청할 수 있다./ 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수
// 있다.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SynapseInteractable.generated.h"

class AActor;

// ==================================================
// 엔진 반영용 인터페이스 타입
// Unreal 타입 정보가 인식할 U 래퍼를 선언한다.
// ==================================================
// 언리얼이 이 인터페이스를 인식하기 위한 클래스
// U 쪽은 엔진 타입 정보, I 쪽은 실제 C++ 호출 계약이다. 이 둘을 두 개의 게임플레이 액터로 생성하는 구조가 아니다.
// BlueprintType은 BP에서 타입으로 쓸 수 있게 하고 NotBlueprintable은 BP만으로 이 인터페이스를 구현하지 못하게 한다.
UINTERFACE(BlueprintType, NotBlueprintable)
class SYNAPSEPROJECT_API USynapseInteractable : public UInterface
{
	GENERATED_BODY()
};

// ==================================================
// 대상이 구현할 C++ 호출 계약
// 가능 여부·실행·선택 안내를 인터페이스 포인터로 요청하도록 선언한다.
// ==================================================
// 상호작용 대상이 구현해야 하는 기능
// NPC 계열과 ASynapseInteractableActor가 구현한다. 검색 컴포넌트는 구체 클래스 대신 I 인터페이스 포인터로 요청한다.
class SYNAPSEPROJECT_API ISynapseInteractable
{
	GENERATED_BODY()

public:
	// 이 Actor가 지금 상호작용할 수 있는가?
	//  = 0은 순수 가상 함수다. 실제 대상 클래스가 구현해야 하며 const는 대상 상태를 바꾸지 않는 조회 계약이다.
	//  InInteractor는 요청 액터를 빌려 받은 포인터다. 이 인터페이스가 액터를 생성하거나 소유하지 않는다.
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	virtual bool CanInteract(AActor* InInteractor) const = 0;

	// 상호작용을 실행하고 처리 여부를 반환
	// BlueprintCallable은 호출 허용 메타데이터다. 실제 C++ 호출은 InteractionComponent::TryInteract에서 확인된다.
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	virtual bool Interact(AActor* InInteractor) = 0;

	// 화면 안내가 필요한 대상만 재정의한다.
	// 기본 구현이 비어 있으므로 안내 위젯이 없는 구현체도 같은 계약을 사용할 수 있다.
	virtual void SetInteractionPromptVisible(bool bVisible) {}
};