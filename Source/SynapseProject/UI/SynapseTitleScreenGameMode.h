// 파일 역할: 캐릭터 없는 타이틀의 컨트롤러/위젯과 Enter 입력 후 DormSlum 이동을 관리한다.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "SynapseTitleScreenGameMode.generated.h"

UCLASS()
class SYNAPSEPROJECT_API ASynapseTitleScreenPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASynapseTitleScreenPlayerController();
	UFUNCTION(BlueprintCallable, Category = "Title")
	void StartGame();

	UPROPERTY(EditDefaultsOnly, Category = "Title")
	TSoftObjectPtr<UWorld> GameplayMap;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<class USynapseTitleScreenWidget> TitleWidget;
	FTimerHandle StartTimer;
	bool bStarting = false;
	void OpenGameplayMap();
};

UCLASS()
class SYNAPSEPROJECT_API ASynapseTitleScreenGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASynapseTitleScreenGameMode();
};