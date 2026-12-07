// 파일 역할: 한소라 사망 연출이 끝난 뒤 표시되는 전체 화면 패배 메뉴를 구성하고 등장 애니메이션을 재생한다.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SynapseDefeatWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;

// PlayerController가 사망 연출 뒤 생성한다. 메뉴 동작과 등장 연출은 이 위젯, 입력 모드/BGM/후처리는 컨트롤러가 맡는다.
UCLASS()
class SYNAPSEPROJECT_API USynapseDefeatWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	USynapseDefeatWidget(const FObjectInitializer& ObjectInitializer);

protected:
	// 엔진이 초기화 때 트리를 만들고 갱신 때 연출 시간을 진행시킨다. override는 UUserWidget의 가상 함수 재정의다.
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	// ── WidgetTree가 만든 자식과 재생할 음향 ──
	// 반영된 TObjectPtr/배열이 자식 UObject와 에셋을 추적한다. Transient는 저장하지 않는 실행용 참조다.
	UPROPERTY(Transient)
	TObjectPtr<class UBorder> Darkness;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DeathTitle;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> MenuBox;

	UPROPERTY(Transient)
	TObjectPtr<UButton> ContinueButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> LoadGameButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> QuitGameButton;

	UPROPERTY(Transient)
	TArray<TObjectPtr<class UBorder>> Separators;

	UPROPERTY()
	TObjectPtr<class USoundBase> GameOverSound;

	// ── 등장 연출 진행도와 버튼 수신 함수 ──
	// UFUNCTION은 동적 OnClicked가 함수 이름으로 수신 함수를 찾을 수 있도록 반영한다.
	float SequenceTime = 0.0f;
	bool bMenuCanReceiveInput = false;

	UFUNCTION()
	void ContinueGame();

	UFUNCTION()
	void QuitGame();

	// 트리 안에서 만든 기존 자식 포인터를 반환한다. 호출자가 delete하거나 별도 소유하지 않는다.
	UButton* CreateMenuButton(const FText& Label, bool bEnabled);
	void AddSeparator();
};