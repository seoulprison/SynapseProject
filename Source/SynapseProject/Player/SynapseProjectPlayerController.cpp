// 파일 역할: 플레이어 HUD 생성과 컨트롤러 종료 정리를 담당한다. 입력/HUD/패배 연출은 기능별 cpp에 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
#include "SynapseProjectPlayerController.h"
#include "SynapseProject.h"
#include "Blueprint/UserWidget.h"
#include "UI/SynapseHUDWidget.h"
#include "UI/SynapseDialogueWidget.h"
#include "UI/SynapseDefeatWidget.h"
#include "Components/SynapseHealthComponent.h"
#include "TimerManager.h"

// ==================================================
// 로컬 화면 생성과 초기 연결
// HUD·터치 UI를 만들고 현재 Pawn과 이후 빙의 변경에 체력 표시를 연결한다.
// ==================================================
// 기능: 시작: 로컬 플레이어용 HUD를 만들고 빙의 대상 변경에 연결한다. 환경에 따라 모바일 조작 위젯도 생성한다.
void ASynapseProjectPlayerController::BeginPlay()
{
	// 월드 시작 진입점이다. Super 처리 후 이 컴퓨터의 로컬 플레이어 화면에만 HUD를 만든다.
	Super::BeginPlay();

	if (IsLocalPlayerController())
	{
		// this는 위젯의 owning player 컨트롤러다. StaticClass는 생성할 UObject 클래스 정보를 반환한다.
		HUDWidget = CreateWidget<USynapseHUDWidget>(this, USynapseHUDWidget::StaticClass());
	}

	if (HUDWidget)
	{
		HUDWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
		HUDWidget->AddToPlayerScreen(0);

		// 이후 캐릭터가 배정되거나 바뀌면 다시 연결
		OnPossessedPawnChanged.AddUniqueDynamic(this, &ASynapseProjectPlayerController::HandlePossessedPawnChanged);

		// 이미 캐릭터가 배정돼 있다면 지금 연결
		//  델리게이트를 기다리기 전에 이미 조종 중인 Pawn을 직접 전달하여 초기 체력도 표시한다.
		HandlePossessedPawnChanged(nullptr, GetPawn());
	}

	// 로컬 플레이어 컨트롤러에만 터치 조작 UI를 만든다.
	if (ShouldUseTouchControls() && IsLocalPlayerController())
	{
		// 모바일 조작 위젯을 생성한다.
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// 플레이어 화면에 조작 UI를 추가한다.
			MobileControlsWidget->AddToPlayerScreen(0);
		}
		else
		{
			UE_LOG(LogSynapseProject, Error, TEXT("Could not spawn mobile controls widget."));
		}
	}
}

// ==================================================
// 컨트롤러 종료 정리
// 예약·체력 구독·화면 연결을 해제하고 실행 중 UI 참조를 비운다.
// ==================================================
// 기능: 종료: 빙의·체력 연결과 대화 타이머를 정리하고 HUD·대화 위젯을 화면에서 제거한다.
void ASynapseProjectPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// HandlePossessedPawnChanged(nullptr, nullptr)는 체력 연결과 대화 예약을 정리하는 기존 경로를 재사용한다.
	// RemoveFromParent는 화면 연결을 끊고 nullptr 대입은 멤버 참조를 비운다. UObject를 delete하지 않는다.
	GetWorldTimerManager().ClearTimer(DefeatScreenTimer);
	OnPossessedPawnChanged.RemoveDynamic(this, &ASynapseProjectPlayerController::HandlePossessedPawnChanged);

	// 새 pawn을 nullptr로 전달해 기존 체력 연결 해제
	HandlePossessedPawnChanged(nullptr, nullptr);

	if (HUDWidget)
	{
		HUDWidget->RemoveFromParent();
		HUDWidget = nullptr;
	}

	if (DialogueWidget)
	{
		DialogueWidget->RemoveFromParent();
		DialogueWidget = nullptr;
	}

	if (DefeatWidget)
	{
		DefeatWidget->RemoveFromParent();
		DefeatWidget = nullptr;
	}

	DefeatPostProcess = nullptr;

	Super::EndPlay(EndPlayReason);
	;
}