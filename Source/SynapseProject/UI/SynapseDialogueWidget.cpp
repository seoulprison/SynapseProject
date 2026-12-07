// 파일 역할: 대사 패널의 배치와 텍스트 표시를 코드로 구성한다. 대사 내용과 표시 시간은 외부 플레이어 컨트롤러가
// 결정한다.
#include "SynapseDialogueWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "UI/SynapseTextBlock.h"

// ==================================================
// 대화 패널 구성과 문장 반영
// 하단 패널을 만들고 컨트롤러가 전달한 대사를 자식 텍스트에 표시한다.
// ==================================================
// 기능: 위젯 초기화: 캔버스·반투명 패널·텍스트를 코드로 만들고 화면 아래에 배치한다. 처음에는 숨겨 둔다.
void USynapseDialogueWidget::NativeOnInitialized()
{
	// 엔진의 위젯 초기화 진입점이다. 부모 초기화 후 WidgetTree 안에 자식 UObject를 만든다.
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas =
	    WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("DialogueCanvas"));
	WidgetTree->RootWidget = Canvas;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("DialoguePanel"));
	Panel->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f));
	Panel->SetPadding(FMargin(28.0f, 20.0f));

	// 화면 하단에 배치하고 긴 문장은 패널 너비에 맞춰 줄바꿈한다.
	// Slot은 자식의 배치 정보를 가진 별도 객체다. 패널/슬롯 포인터는 WidgetTree가 관리하는 기존 객체를 가리킨다.
	UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(Panel);
	PanelSlot->SetAnchors(FAnchors(0.15f, 0.9f, 0.85f, 0.9f));
	PanelSlot->SetAlignment(FVector2D(0.0f, 1.0f));
	PanelSlot->SetOffsets(FMargin(0.0f));
	PanelSlot->SetAutoSize(true);

	DialogueText = WidgetTree->ConstructWidget<UTextBlock>(USynapseTextBlock::StaticClass(), TEXT("DialogueText"));
	DialogueText->SetAutoWrapText(true);
	DialogueText->SetJustification(ETextJustify::Center);
	DialogueText->SetFontSize(24.0f);
	DialogueText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	Panel->SetContent(DialogueText);
	SetVisibility(ESlateVisibility::Collapsed);
}

// 기능: 전달받은 대사를 텍스트 위젯에 반영한다. 표시 시간은 플레이어 컨트롤러가 관리한다.
void USynapseDialogueWidget::SetDialogueText(const FText& InText)
{
	// const FText&는 전달된 문장을 읽는 참조다. SetText로 표시 값을 반영하며 호출자의 문장을 수정하지 않는다.
	if (DialogueText)
	{
		DialogueText->SetText(InText);
	}
}