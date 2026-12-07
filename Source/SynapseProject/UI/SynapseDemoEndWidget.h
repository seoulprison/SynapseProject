// 파일 역할: 데모 완료 안내와 게임 종료 버튼을 구성한다.
#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SynapseDemoEndWidget.generated.h"

UCLASS()
class SYNAPSEPROJECT_API USynapseDemoEndWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void QuitGame();
};