// 파일 역할: 전투 예제 체력바의 비율과 색상을 설정하는 위젯 인터페이스. 화면 구성은 연결된 위젯 구현이 담당한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 체력 위젯의 BP 갱신 지점을 선언한다.
// 연결해서 읽기: 캐릭터와 적이 SetLifePercentage/SetBarColor를 호출하며 실제 표시 구현은 BP 이벤트에 있다.
// 구분할 점: 대응 cpp에는 native 함수 본문이 없다. 비어 있는 cpp가 위젯 표시 로직이 없다는 뜻은 아니다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// BP 구현 지점: BlueprintImplementableEvent의 호출부는 C++에 있지만 해당 함수의 실제 처리는 위젯/액터 BP가 구현한다.


#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CombatLifeBar.generated.h"

// ==================================================
// 체력 비율·색상 BP 이벤트
// 캐릭터와 적이 SetLifePercentage/SetBarColor를 호출하며 실제 표시 구현은 BP 이벤트에 있다.
// ==================================================
/** 기본 체력바 사용자 위젯. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class UCombatLifeBar : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 전달한 0~1 비율로 체력바를 설정한다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Life Bar")
	// 학습 포인트: C++은 비율 값을 전달하고 위젯 BP가 BlueprintImplementableEvent의 실제 게이지 표현을 구현한다.
	void SetLifePercentage(float Percent);

	// 체력바를 채우는 색상을 설정한다.
	UFUNCTION(BlueprintImplementableEvent, Category = "Life Bar")
	void SetBarColor(FLinearColor Color);
};
