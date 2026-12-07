// 파일 역할: 타이틀 배경·깜빡이는 시작 안내·Enter 입력과 시작 암전 표시를 구성한다.
#include "UI/SynapseTitleScreenWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "UI/SynapseTitleScreenGameMode.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"

USynapseTitleScreenWidget::USynapseTitleScreenWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> Background(
	    TEXT("/Game/_Assets/Synapse/UI/Title/T_TitleBackground.T_TitleBackground"));
	BackgroundTexture = Background.Object;
}

// 기능: 배경/패널/시작 텍스트를 생성하고 포커스를 받을 위젯 트리를 구성한다.
void USynapseTitleScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;
	UImage* Background = WidgetTree->ConstructWidget<UImage>();
	Background->SetBrushFromTexture(BackgroundTexture, true);
	Background->SetVisibility(ESlateVisibility::HitTestInvisible);
	USizeBox* ImageSize = WidgetTree->ConstructWidget<USizeBox>();
	ImageSize->SetWidthOverride(1920.f);
	ImageSize->SetHeightOverride(1080.f);
	ImageSize->AddChild(Background);
	UScaleBox* ImageScale = WidgetTree->ConstructWidget<UScaleBox>();
	ImageScale->SetStretch(EStretch::ScaleToFill);
	ImageScale->AddChild(ImageSize);
	UCanvasPanelSlot* BackgroundSlot = Canvas->AddChildToCanvas(ImageScale);
	BackgroundSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	BackgroundSlot->SetOffsets(FMargin(0.f));

	// Keep the full prompt readable on small and wide windows.
	UScaleBox* PromptScale = WidgetTree->ConstructWidget<UScaleBox>();
	PromptScale->SetStretch(EStretch::ScaleToFit);
	PromptScale->SetStretchDirection(EStretchDirection::DownOnly);
	UCanvasPanelSlot* PromptSlot = Canvas->AddChildToCanvas(PromptScale);
	PromptSlot->SetAnchors(FAnchors(0.05f, 0.76f, 0.95f, 0.93f));
	PromptSlot->SetOffsets(FMargin(0.f));
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(FLinearColor(0.005f, 0.012f, 0.015f, 0.84f));
	Panel->SetPadding(FMargin(48.f, 22.f));
	PromptScale->AddChild(Panel);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Panel->AddChild(Column);

	UTextBlock* KeyLabel = WidgetTree->ConstructWidget<UTextBlock>();
	KeyLabel->SetText(FText::FromString(TEXT("[ ENTER ]")));
	FSlateFontInfo KeyFont = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 20);
	KeyFont.LetterSpacing = 200;
	KeyLabel->SetFont(KeyFont);
	KeyLabel->SetJustification(ETextJustify::Center);
	KeyLabel->SetColorAndOpacity(FSlateColor(FLinearColor(0.3f, 1.f, 0.82f)));
	Column->AddChildToVerticalBox(KeyLabel)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));

	StartPrompt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StartPrompt"));
	StartPrompt->SetText(FText::FromString(TEXT("PRESS ENTER TO START")));
	FSlateFontInfo PromptFont = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 44);
	PromptFont.LetterSpacing = 120;
	PromptFont.OutlineSettings.OutlineSize = 2;
	PromptFont.OutlineSettings.OutlineColor = FLinearColor::Black;
	StartPrompt->SetFont(PromptFont);
	StartPrompt->SetJustification(ETextJustify::Center);
	StartPrompt->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 1.f, 0.98f)));
	StartPrompt->SetShadowOffset(FVector2D(0.f, 3.f));
	StartPrompt->SetShadowColorAndOpacity(FLinearColor::Black);
	Column->AddChildToVerticalBox(StartPrompt);

	FadeOverlay = WidgetTree->ConstructWidget<UBorder>();
	FadeOverlay->SetBrushColor(FLinearColor::Black);
	FadeOverlay->SetRenderOpacity(0.f);
	FadeOverlay->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* FadeSlot = Canvas->AddChildToCanvas(FadeOverlay);
	FadeSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	FadeSlot->SetOffsets(FMargin(0.f));
}

// 기능: 시작 전 안내의 깜빡임과 시작 중 암전 진행도를 갱신한다.
void USynapseTitleScreenWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (bStarting)
	{
		FadeSeconds += InDeltaTime;
		FadeOverlay->SetRenderOpacity(FMath::Clamp(FadeSeconds / 0.35f, 0.f, 1.f));
		return;
	}
	AnimationSeconds += InDeltaTime;
	const float Pulse = 0.5f + 0.5f * FMath::Cos(AnimationSeconds * 2.f * PI / 1.6f);
	StartPrompt->SetRenderOpacity(FMath::Lerp(0.25f, 1.f, Pulse));
}

// 기능: Enter 시작 요청을 전용 타이틀 컨트롤러로 전달한다.
FReply USynapseTitleScreenWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Enter)
	{
		if (!InKeyEvent.IsRepeat())
		{
			if (ASynapseTitleScreenPlayerController* PC = Cast<ASynapseTitleScreenPlayerController>(GetOwningPlayer()))
				PC->StartGame();
		}
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

// 기능: 시작 문구와 암전 상태로 전환하고 입력 중복을 막는다.
void USynapseTitleScreenWidget::ShowStarting()
{
	bStarting = true;
	StartPrompt->SetRenderOpacity(1.f);
	StartPrompt->SetText(FText::FromString(TEXT("STARTING...")));
}