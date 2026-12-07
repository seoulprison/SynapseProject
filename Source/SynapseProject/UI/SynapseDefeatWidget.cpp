// 파일 역할: 패배 화면의 흑백 암전, 붉은 제목 압축 등장, 세 메뉴의 순차 페이드인을 구현한다.
#include "UI/SynapseDefeatWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/SynapseProjectPlayerController.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"

// ==================================================
// 패배 연출 시점과 곡선
// 이 파일 내부의 등장 시간과 끝에서 느려지는 보간 함수를 정의한다.
// ==================================================
namespace
{
	// 이 cpp에서만 사용하는 연출 시점과 보간 함수다. 다른 게임플레이 클래스의 사망 시간 설정과 구분한다.
	constexpr float DarknessDuration = 0.9f;
	constexpr float TitleStartTime = 0.35f;
	constexpr float TitleDuration = 0.75f;
	constexpr float MenuStartTime = 1.15f;
	constexpr float MenuFadeDuration = 0.55f;
	constexpr float MenuStagger = 0.13f;

	// 기능: 0~1로 제한한 진행도를 끝에서 천천히 변하는 곡선으로 바꾼다. NativeTick의 표시 연출에 사용한다.
	float EaseOutCubic(float Value)
	{
		const float Inverse = 1.0f - FMath::Clamp(Value, 0.0f, 1.0f);
		return 1.0f - Inverse * Inverse * Inverse;
	}
}

// ==================================================
// 패배 효과음 기본 설정
// 초기화 단계에 재생할 음향 에셋 참조를 생성자에서 준비한다.
// ==================================================
// 기능: 패배 효과음의 기본 에셋을 찾아 보관한다. 실제 재생은 초기화 단계에서 한다.
USynapseDefeatWidget::USynapseDefeatWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<USoundBase> GameOverSoundFinder(
	    TEXT("/Game/_Assets/Audio/UI/GameOver/SW_GameOver_15.SW_GameOver_15"));
	GameOverSound = GameOverSoundFinder.Object;
}

// ==================================================
// 패배 화면 트리 구성
// 전체 화면 배경·제목·메뉴를 만들고 사용 가능한 버튼 이벤트를 연결한다.
// ==================================================
// 기능: 엔진 초기화에서 전체 화면 트리·제목·메뉴를 만들고 버튼 이벤트를 연결한다. 로드 메뉴는 비활성으로 만든다.
void USynapseDefeatWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	if (GameOverSound)
	{
		UGameplayStatics::SpawnSound2D(this, GameOverSound, 1.0f, 1.0f, 0.0f, nullptr, false, true);
	}

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("DefeatCanvas"));
	WidgetTree->RootWidget = Canvas;

	Darkness = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Darkness"));
	Darkness->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.88f));
	Darkness->SetRenderOpacity(0.0f);
	Darkness->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UCanvasPanelSlot* DarknessSlot = Canvas->AddChildToCanvas(Darkness))
	{
		DarknessSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		DarknessSlot->SetOffsets(FMargin(0.0f));
	}

	DeathTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("DeathTitle"));
	DeathTitle->SetText(NSLOCTEXT("SynapseDefeat", "DeathTitle", "YOU ARE DEAD"));
	DeathTitle->SetJustification(ETextJustify::Center);
	FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 88);
	TitleFont.LetterSpacing = 420;
	DeathTitle->SetFont(TitleFont);
	DeathTitle->SetColorAndOpacity(FSlateColor(FLinearColor(0.86f, 0.01f, 0.01f, 1.0f)));
	DeathTitle->SetShadowOffset(FVector2D(0.0f, 5.0f));
	DeathTitle->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
	DeathTitle->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	DeathTitle->SetRenderScale(FVector2D(1.9f, 1.0f));
	DeathTitle->SetRenderOpacity(0.0f);
	DeathTitle->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UCanvasPanelSlot* TitleSlot = Canvas->AddChildToCanvas(DeathTitle))
	{
		TitleSlot->SetAnchors(FAnchors(0.5f, 0.36f));
		TitleSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		TitleSlot->SetSize(FVector2D(1120.0f, 150.0f));
		TitleSlot->SetPosition(FVector2D::ZeroVector);
	}

	MenuBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MenuBox"));
	MenuBox->SetRenderOpacity(1.0f);
	MenuBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UCanvasPanelSlot* MenuSlot = Canvas->AddChildToCanvas(MenuBox))
	{
		MenuSlot->SetAnchors(FAnchors(0.5f, 0.62f));
		MenuSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		MenuSlot->SetSize(FVector2D(390.0f, 235.0f));
		MenuSlot->SetPosition(FVector2D::ZeroVector);
	}

	ContinueButton = CreateMenuButton(NSLOCTEXT("SynapseDefeat", "Continue", "CONTINUE"), true);
	// ->는 버튼 객체 접근, .은 버튼의 이벤트 값 접근이다. this/멤버 함수 표현은 눌렸을 때의 수신 대상을 등록한다.
	ContinueButton->OnClicked.AddDynamic(this, &USynapseDefeatWidget::ContinueGame);
	AddSeparator();
	LoadGameButton = CreateMenuButton(NSLOCTEXT("SynapseDefeat", "LoadGame", "LOAD GAME"), false);
	AddSeparator();
	QuitGameButton = CreateMenuButton(NSLOCTEXT("SynapseDefeat", "QuitGame", "QUIT GAME"), true);
	QuitGameButton->OnClicked.AddDynamic(this, &USynapseDefeatWidget::QuitGame);

	ContinueButton->SetRenderOpacity(0.0f);
	LoadGameButton->SetRenderOpacity(0.0f);
	QuitGameButton->SetRenderOpacity(0.0f);
	for (UBorder* Separator : Separators)
	{
		Separator->SetRenderOpacity(0.0f);
	}
}

