// 파일 역할: 상호작용으로 이동을 시작하는 발판. 실제 시간에 따른 이동은 블루프린트가 구현하고 완료 시 상태를 초기화한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 상호작용을 받아 발판 이동을 시작하고 중복 요청을 차단한다.
// 연결해서 읽기: bMoving을 설정하고 BP_MoveToTarget 이벤트를 호출하며 BP가 ResetInteraction으로 사용 상태를 복원한다.
// 구분할 점: 실제 시간에 따른 위치 변경은 C++에 없다. BP 구현을 확인하기 전 이동 경로나 완료 시점을 단정하지 않는다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// BP 구현 지점: BlueprintImplementableEvent의 호출부는 C++에 있지만 해당 함수의 실제 처리는 위젯/액터 BP가 구현한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SideScrollingInteractable.h"
#include "SideScrollingMovingPlatform.generated.h"

// ==================================================
// 발판 이동 요청과 BP 완료 연결
// bMoving을 설정하고 BP_MoveToTarget 이벤트를 호출하며 BP가 ResetInteraction으로 사용 상태를 복원한다.
// ==================================================
/** 다른 액터의 상호작용으로 움직이는 발판. 실제 이동은 블루프린트의 시간 지연 실행 노드가 담당한다. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ASideScrollingMovingPlatform : public AActor, public ISideScrollingInteractable
{
	GENERATED_BODY()

public:
	/** 생성자. */
	ASideScrollingMovingPlatform();

protected:
	/** 참이면 이동 중이므로 추가 상호작용을 무시한다. */
	bool bMoving = false;

	/** 월드 좌표 기준 발판 목적지. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moving Platform")
	FVector PlatformTarget;

	/** 목적지까지 이동하는 데 사용할 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moving Platform",
		meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float MoveDuration = 5.0f;

	/** 참이면 발판은 한 번만 이동한다. */
	UPROPERTY(EditAnywhere, Category = "Moving Platform")
	bool bOneShot = false;

public:
	// 상호작용 인터페이스 구현 시작.

	/** 다른 액터가 요청한 상호작용을 수행한다. */
	virtual void Interaction(AActor* Interactor) override;

	// 상호작용 인터페이스 구현 끝.

	/** 상호작용 상태를 초기화한다. 발판을 다시 쓰려면 블루프린트에서 호출해야 한다. */
	UFUNCTION(BlueprintCallable, Category = "Moving Platform")
	virtual void ResetInteraction();

protected:
	/** 블루프린트가 실제 발판 이동을 구현하는 함수. */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Moving Platform",
		meta = (DisplayName = "Move to Target"))
	void BP_MoveToTarget();
};
