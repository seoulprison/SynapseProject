// 파일 역할: 상호작용 대상 이름과 조작 키 힌트를 표시한다. 대상 탐색은 상호작용 컴포넌트, 표시 요청은 대상 액터가
// 담당한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SynapseInteractionPromptWidget.generated.h"

class UTextBlock; // UTextBlock이라는 클래스가 있다라는 사실만 미리 알려주는 전방선언.

// ==================================================
// 이름·힌트 표시 인터페이스
// 외부 텍스트 요청과 초기화 진입점·재사용할 자식 위젯 참조를 선언한다.
// ==================================================
// 대상 액터의 WidgetComponent가 생성/관리한다. InteractionComponent는 대상 액터를 통해 이 UI를 표시한다.
UCLASS()
class SYNAPSEPROJECT_API USynapseInteractionPromptWidget
    : public UUserWidget // 언리얼의 위젯 기본 클래스를 상속, 기존 대화 위젯과 같은 종류이지만 별개의 화면요소가 된다.
{
	GENERATED_BODY()

public:
	// 안내에 표시할 대상 이름을 변경한다.
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	// 외부에서 이름을 전달할 수 있도록 만드는 함수
	//  안내 위젯의 대상 이름을 갱신한다.
	void SetTargetName(const FText& InName);

	// 대상에 맞는 조작 안내를 변경한다. 예: [E] 대화, [E] 획득
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	// 상호작용 키 안내 문구를 갱신한다.
	void SetHintText(const FText& InHint);

protected:
	// 위젯이 초기화될 때 이름과 조작 안내를 구성한다.
	//  안내 위젯 초기화: 테두리·세로 배치·대상 이름과 조작 힌트 텍스트를 코드로 구성한다.
	virtual void NativeOnInitialized() override;

private:
	// WidgetTree가 생성한 자식 UObject를 반영된 강한 멤버 참조로 보관한다. 원시 지역 포인터와 수명 문맥이 다르다.
	// 나중에 이름을 변경하기 위해 보관하는 텍스트 위젯.
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TargetNameText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> InteractionHintText;
};