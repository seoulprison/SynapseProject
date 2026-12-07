// 파일 역할: 전투 예제의 입력과 재생성 담당. 폰 제거 이벤트에 반응하여 체크포인트 변환으로 새 캐릭터를 생성하고 빙의한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제의 입력 매핑·터치 UI·체크포인트 재생성을 담당한다.
// 연결해서 읽기: 빙의한 Pawn의 제거 이벤트를 받고 CharacterClass로 새 캐릭터를 생성하여 Possess한다.
// 구분할 점: TSubclassOf는 생성할 클래스 참조이며 이미 생성된 캐릭터 포인터가 아니다. 재생성은 풀 재사용이 아니다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 생성 읽기: SpawnActor는 월드에 새 액터 인스턴스를 만든다. 반환 포인터를 받은 함수가 delete로 제거하는 구조가 아니다.


#include "Variant_Combat/CombatPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "CombatCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Blueprint/UserWidget.h"
#include "SynapseProject.h"
#include "Widgets/Input/SVirtualJoystick.h"

// ==================================================
// 전투 입력 매핑과 터치 UI
// 빙의한 Pawn의 제거 이벤트를 받고 CharacterClass로 새 캐릭터를 생성하여 Possess한다.
// ==================================================
// 기능: 게임 실행 초기화.
void ACombatPlayerController::BeginPlay()
{
	Super::BeginPlay();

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

// 기능: 입력 연결을 초기화한다.
void ACombatPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// 로컬 플레이어 컨트롤러에만 입력 매핑 컨텍스트를 추가한다.
	if (IsLocalPlayerController())
	{
		// 입력 매핑 컨텍스트를 추가한다.
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// 모바일 터치 입력을 사용하지 않는 경우에만 이 매핑들을 추가한다.
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
}

// ==================================================
// Pawn 수명·체크포인트 재생성
// 제거 이벤트를 구독하고 저장한 변환에서 새 캐릭터를 생성·빙의하며 터치 사용 조건을 조회한다.
// ==================================================
// 기능: 조종할 폰을 초기화한다.
// 학습 포인트: 호출 주체: 엔진이 Pawn 빙의 시 호출한다. Pawn의 OnDestroyed에 콜백을 연결하여 이후 재생성 흐름을 준비한다.
void ACombatPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// 폰의 제거 이벤트를 구독한다.
	InPawn->OnDestroyed.AddDynamic(this, &ACombatPlayerController::OnPawnDestroyed);
}

// 기능: 캐릭터 재생성 변환을 갱신한다.
void ACombatPlayerController::SetRespawnTransform(const FTransform& NewRespawn)
{
	// 새 재생성 위치·회전·크기를 저장한다.
	RespawnTransform = NewRespawn;
}

// 기능: 조종하던 폰이 제거되면 호출된다.
// 학습 포인트: 이벤트 흐름: Pawn 제거 통지 → 저장한 RespawnTransform에서 새 CharacterClass 생성 → 성공 시 Possess 순서다.
void ACombatPlayerController::OnPawnDestroyed(AActor* DestroyedActor)
{
	// 저장된 변환으로 새 캐릭터를 생성한다.
	if (ACombatCharacter* RespawnedCharacter =
		GetWorld()->SpawnActor<ACombatCharacter>(CharacterClass, RespawnTransform))
	{
		// 캐릭터를 빙의하여 조종한다.
		Possess(RespawnedCharacter);
	}
}

// 기능: UMG 터치 조작을 사용해야 하면 참을 반환한다.
bool ACombatPlayerController::ShouldUseTouchControls() const
{
	// 모바일 환경인지 또는 터치 조작을 강제로 사용할지 확인한다.
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
