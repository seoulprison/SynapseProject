// 파일 역할: 횡스크롤 예제의 획득 개수를 보여주는 UI. 갱신 요청을 위젯 구현에 전달하는 선언을 제공한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 획득 개수 표시의 BP 갱신 지점을 선언한다.
// 연결해서 읽기: 게임 모드가 UpdatePickups를 호출하고 위젯 BP가 실제 표시 처리를 구현한다.
// 구분할 점: 현재 cpp는 include만 있다. BlueprintImplementableEvent의 native 본문은 여기에 추가되어 있지 않다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// BP 구현 지점: BlueprintImplementableEvent의 호출부는 C++에 있지만 해당 함수의 실제 처리는 위젯/액터 BP가 구현한다.


#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SideScrollingUI.generated.h"

// ==================================================
// 획득 개수 BP 표시 이벤트
// 게임 모드가 UpdatePickups를 호출하고 위젯 BP가 실제 표시 처리를 구현한다.
// ==================================================
/** 획득한 아이템 수를 표시하고 관리하는 횡스크롤 게임 UI. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class USideScrollingUI : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 위젯에 표시하는 획득 개수를 갱신한다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "UI")
	void UpdatePickups(int32 Amount);
};
