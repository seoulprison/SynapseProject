// 파일 역할: 상호작용 대상 이름과 조작 키 힌트를 표시한다. 대상 탐색은 상호작용 컴포넌트, 표시 요청은 대상 액터가
// 담당한다.
#include "SynapseInteractionPromptWidget.h"

#include "SynapseTextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

// ==================================================
// 상호작용 안내 트리와 텍스트
// 이름·키 힌트 자식을 구성하고 대상 액터가 전달한 문구를 반영한다.
// ==================================================
// 기능: 안내 위젯 초기화: 테두리·세로 배치·대상 이름과 조작 힌트 텍스트를 코드로 구성한다.
void USynapseInteractionPromptWidget::NativeOnInitialized()
{
	// 부모인 UUserWidget의 초기화 처리를 먼저 실행
	Super::NativeOnInitialized();

	// 1. 반투명 검은 배경을 위젯의 루트로 만든다.
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PromptBackground"));

	// WidgetTree는 이 위젯 안에 들어가는 UI요소들을 관리. 그중 가장 바까쪽 요소를 Background로 지정한것.
	// 기존 대화창과 달리 화면 전체에 배치할 필요가 없으므로, CanvasPanel없이 배경을 루트로 지정
	WidgetTree->RootWidget = Background;

	Background->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f));
	Background->SetPadding(FMargin(16.0f, 10.0f));

	// 2. 이름과 안내를 세로로 배치할 컨테이너.
	UVerticalBox* ContentBox =
	    WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PromptContent"));

	Background->SetContent(ContentBox);

	// 3. 대상 이름
	TargetNameText =
	    WidgetTree->ConstructWidget<USynapseTextBlock>(USynapseTextBlock::StaticClass(), TEXT("TargetNameText"));

	TargetNameText->SetText(NSLOCTEXT("SynapseInteraction", "DefaultTargetName", "방랑자"));
	TargetNameText->SetFontSize(20.0f);
	TargetNameText->SetJustification(ETextJustify::Center);
	TargetNameText->SetColorAndOpacity(FSlateColor(FLinearColor::White));

	// 배치 컨테이너에 자식을 붙이면 해당 자식의 Slot을 얻는다. 포인터로 패딩 등 배치 속성을 바꾼다.
	UVerticalBoxSlot* NameSlot = ContentBox->AddChildToVerticalBox(TargetNameText);

	NameSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));

	// 4. 조작 안내.
	InteractionHintText =
	    WidgetTree->ConstructWidget<USynapseTextBlock>(USynapseTextBlock::StaticClass(), TEXT("HintText"));

	InteractionHintText->SetText(NSLOCTEXT("SynapseInteraction", "TalkHint", "[E] 대화"));
	InteractionHintText->SetFontSize(16.0f);
	InteractionHintText->SetJustification(ETextJustify::Center);
	InteractionHintText->SetColorAndOpacity(FSlateColor(FLinearColor(0.8f, 0.8f, 0.8f, 1.0f)));

	ContentBox->AddChildToVerticalBox(InteractionHintText);

	// 표시 전용이므로 마우스 입력을 가로채지 않는다.
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

// 기능: 상호작용 키 안내 문구를 갱신한다.
void USynapseInteractionPromptWidget::SetHintText(const FText& InHint)
{
	// 대상 액터가 전달한 읽기 전용 참조를 표시 값으로 반영한다. 대상 검색/CanInteract 판단은 이 위젯 밖에서 끝난다.
	if (InteractionHintText)
	{
		InteractionHintText->SetText(InHint);
	}
}

// 기능: 안내 위젯의 대상 이름을 갱신한다.
void USynapseInteractionPromptWidget::SetTargetName(const FText& InName)
{
	// 초기화로 만든 자식이 있을 때만 접근한다. ->의 왼쪽은 UPROPERTY TObjectPtr<UTextBlock>이다.
	if (TargetNameText)
	{
		TargetNameText->SetText(InName);
	}
}