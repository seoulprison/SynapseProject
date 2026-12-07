// 파일 역할: 캐릭터 없는 타이틀의 컨트롤러/위젯과 Enter 입력 후 DormSlum 이동을 관리한다.
#include "UI/SynapseTitleScreenGameMode.h"

#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UI/SynapseTitleScreenWidget.h"
#include "Engine/GameInstance.h"
#include "Player/SynapsePlayerInventorySubsystem.h"

ASynapseTitleScreenGameMode::ASynapseTitleScreenGameMode()
{
	PlayerControllerClass = ASynapseTitleScreenPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
	HUDClass = nullptr;
}

ASynapseTitleScreenPlayerController::ASynapseTitleScreenPlayerController()
{
	GameplayMap = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/_Assets/Synapse/Maps/Lvl_DormSlum.Lvl_DormSlum")));
}

// 기능: 타이틀 위젯을 띄우고 시작 입력을 받을 UI 포커스를 지정한다.
void ASynapseTitleScreenPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalPlayerController())
		return;

	bShowMouseCursor = false;
	TitleWidget = CreateWidget<USynapseTitleScreenWidget>(this, USynapseTitleScreenWidget::StaticClass());
	if (TitleWidget && TitleWidget->AddToPlayerScreen(100))
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(TitleWidget->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
		TitleWidget->SetUserFocus(this);
	}
}

// 기능: 중복 시작 요청을 차단하고 암전/맵 이동 타이머를 시작한다.
void ASynapseTitleScreenPlayerController::StartGame()
{
	if (bStarting || !IsLocalPlayerController() || GameplayMap.IsNull())
		return;
	bStarting = true;
	if (TitleWidget)
		TitleWidget->ShowStarting();
	GetWorldTimerManager().SetTimer(StartTimer, this, &ASynapseTitleScreenPlayerController::OpenGameplayMap, 0.4f,
	                                false);
}

// 기능: 게임 입력 상태로 복구한 뒤 지정된 DormSlum 맵을 연다.
void ASynapseTitleScreenPlayerController::OpenGameplayMap()
{
	// UI input mode belongs to the local viewport and must be restored before travel.
	SetInputMode(FInputModeGameOnly());
	if (auto* Inventory = GetGameInstance()->GetSubsystem<USynapsePlayerInventorySubsystem>())
		Inventory->ResetForNewGame();
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, GameplayMap);
}

// 기능: 시작 타이머와 타이틀 위젯을 정리한다.
void ASynapseTitleScreenPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(StartTimer);
	if (TitleWidget)
		TitleWidget->RemoveFromParent();
	TitleWidget = nullptr;
	Super::EndPlay(EndPlayReason);
}