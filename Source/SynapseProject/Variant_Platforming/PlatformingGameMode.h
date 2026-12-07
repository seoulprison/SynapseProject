// 파일 역할: 플랫포밍 예제의 게임 모드. 예제 맵의 기본 규칙 클래스로 사용한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플랫폼 예제 게임 모드의 기반 타입이다.
// 연결해서 읽기: 현재 생성자 본문에는 기본 클래스 선택이나 게임 규칙 구현이 없다.
// 구분할 점: 실제 사용 게임 모드는 맵/BP/설정 연결까지 확인해야 하므로 소스 이름만으로 활성 여부를 판단하지 않는다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PlatformingGameMode.generated.h"

// ==================================================
// 플랫폼 게임 모드 기반 타입
// 현재 생성자 본문에는 기본 클래스 선택이나 게임 규칙 구현이 없다.
// ==================================================
/** 3인칭 플랫포밍 게임의 기본 게임 모드. */
UCLASS()
class APlatformingGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	/** 생성자. */
	APlatformingGameMode();
};
