// 파일 역할: 게임 규칙의 진입점. 현재 의뢰 수락 요청을 게임 흐름 관리자에 전달하며 컷씬 연결 전에는 즉시 완료한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SynapseProjectGameMode.generated.h"

/** 3인칭 게임의 기본 게임 모드. */

// 책임: 의뢰 수락 요청을 GameInstance의 흐름 관리자에게 전달하는 AGameModeBase 파생 클래스.
// UCLASS(abstract): 이 네이티브 기본 클래스를 직접 배치/생성하기 위한 설정이 아니다.
// 생성/소유: 실제 GameMode는 월드의 게임 모드 설정에 따라 엔진이 생성·관리한다. 어떤 BP가 선택됐는지는 이 헤더로 확정할
// 수 없다. GENERATED_BODY는 반영 코드와 Super 등 엔진 연결을 생성한다.
UCLASS(abstract)
class ASynapseProjectGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	// ==================================================
	// Game Rules Entry
	// 기본 구성과 의뢰 수락 진입점. 현재 AcceptContract는 컷신 완료를 기다리지 않는다.
	// ==================================================
	/** 생성자. */
	ASynapseProjectGameMode();

	// 의뢰 수락 진입점: 게임 인스턴스의 흐름 관리자를 얻어 시작과 완료를 차례로 요청한다. 현재는 컷씬 없이 즉시
	// 완료하는 시험 흐름이다. UFUNCTION이 없는 일반 C++ 함수다. 이 선언만으로 BP에서 직접 호출할 수 있는 노드가 되지는
	// 않는다.
	bool AcceptContract();
};