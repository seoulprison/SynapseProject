// 파일 역할: 빙의 대상의 체력을 HUD에 연결하고 대화 표시·숨김 타이머를 관리한다.
// Copyright Epic Games, Inc. All Rights Reserved.
#include "SynapseProjectPlayerController.h"
#include "UI/SynapseHUDWidget.h"
#include "UI/SynapseDialogueWidget.h"
#include "Components/SynapseHealthComponent.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

// ==================================================
// 체력 HUD 구독과 전달
// 현재 Pawn의 체력 알림을 연결하고 빙의 변경 때 구독을 새 대상으로 옮긴다.
// ==================================================
// 기능: 체력 알림 수신: 현재 체력/최대 체력을 비율로 바꾸어 HUD에 전달한다. 최대 체력 0으로 나누지 않게 처리한다.
void ASynapseProjectPlayerController::HandleHealthChanged(float PreviousHealth, float CurrentHealth, float MaxHealth)
{
	if (!HUDWidget)
	{
		return;
	}

	const float HealthRatio = MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f;
	// 체력 이벤트의 값 인자에서 비율만 계산한다. UI에 전달해도 체력 원본은 변경하지 않는다.

	HUDWidget->SetHealthRatio(HealthRatio);
	if (MaxHealth > 0.0f && CurrentHealth < PreviousHealth)
	{
		HUDWidget->NotifyHealthDamage((PreviousHealth - CurrentHealth) / MaxHealth);
	}
}

// 기능: 조종 캐릭터 변경: 이전 체력 이벤트 연결을 해제하고 새 컴포넌트를 구독한다. 다음 피해를 기다리지 않고 현재
// 체력도 즉시 표시한다.
void ASynapseProjectPlayerController::HandlePossessedPawnChanged(APawn* InOldPawn, APawn* NewPawn)
{
	HideDialogue();

	// 이전 캐릭터의 체력 이벤트 연결 해제
	// Get()은 약한 참조에서 현재 유효한 객체 포인터를 얻는다. 대상이 이미 사라졌으면 nullptr일 수 있다.
	if (USynapseHealthComponent* PreviousComponent = BoundHealthComponent.Get())
	{
		PreviousComponent->OnHealthChanged.RemoveDynamic(this, &ASynapseProjectPlayerController::HandleHealthChanged);
	}

	BoundHealthComponent.Reset();

	if (!HUDWidget)
	{
		return;
	}

	HUDWidget->SetHealthRatio(0.0f);

	if (!IsValid(NewPawn))
	{
		return;
	}

	// NewPawn 안의 기존 컴포넌트를 조회한다. 반환 포인터는 빌려 쓰며 컨트롤러가 새 체력 객체를 만들지 않는다.
	USynapseHealthComponent* HealthComponent = NewPawn->FindComponentByClass<USynapseHealthComponent>();

	if (!IsValid(HealthComponent))
	{
		return;
	}

	BoundHealthComponent = HealthComponent;

	// 체력이 바뀌면 HUD 갱신 함수 호출
	HealthComponent->OnHealthChanged.AddUniqueDynamic(this, &ASynapseProjectPlayerController::HandleHealthChanged);

	// 다음 피해를 기다리지 않고 현재 체력 표시
	HUDWidget->SetHealthRatio(HealthComponent->GetHealthRatio());
}

// ==================================================
// 대화 표시와 숨김 예약
// 대화 위젯을 재사용해 문장을 표시하고 숨길 시간을 갱신한다.
// ==================================================
// 기능: 대사 표시: 로컬 플레이어 화면에 위젯을 필요할 때 만들고 문장을 표시한다. 숨김 타이머를 5초로 다시 예약한다.
bool ASynapseProjectPlayerController::ShowDialogue(const FText& InText)
{
	// 대사 NPC에서 실제 호출된다. const FText&는 전달받은 텍스트를 읽고, 위젯의 SetText가 표시 내용을 반영한다.
	if (!IsLocalPlayerController())
	{
		return false;
	}

	if (!DialogueWidget)
	{
		DialogueWidget = CreateWidget<USynapseDialogueWidget>(this, USynapseDialogueWidget::StaticClass());
	}
	if (!DialogueWidget)
	{
		return false;
	}
	if (!DialogueWidget->IsInViewport() && !DialogueWidget->AddToPlayerScreen(10))
	{
		return false;
	}

	DialogueWidget->SetDialogueText(InText);
	DialogueWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	// 다음 대사가 표시되면 이전 숨김 예약을 갱신한다.
	// this와 HideDialogue를 나중에 호출할 대상으로 등록한다. false는 반복하지 않는 예약이라는 뜻이다.
	GetWorldTimerManager().SetTimer(DialogueHideTimer, this, &ASynapseProjectPlayerController::HideDialogue, 5.0f,
	                                false);
	return true;
}

// 기능: 대사 숨김: 예약 타이머를 해제하고 위젯을 접는다. 객체 자체는 재사용할 수 있게 유지한다.
void ASynapseProjectPlayerController::ExtendDialogueDisplay(float DurationSeconds)
{
	GetWorldTimerManager().SetTimer(DialogueHideTimer, this, &ASynapseProjectPlayerController::HideDialogue,
	                                FMath::Max(5.0f, DurationSeconds), false);
}

bool ASynapseProjectPlayerController::IsDialogueVisible() const
{
	return DialogueWidget && DialogueWidget->IsInViewport() &&
	       DialogueWidget->GetVisibility() != ESlateVisibility::Collapsed;
}

void ASynapseProjectPlayerController::HideDialogue()
{
	GetWorldTimerManager().ClearTimer(DialogueHideTimer);
	if (DialogueWidget)
	{
		DialogueWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
}