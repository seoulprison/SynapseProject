// 파일 역할: 대사 패널의 배치와 텍스트 표시를 코드로 구성한다. 대사 내용과 표시 시간은 외부 플레이어 컨트롤러가
// 결정한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SynapseDialogueWidget.generated.h"

class UTextBlock;

// ==================================================
// 대화 표시 요청과 초기화
// 문장 설정·트리 초기화와 이후 접근할 자식 텍스트 참조를 선언한다.
// ==================================================
// PlayerController가 CreateWidget으로 만들고 보관한다. 이 위젯은 대사 문장만 표시하며 5초 숨김 예약은 컨트롤러
// 역할이다.
UCLASS()
class SYNAPSEPROJECT_API USynapseDialogueWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	// 전달받은 대사를 텍스트 위젯에 반영한다. 표시 시간은 플레이어 컨트롤러가 관리한다.
	void SetDialogueText(const FText& InText);

protected:
	// 위젯 초기화: 캔버스·반투명 패널·텍스트를 코드로 만들고 화면 아래에 배치한다. 처음에는 숨겨 둔다.
	virtual void NativeOnInitialized() override;

private:
	// WidgetTree가 만든 자식 텍스트를 UPROPERTY로 보관해 이후 SetDialogueText가 다시 접근한다.
	// Transient는 저장 제외를 뜻하며, 자식 객체를 일반 C++ delete로 제거하지 않는다.
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DialogueText;
};