// ==================================================
// 등장 진행과 입력 허용
// 암전·제목·버튼과 흑백 진행도를 갱신하고 등장 완료 뒤 입력을 받는다.
// ==================================================
// 기능: 경과 시간을 누적해 암전·제목·버튼을 순서대로 보인다. 컨트롤러에 흑백 강도를 전달하고 마지막에 입력을 허용한다.
void USynapseDefeatWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	SequenceTime += InDeltaTime;

	const float DarknessAlpha = EaseOutCubic(SequenceTime / DarknessDuration);
	Darkness->SetRenderOpacity(DarknessAlpha);
	if (ASynapseProjectPlayerController* Controller = GetOwningPlayer<ASynapseProjectPlayerController>())
	{
		Controller->SetDefeatPostProcessAmount(DarknessAlpha);
	}

	const float TitleAlpha = EaseOutCubic((SequenceTime - TitleStartTime) / TitleDuration);
	DeathTitle->SetRenderOpacity(TitleAlpha);
	DeathTitle->SetRenderScale(FVector2D(FMath::Lerp(1.9f, 1.0f, TitleAlpha), 1.0f));

	const float ContinueAlpha = EaseOutCubic((SequenceTime - MenuStartTime) / MenuFadeDuration);
	const float LoadAlpha = EaseOutCubic((SequenceTime - MenuStartTime - MenuStagger) / MenuFadeDuration);
	const float QuitAlpha = EaseOutCubic((SequenceTime - MenuStartTime - MenuStagger * 2.0f) / MenuFadeDuration);
	ContinueButton->SetRenderOpacity(ContinueAlpha);
	LoadGameButton->SetRenderOpacity(LoadAlpha);
	QuitGameButton->SetRenderOpacity(QuitAlpha);
	if (Separators.IsValidIndex(0))
	{
		Separators[0]->SetRenderOpacity(LoadAlpha);
	}
	if (Separators.IsValidIndex(1))
	{
		Separators[1]->SetRenderOpacity(QuitAlpha);
	}

	if (!bMenuCanReceiveInput && QuitAlpha >= 1.0f)
	{
		bMenuCanReceiveInput = true;
		MenuBox->SetVisibility(ESlateVisibility::Visible);
		ContinueButton->SetUserFocus(GetOwningPlayer());
	}
}

