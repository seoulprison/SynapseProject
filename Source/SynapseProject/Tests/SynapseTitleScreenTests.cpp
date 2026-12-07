// 파일 역할: 타이틀 포커스/깜빡임·실제 Slate Enter·DormSlum 이동과 컷신 후 입력 복구를 검사한다.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Cinematics/SynapseDormSlumIntroDirector.h"
#include "UI/SynapseTitleScreenGameMode.h"
#include "UI/SynapseTitleScreenWidget.h"
#if WITH_EDITOR
#include "Editor.h"
#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseTitleScreenTest, "Synapse.UI.TitleScreenEnterTravel",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
                                     EAutomationTestFlags::EngineFilter)

namespace
{
	void EndTitleTestPlay()
	{
#if WITH_EDITOR
		if (GEditor)
			GEditor->RequestEndPlayMap();
#endif
	}
	class FTitleScreenFlowCommand : public IAutomationLatentCommand
	{
	public:
		explicit FTitleScreenFlowCommand(FAutomationTestBase* InTest) : Test(InTest) {}

		virtual bool Update() override
		{
			UWorld* World = nullptr;
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
				if (Context.WorldType == EWorldType::PIE || Context.WorldType == EWorldType::Game)
				{
					World = Context.World();
					break;
				}
			if (FPlatformTime::Seconds() - Started > 120.)
			{
				Test->AddError(TEXT("Title/Enter/DormSlum integration timed out"));
				EndTitleTestPlay();
				return true;
			}
			if (!World)
				return false;
			APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
			if (!PC)
				return false;
			if (Stage == 0)
			{
				if (!World->GetMapName().Contains(TEXT("Lvl_TitleScreen")))
					return false;
				TArray<UUserWidget*> Widgets;
				UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, USynapseTitleScreenWidget::StaticClass(),
				                                              true);
				if (Widgets.Num() != 1)
					return false;
				Widget = Cast<USynapseTitleScreenWidget>(Widgets[0]);
				Test->TestNotNull(TEXT("Title controller"), Cast<ASynapseTitleScreenPlayerController>(PC));
				Test->TestNull(TEXT("Title has no gameplay pawn"), PC->GetPawn());
				Test->TestTrue(TEXT("Title receives keyboard focus"), Widget->HasUserFocus(PC));
				Stage = 1;
				StageTime = FPlatformTime::Seconds();
				return false;
			}
			if (Stage == 1)
			{
				UTextBlock* Prompt = Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("StartPrompt")));
				if (!Test->TestNotNull(TEXT("Visible start prompt"), Prompt))
					return true;
				MinOpacity = FMath::Min(MinOpacity, Prompt->GetRenderOpacity());
				MaxOpacity = FMath::Max(MaxOpacity, Prompt->GetRenderOpacity());
				if (!bCaptured && Prompt->GetRenderOpacity() > 0.98f)
				{
					FScreenshotRequest::RequestScreenshot(
					    FPaths::ProjectSavedDir() / TEXT("TitleScreen_20261014/title.png"), true, false);
					bCaptured = true;
				}
				if (FPlatformTime::Seconds() - StageTime < 3.3)
					return false;
				Test->TestEqual(TEXT("Prompt label"), Prompt->GetText().ToString(),
				                FString(TEXT("PRESS ENTER TO START")));
				Test->TestTrue(TEXT("Blink reaches dim phase"), MinOpacity < 0.32f);
				Test->TestTrue(TEXT("Blink reaches bright phase"), MaxOpacity > 0.95f);
				Press(EKeys::SpaceBar, false);
				Press(EKeys::Enter, true);
				Test->TestEqual(TEXT("Space and repeated Enter do not start"), Prompt->GetText().ToString(),
				                FString(TEXT("PRESS ENTER TO START")));
				Press(EKeys::Enter, false);
				Test->TestEqual(TEXT("Actual Slate Enter starts game"), Prompt->GetText().ToString(),
				                FString(TEXT("STARTING...")));
				Press(EKeys::Enter, true);
				Stage = 2;
				return false;
			}
			if (Stage == 2)
			{
				if (!World->GetMapName().Contains(TEXT("Lvl_DormSlum")))
					return false;
				if (!PC->GetPawn())
					return false;
				Test->TestTrue(TEXT("Arrived in DormSlum"), World->GetMapName().Contains(TEXT("Lvl_DormSlum")));
				Test->TestFalse(TEXT("Restored gameplay controller"), PC->IsA<ASynapseTitleScreenPlayerController>());
				TArray<UUserWidget*> Widgets;
				UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, USynapseTitleScreenWidget::StaticClass(),
				                                              true);
				Test->TestEqual(TEXT("Title removed after travel"), Widgets.Num(), 0);
				TArray<AActor*> Directors;
				UGameplayStatics::GetAllActorsOfClass(World, ASynapseDormSlumIntroDirector::StaticClass(), Directors);
				Test->TestTrue(TEXT("Existing opening director preserved"), Directors.Num() > 0);
				Stage = 3;
				StageTime = FPlatformTime::Seconds();
				return false;
			}
			if (FPlatformTime::Seconds() - StageTime < 26.)
				return false;
			Test->TestFalse(TEXT("DormSlum movement restored after intro"), PC->IsMoveInputIgnored());
			Test->TestFalse(TEXT("DormSlum look restored after intro"), PC->IsLookInputIgnored());
			Test->TestTrue(TEXT("DormSlum pawn visible after intro"), PC->GetPawn() && !PC->GetPawn()->IsHidden());
			EndTitleTestPlay();
			return true;
		}

	private:
		static void Press(FKey Key, bool bRepeat)
		{
			FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(Key, FModifierKeysState(), 0, bRepeat, 0, 0));
			FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0));
		}

		FAutomationTestBase* Test;
		TWeakObjectPtr<USynapseTitleScreenWidget> Widget;
		double Started = FPlatformTime::Seconds();
		double StageTime = 0.;
		int32 Stage = 0;
		float MinOpacity = 1.f;
		float MaxOpacity = 0.f;
		bool bCaptured = false;
	};
}

bool FSynapseTitleScreenTest::RunTest(const FString& Parameters)
{
#if WITH_EDITOR
	AutomationOpenMap(TEXT("/Game/_Assets/Synapse/Maps/Lvl_TitleScreen"));
#endif
	ADD_LATENT_AUTOMATION_COMMAND(FTitleScreenFlowCommand(this));
	return true;
}
#endif
