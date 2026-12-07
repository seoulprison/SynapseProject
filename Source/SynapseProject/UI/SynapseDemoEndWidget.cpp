// 파일 역할: 데모 완료 안내와 게임 종료 버튼을 구성한다.
#include "UI/SynapseDemoEndWidget.h"
#include "UI/SynapseTextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/KismetSystemLibrary.h"

// 기능: 데모 완료 텍스트와 종료 버튼을 화면에 배치한다.
void USynapseDemoEndWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Background->SetBrushColor(FLinearColor::Black);
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Background->SetContent(Column);
	USynapseTextBlock* Title = WidgetTree->ConstructWidget<USynapseTextBlock>(USynapseTextBlock::StaticClass());
	Title->SetText(FText::FromString(TEXT("DEMO END")));
	Title->SetFontSize(48);
	Title->SetJustification(ETextJustify::Center);
	Title->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.82f, 0.9f)));
	Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(20, 0, 20, 45));
	UButton* Quit = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	USynapseTextBlock* Label = WidgetTree->ConstructWidget<USynapseTextBlock>(USynapseTextBlock::StaticClass());
	Label->SetText(NSLOCTEXT("SynapseEnding", "Quit", "게임 종료"));
	Label->SetFontSize(20);
	Label->SetJustification(ETextJustify::Center);
	Quit->SetContent(Label);
	Column->AddChildToVerticalBox(Quit)->SetPadding(FMargin(70, 0, 70, 0));
	Quit->OnClicked.AddDynamic(this, &USynapseDemoEndWidget::QuitGame);
}

// 기능: 종료 버튼 입력을 엔진의 게임 종료 요청으로 전달한다.
void USynapseDemoEndWidget::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}