// 파일 역할: 패배 화면 예약·생성, UI 입력 전환, BGM 정지와 흑백 후처리를 관리한다.
// Copyright Epic Games, Inc. All Rights Reserved.
#include "SynapseProjectPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "UI/SynapseHUDWidget.h"
#include "UI/SynapseDefeatWidget.h"
#include "TimerManager.h"
#include "Components/PostProcessComponent.h"
#include "Audio/AudioManagerSubsystem.h"
#include "Engine/GameInstance.h"

// ==================================================
// 패배 화면 예약과 생성
// 한소라 연출 지연으로 화면을 예약하고 생성 성공 후 입력 모드와 BGM을 전환한다.
// ==================================================
// 기능: 한소라의 PlayDeathAnimation이 호출한다. 사망 애니메이션 길이를 받아 패배 화면을 한 번 예약한다.
void ASynapseProjectPlayerController::ScheduleDefeatScreen(float DelaySeconds)
{
	if (!IsLocalPlayerController() || bDefeatScreenScheduled || DefeatWidget)
	{
		return;
	}

	bDefeatScreenScheduled = true;
	GetWorldTimerManager().SetTimer(DefeatScreenTimer, this, &ASynapseProjectPlayerController::ShowDefeatScreen,
	                                FMath::Max(DelaySeconds, 0.0f), false);
}

// 기능: 예약 타이머가 호출한다. 패배 위젯 생성에 성공하면 기존 UI를 숨기고 BGM/입력 모드를 전환한다.
void ASynapseProjectPlayerController::ShowDefeatScreen()
{
	if (!IsLocalPlayerController() || DefeatWidget)
	{
		return;
	}

	DefeatWidget = CreateWidget<USynapseDefeatWidget>(this, USynapseDefeatWidget::StaticClass());
	if (!DefeatWidget || !DefeatWidget->AddToPlayerScreen(100))
	{
		DefeatWidget = nullptr;
		bDefeatScreenScheduled = false;
		return;
	}

	HideDialogue();
	if (HUDWidget)
	{
		HUDWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (MobileControlsWidget)
	{
		MobileControlsWidget->SetVisibility(ESlateVisibility::Collapsed);
	}

	// GameInstance가 제공하는 오디오 서브시스템을 조회한다. 컨트롤러가 서브시스템을 새로 만들지 않는다.
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UAudioManagerSubsystem* Audio = GameInstance->GetSubsystem<UAudioManagerSubsystem>())
		{
			Audio->StopBGM(1.0f);
		}
	}

	// InputMode는 설정을 담는 지역 값이다. SetInputMode에 전달하고, 포커스는 패배 위젯의 Slate 객체에 둔다.
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(DefeatWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}

// ==================================================
// 흑백 후처리 적용
// 패배 위젯 진행도로 실행 중 생성한 후처리 컴포넌트 강도를 갱신한다.
// ==================================================
// 기능: 패배 위젯 NativeTick이 전달한 0~1 진행도로 흑백 후처리 강도를 갱신한다.
void ASynapseProjectPlayerController::SetDefeatPostProcessAmount(float Amount)
{
	if (!DefeatPostProcess)
	{
		// 실행 중 컴포넌트는 NewObject로 만든다. Outer가 this인 것에 더해 인스턴스 등록과 UPROPERTY 보관을 한다.
		DefeatPostProcess = NewObject<UPostProcessComponent>(this, TEXT("DefeatPostProcess"));
		if (DefeatPostProcess)
		{
			AddInstanceComponent(DefeatPostProcess);
			DefeatPostProcess->bUnbound = true;
			DefeatPostProcess->Priority = 10000.0f;
			DefeatPostProcess->Settings.bOverride_ColorSaturation = true;
			DefeatPostProcess->Settings.ColorSaturation = FVector4(0.0f, 0.0f, 0.0f, 1.0f);
			DefeatPostProcess->BlendWeight = 0.0f;
			// 생성만 한 컴포넌트를 월드에 등록하여 실제 후처리에 참여시킨다.
			DefeatPostProcess->RegisterComponent();
		}
	}

	if (DefeatPostProcess)
	{
		DefeatPostProcess->BlendWeight = FMath::Clamp(Amount, 0.0f, 1.0f);
	}
}