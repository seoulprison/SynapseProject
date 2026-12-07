// 파일 역할: 플랫포밍 예제의 입력 매핑과 재생성 담당. 조종 캐릭터가 제거되면 플레이어 시작 지점에 다시 생성한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플랫폼 예제의 입력 매핑·터치 UI·PlayerStart 재생성을 담당한다.
// 연결해서 읽기: Pawn 제거 이벤트에서 첫 PlayerStart를 찾아 CharacterClass로 새 액터를 생성하고 빙의한다.
// 구분할 점: CharacterClass는 클래스 참조, 새 캐릭터 포인터는 생성 결과다. 기존 Pawn을 재활용하는 풀 구현은 아니다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 생성 읽기: SpawnActor는 월드에 새 액터 인스턴스를 만든다. 반환 포인터를 받은 함수가 delete로 제거하는 구조가 아니다.


#include "Variant_Platforming/PlatformingPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "PlatformingCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Blueprint/UserWidget.h"
#include "SynapseProject.h"
#include "Widgets/Input/SVirtualJoystick.h"

// ==================================================
// 플랫폼 입력 매핑과 터치 UI
// Pawn 제거 이벤트에서 첫 PlayerStart를 찾아 CharacterClass로 새 액터를 생성하고 빙의한다.
// ==================================================
// 기능: 게임 실행 초기화.
void APlatformingPlayerController::BeginPlay()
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
void APlatformingPlayerController::SetupInputComponent()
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
// Pawn 제거와 PlayerStart 재생성
// 제거 이벤트 뒤 첫 시작 지점에서 새 캐릭터를 생성·빙의하고 터치 조건을 조회한다.
// ==================================================
// 기능: 조종할 폰을 초기화한다.
void APlatformingPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// 폰의 제거 이벤트를 구독한다.
	InPawn->OnDestroyed.AddDynamic(this, &APlatformingPlayerController::OnPawnDestroyed);
}

// 기능: 조종하던 폰이 제거되면 호출된다.
void APlatformingPlayerController::OnPawnDestroyed(AActor* DestroyedActor)
{
	// 플레이어 시작 지점을 찾는다.
	TArray<AActor*> ActorList;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), ActorList);

	if (ActorList.Num() > 0)
	{
		// 플레이어 시작 지점에 캐릭터를 생성한다.
		const FTransform SpawnTransform = ActorList[0]->GetActorTransform();

		if (APlatformingCharacter* RespawnedCharacter =
			GetWorld()->SpawnActor<APlatformingCharacter>(CharacterClass, SpawnTransform))
		{
			// 캐릭터를 빙의하여 조종한다.
			Possess(RespawnedCharacter);
		}
	}
}

// 기능: UMG 터치 조작을 사용해야 하면 참을 반환한다.
bool APlatformingPlayerController::ShouldUseTouchControls() const
{
	// 모바일 환경인지 또는 터치 조작을 강제로 사용할지 확인한다.
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
