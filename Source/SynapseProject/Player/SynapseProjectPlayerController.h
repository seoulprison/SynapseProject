// 파일 역할: 로컬 플레이어의 입력 매핑과 HUD·대화 표시를 관리한다. 조종 캐릭터가 바뀔 때 체력 이벤트 구독도 새 캐릭터로
// 옮긴다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다. Copyright Epic
// Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SynapseProjectPlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;
class USynapseHUDWidget;
class USynapseDialogueWidget;
class USynapseDefeatWidget;
class APawn;
class USynapseHealthComponent;

/** 3인칭 게임의 기본 플레이어 컨트롤러. 입력 매핑을 관리한다. */
// Pawn은 월드의 조종 대상, Controller는 조종/로컬 화면의 관리자다. 빙의 변경 시 새 Pawn의 체력으로 HUD를 연결한다.
UCLASS(abstract)
class ASynapseProjectPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	// ── NPC·한소라·패배 위젯이 전달하는 요청 ──
	// ShowDialogue는 대사 NPC, ScheduleDefeatScreen은 한소라 사망 처리,
	// SetDefeatPostProcessAmount는 패배 위젯의 Tick에서 실제 C++ 호출된다.
	// 대사 표시: 로컬 플레이어 화면에 위젯을 필요할 때 만들고 문장을 표시한다. 숨김 타이머를 5초로 다시 예약한다.
	bool ShowDialogue(const FText& InText);
	void ExtendDialogueDisplay(float DurationSeconds);

	// 마지막 문장이 아직 화면에 남아 있으면 출발 요청으로 처리하지 않는다.
	bool IsDialogueVisible() const;

	// 사망 연출 길이만큼 기다린 뒤 패배 화면을 표시한다. 같은 사망에서 여러 번 요청해도 한 번만 예약한다.
	void ScheduleDefeatScreen(float DelaySeconds);

	// 패배 위젯의 진행도에 맞춰 화면을 흑백으로 전환한다.
	void SetDefeatPostProcessAmount(float Amount);

protected:
	// ── 입력 매핑 에셋과 생성할 UI 종류 ──
	// TArray는 값 컨테이너, 내부 포인터는 에셋 참조다. TSubclassOf는 실제 위젯 객체가 아닌 클래스 참조다.
	/** 입력 매핑 컨텍스트 목록. */
	UPROPERTY(EditAnywhere, Category = "Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** 입력 매핑 컨텍스트 목록. */
	UPROPERTY(EditAnywhere, Category = "Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** 생성할 모바일 조작 위젯 클래스. */
	UPROPERTY(EditAnywhere, Category = "Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** 생성된 모바일 조작 위젯 참조. */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** 참이면 모바일이 아니어도 UMG 터치 조작 UI를 사용한다. */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** 게임 실행 초기화. */
	// 시작: 로컬 플레이어용 HUD를 만들고 빙의 대상 변경에 연결한다. 환경에 따라 모바일 조작 위젯도 생성한다.
	virtual void BeginPlay() override;

	/** 입력 매핑 컨텍스트 설정. */
	// 입력 설정: 로컬 플레이어의 입력 서브시스템에 공통 매핑과 모바일 제외 매핑을 조건에 맞게 추가한다.
	virtual void SetupInputComponent() override;

	/** UMG 터치 조작을 사용해야 하면 참을 반환한다. */
	// 플랫폼의 터치 UI 권장 여부 또는 강제 터치 설정 중 하나라도 참이면 터치 조작을 사용한다.
	bool ShouldUseTouchControls() const;

	// ── 실행 중 생성한 UI와 연출 상태 ──
	// UPROPERTY의 TObjectPtr는 UObject 참조를 추적한다. Transient는 저장하지 않겠다는 속성이다.
	UPROPERTY(Transient)
	TObjectPtr<USynapseHUDWidget> HUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<USynapseDialogueWidget> DialogueWidget;

	UPROPERTY(Transient)
	TObjectPtr<USynapseDefeatWidget> DefeatWidget;

	UPROPERTY(Transient)
	TObjectPtr<class UPostProcessComponent> DefeatPostProcess;

	// FTimerHandle은 예약을 식별하는 값이다. TimerManager가 콜백을 관리하며 EndPlay에서 예약을 해제한다.
	FTimerHandle DialogueHideTimer;
	FTimerHandle DefeatScreenTimer;
	bool bDefeatScreenScheduled = false;
	// 대사 숨김: 예약 타이머를 해제하고 위젯을 접는다. 객체 자체는 재사용할 수 있게 유지한다.
	void HideDialogue();
	void ShowDefeatScreen();

	UFUNCTION()
	// 체력 알림 수신: 현재 체력/최대 체력을 비율로 바꾸어 HUD에 전달한다. 최대 체력 0으로 나누지 않게 처리한다.
	void HandleHealthChanged(float PreviousHealth, float CurrentHealth, float MaxHealth);

	// 현재 HUD와 연결된 체력 컴포넌트
	//  약한 참조이므로 이전 Pawn/컴포넌트를 살려 두지 않는다. HUD.cpp에서 Get() 결과를 검사하고 구독을 해제한다.
	UPROPERTY(Transient)
	TWeakObjectPtr<USynapseHealthComponent> BoundHealthComponent;

	UFUNCTION()
	// 조종 캐릭터 변경: 이전 체력 이벤트 연결을 해제하고 새 컴포넌트를 구독한다. 다음 피해를 기다리지 않고 현재 체력도
	// 즉시 표시한다.
	void HandlePossessedPawnChanged(APawn* InOldPawn, APawn* NewPawn);

	// 종료: 빙의·체력 연결과 대화 타이머를 정리하고 HUD·대화 위젯을 화면에서 제거한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};