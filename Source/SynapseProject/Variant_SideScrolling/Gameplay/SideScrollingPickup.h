// 파일 역할: 플레이어가 닿으면 게임 모드의 획득 수를 늘리고 중복 충돌을 끈다. 후속 효과와 제거는 블루프린트에 맡긴다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플레이어 획득을 횡스크롤 게임 모드에 전달한다.
// 연결해서 읽기: Sphere overlap에서 플레이어/게임 모드를 확인하고 ProcessPickup 후 충돌을 끄며 BP_OnPickedUp을 호출한다.
// 구분할 점: 획득 수 증가는 게임 모드, 효과와 제거는 BP 이벤트 영역이다. cpp가 Destroy를 직접 호출하지 않는다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// BP 구현 지점: BlueprintImplementableEvent의 호출부는 C++에 있지만 해당 함수의 실제 처리는 위젯/액터 BP가 구현한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SideScrollingPickup.generated.h"

class USphereComponent;

// ==================================================
// 아이템 감지와 획득 전달
// Sphere overlap에서 플레이어/게임 모드를 확인하고 ProcessPickup 후 충돌을 끄며 BP_OnPickedUp을 호출한다.
// ==================================================
/** 게임 모드의 획득 개수를 증가시키는 횡스크롤용 아이템. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ASideScrollingPickup : public AActor
{
	GENERATED_BODY()

	/** 아이템의 구형 감지 영역. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USphereComponent* Sphere;

public:
	/** 생성자. */
	ASideScrollingPickup();

protected:
	/** 아이템 획득 충돌을 처리한다. */
	UFUNCTION()
	void BeginOverlap(AActor* OverlappedActor, AActor* OtherActor);

	/** 획득 효과 재생을 블루프린트에 맡긴다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Pickup", meta = (DisplayName = "On Picked Up"))
	void BP_OnPickedUp();
};
