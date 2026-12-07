// 파일 역할: 전투 예제의 게임 모드. 예제 맵에서 사용할 기본 게임 규칙 클래스다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제용 게임 모드의 기반 타입이다.
// 연결해서 읽기: 현재 생성자에는 기본 Pawn/컨트롤러 지정 코드가 없다.
// 구분할 점: 이 C++ 파일만으로 현재 맵의 게임 모드나 BP 기본 클래스 설정을 확정할 수 없다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CombatGameMode.generated.h"

// ==================================================
// 전투 게임 모드 기반 타입
// 현재 생성자에는 기본 Pawn/컨트롤러 지정 코드가 없다.
// ==================================================
/** 3인칭 전투 게임의 기본 게임 모드. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ACombatGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACombatGameMode();
};
