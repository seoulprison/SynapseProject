// 파일 역할: 도입/이동 컷신의 재생·바인딩·배우/UI 숨김·입력 잠금·복구와 완료 후 맵 이동을 관리한다.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Blueprint/UserWidget.h"
#include "SynapseDormSlumIntroDirector.generated.h"

class ULevelSequence;
class ULevelSequencePlayer;
class ALevelSequenceActor;
class USynapseDialogueWidget;
class APlayerController;
class ASynapseHumanEncounterManager;
class ASynapseDemogorgonBoss;
struct FStreamableHandle;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSynapseIntroFinished, bool, bCompleted);

USTRUCT(BlueprintType)
struct FSynapseCinematicSubtitle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0"))
	float StartSeconds = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0"))
	float EndSeconds = 1.f;
};

// 맵에는 이 액터만 배치한다. 게임 캐릭터/게임모드를 수정하지 않고 컷씬을 연결한다.
UCLASS()
class SYNAPSEPROJECT_API ASynapseDormSlumIntroDirector : public AActor
{
	GENERATED_BODY()

public:
	ASynapseDormSlumIntroDirector();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro")
	TSoftObjectPtr<ULevelSequence> IntroSequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro")
	bool bAutoPlay = true;

	// HumanFight는 전투 중 컷씬 에셋을 미리 읽어 시작 시 동기 로딩을 피한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Performance")
	bool bPreloadHumanFightIntro = true;

	// 전투가 끝난 실제 위치에 상대 좌표로 작성한 시퀀스를 배치한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro")
	bool bUseDirectorTransformOrigin = false;

	UPROPERTY(BlueprintAssignable, Category = "Intro")
	FSynapseIntroFinished OnIntroFinished;

	UFUNCTION(BlueprintPure, Category = "Intro")
	double GetIntroTimeSeconds() const;

	// 이 맵의 전투 관리자만 구독한다. 비어 있으면 기존 도착 컷씬 동작을 유지한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Encounter")
	TObjectPtr<ASynapseHumanEncounterManager> EncounterTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Encounter", meta = (ClampMin = "0"))
	float EncounterDelaySeconds = 2.f;

	// 보스 도착 컷씬 중 자동 교전을 잠시 막고, 종료/실패/제거 시 원래 설정으로 복구한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Encounter")
	bool bSuspendBossCombatDuringIntro = false;

	// 도착 자연 완료 뒤 지정한 실제 보스만 플레이어와 교전시킨다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Encounter")
	TObjectPtr<ASynapseDemogorgonBoss> BossEncounterTarget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Dialogue")
	TArray<FSynapseCinematicSubtitle> SubtitleLines;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Dialogue")
	FText CallLine;
	// 게임 조작 복구 직후 표시하는 안내. 다음 맵으로 이동하는 컷신에는 표시하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Dialogue")
	FText FinishMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Dialogue")
	float CallStartSeconds = 13.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Dialogue")
	float CallEndSeconds = 15.0f;

	// 자연 재생 완료 때만 이동한다. Stop/EndPlay/로드 실패는 맵 이동을 발생시키지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Travel")
	TSoftObjectPtr<UWorld> NextMap;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Binding")
	TObjectPtr<AActor> BoundActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Binding")
	FName ActorBindingTag;

	// 걷는 컷씬 끝 위치로 실제 플레이어를 연결해 PlayerStart로 되돌아가는 점프를 막는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Player")
	bool bMovePlayerOnFinish = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intro|Player")
	FTransform PlayerFinishTransform;

	UFUNCTION(BlueprintCallable, Category = "Intro")
	void StartIntro();

	UFUNCTION(BlueprintPure, Category = "Intro")
	bool IsIntroPlaying() const { return bPlaying; }

	// 재생 완료/외부 Stop/액터 제거 모두 같은 복구 경로를 사용한다.
	UFUNCTION(BlueprintCallable, Category = "Intro")
	void FinishIntro();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleSequenceFinished();

	UFUNCTION()
	void HandleSequenceStopped();

	UFUNCTION()
	void HandleEncounterCompleted();

	void TryStartEncounterIntro();
	void SuspendBosses();

	void TryStartIntro();
	void PreloadIntroAssets();
	void SetSubtitleVisible(bool bVisible);
	void HideGameplayWidgets();
	void HideGameplayActors();
	void ConfigureIntroVisual();

	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> SequencePlayer;

	UPROPERTY(Transient)
	TObjectPtr<ALevelSequenceActor> SequenceActor;

	UPROPERTY(Transient)
	TObjectPtr<USynapseDialogueWidget> SubtitleWidget;

	TWeakObjectPtr<APlayerController> PlayerController;
	TWeakObjectPtr<APawn> PlayerPawn;
	bool bPlayerDamageStateCaptured = false;
	bool bPreviousPlayerCanBeDamaged = true;
	TArray<TPair<TWeakObjectPtr<AActor>, bool>> HiddenActors;
	TArray<TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>> HiddenWidgets;
	FTimerHandle StartTimer;
	FTimerHandle StopTimer;
	FTimerHandle EncounterTimer;
	bool bEncounterQueued = false;
	TArray<TPair<TWeakObjectPtr<ASynapseDemogorgonBoss>, bool>> SuspendedBosses;
	double WaitStartedAt = 0.0;
	float WidgetScanSeconds = 0.0f;
	bool bPlaying = false;
	bool bSubtitleVisible = false;
	bool bWaiting = false;
	bool bVisualConfigured = false;
	bool bPreviousMouseCursor = false;
	bool bNaturalFinish = false;
	bool bSuppressFinishMessage = false;
	bool bUseAsyncIntroLoading = false;
	bool bIntroPreloadRequested = false;
	TSharedPtr<FStreamableHandle> IntroPreloadHandle;
};