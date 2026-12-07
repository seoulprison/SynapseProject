// 파일 역할: 타이틀 배경·깜빡이는 시작 안내·Enter 입력과 시작 암전 표시를 구성한다.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SynapseTitleScreenWidget.generated.h"

UCLASS()
class SYNAPSEPROJECT_API USynapseTitleScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	USynapseTitleScreenWidget(const FObjectInitializer& ObjectInitializer);
	void ShowStarting();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UPROPERTY()
	TObjectPtr<class UTexture2D> BackgroundTexture;
	UPROPERTY(Transient)
	TObjectPtr<class UTextBlock> StartPrompt;
	UPROPERTY(Transient)
	TObjectPtr<class UBorder> FadeOverlay;
	float AnimationSeconds = 0.f;
	float FadeSeconds = 0.f;
	bool bStarting = false;
};