// ==================================================
// 메뉴 자식 생성 도우미
// 같은 버튼 배치와 구분선을 위젯 트리에 추가해 초기 구성을 돕는다.
// ==================================================
// 기능: 초기화에서 호출하는 내부 UI 생성 단계다. 버튼/라벨/슬롯을 트리에 넣고 만들어진 버튼 포인터를 반환한다.
UButton* USynapseDefeatWidget::CreateMenuButton(const FText& Label, bool bEnabled)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetIsEnabled(bEnabled);
	Button->SetBackgroundColor(bEnabled ? FLinearColor(0.12f, 0.12f, 0.12f, 0.82f)
	                                    : FLinearColor(0.04f, 0.04f, 0.04f, 0.62f));

	UTextBlock* LabelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	LabelText->SetText(Label);
	LabelText->SetJustification(ETextJustify::Center);
	FSlateFontInfo LabelFont = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 23);
	LabelFont.LetterSpacing = 80;
	LabelText->SetFont(LabelFont);
	LabelText->SetColorAndOpacity(
	    FSlateColor(bEnabled ? FLinearColor(0.9f, 0.9f, 0.9f, 1.0f) : FLinearColor(0.35f, 0.35f, 0.35f, 1.0f)));
	Button->SetContent(LabelText);
	if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(LabelText->Slot))
	{
		ContentSlot->SetPadding(FMargin(18.0f, 13.0f));
		ContentSlot->SetHorizontalAlignment(HAlign_Fill);
		ContentSlot->SetVerticalAlignment(VAlign_Center);
	}

	if (UVerticalBoxSlot* ButtonSlot = MenuBox->AddChildToVerticalBox(Button))
	{
		ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
		ButtonSlot->SetVerticalAlignment(VAlign_Center);
		ButtonSlot->SetPadding(FMargin(0.0f, 3.0f));
		ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	return Button;
}

// 기능: 두 메뉴 사이의 구분선을 트리에 추가하고, Tick에서 투명도를 바꿀 수 있도록 배열에도 보관한다.
void USynapseDefeatWidget::AddSeparator()
{
	USizeBox* SeparatorSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SeparatorSize->SetHeightOverride(1.0f);
	UBorder* Separator = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Separator->SetBrushColor(FLinearColor(0.42f, 0.42f, 0.42f, 0.45f));
	Separator->SetVisibility(ESlateVisibility::HitTestInvisible);
	SeparatorSize->SetContent(Separator);
	Separators.Add(Separator);
	if (UVerticalBoxSlot* SeparatorSlot = MenuBox->AddChildToVerticalBox(SeparatorSize))
	{
		SeparatorSlot->SetHorizontalAlignment(HAlign_Fill);
		SeparatorSlot->SetPadding(FMargin(10.0f, 1.0f));
		SeparatorSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	}
}

// ==================================================
// 메뉴 클릭 처리
// 연출이 끝난 뒤 현재 레벨 재시작 또는 게임 종료 요청을 전달한다.
// ==================================================
// 기능: CONTINUE 버튼의 OnClicked가 호출한다. 현재 레벨 이름을 얻어 같은 레벨을 다시 연다.
void USynapseDefeatWidget::ContinueGame()
{
	if (!bMenuCanReceiveInput)
	{
		return;
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	if (!LevelName.IsEmpty())
	{
		// *LevelName은 FString의 문자열 버퍼를 얻는 오버로드다. UObject 포인터 역참조와 다르다.
		UGameplayStatics::OpenLevel(this, FName(*LevelName));
	}
}

// 기능: QUIT GAME 버튼의 OnClicked가 호출한다. 연출 완료 후에만 엔진 종료 요청을 전달한다.
void USynapseDefeatWidget::QuitGame()
{
	if (!bMenuCanReceiveInput)
	{
		return;
	}

	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}