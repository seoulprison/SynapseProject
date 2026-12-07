// 파일 역할: 로컬 입력 매핑 컨텍스트와 모바일 터치 조작 사용 여부를 설정한다.
// Copyright Epic Games, Inc. All Rights Reserved.
#include "SynapseProjectPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Widgets/Input/SVirtualJoystick.h"

// ==================================================
// 로컬 입력 매핑과 터치 조건
// LocalPlayer에 매핑 컨텍스트를 추가하고 터치 UI 사용 조건을 판정한다.
// ==================================================
// 기능: 입력 설정: 로컬 플레이어의 입력 서브시스템에 공통 매핑과 모바일 제외 매핑을 조건에 맞게 추가한다.
void ASynapseProjectPlayerController::SetupInputComponent()
{
	// 엔진 입력 준비 진입점이다. 캐릭터의 액션→함수 연결과 달리 이곳은 키→액션 매핑 컨텍스트를 등록한다.
	Super::SetupInputComponent();

	// 로컬 플레이어 컨트롤러에만 입력 매핑 컨텍스트를 추가한다.
	if (IsLocalPlayerController())
	{
		// 입력 매핑 컨텍스트를 추가한다.
		// 서브시스템은 LocalPlayer가 제공하는 기존 객체다. 여기서 new하거나 수명을 직접 관리하지 않는다.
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

// 기능: 플랫폼의 터치 UI 권장 여부 또는 강제 터치 설정 중 하나라도 참이면 터치 조작을 사용한다.
bool ASynapseProjectPlayerController::ShouldUseTouchControls() const
{
	// 모바일 환경인지 또는 터치 조작을 강제로 사용할지 확인한다.
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}