// 파일 역할: 횡스크롤 예제의 획득 개수와 UI를 관리한다. 첫 아이템 획득 시 UI를 보여준다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 획득 개수와 화면 위젯을 관리한다.
// 연결해서 읽기: BeginPlay에서 UserInterfaceClass로 위젯을 생성하고 ProcessPickup이 카운트와 UpdatePickups를 갱신한다.
// 구분할 점: TSubclassOf는 위젯 클래스, TObjectPtr는 생성된 위젯 인스턴스 참조다. 실제 표시 디자인은 BP 이벤트 영역이다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// 포인터 읽기: TObjectPtr<T>는 객체 참조를 감싼 타입이다. UPROPERTY와 함께 추적되며 .Get()은 T* 접근을 제공한다.
// 클래스/인스턴스 구분: TSubclassOf<T>는 T 계열의 생성 가능한 클래스 참조이고, T*는 생성된 객체의 주소를 가리킨다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SideScrollingGameMode.generated.h"

class USideScrollingUI;

// ==================================================
// 획득 수와 화면 위젯 관리
// BeginPlay에서 UserInterfaceClass로 위젯을 생성하고 ProcessPickup이 카운트와 UpdatePickups를 갱신한다.
// ==================================================
/** 게임 UI를 생성·관리하고 플레이어가 획득한 아이템 수를 세는 횡스크롤 게임 모드. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ASideScrollingGameMode : public AGameModeBase
{
	GENERATED_BODY()

protected:
	/** 게임 시작 시 생성할 UI 위젯 클래스. */
	UPROPERTY(EditAnywhere, Category = "UI")
	// 학습 포인트: 클래스 참조: CreateWidget에 전달할 위젯 타입이다. 생성된 실제 위젯은 아래 UserInterface가 가리킨다.
	TSubclassOf<USideScrollingUI> UserInterfaceClass;

	/** 게임 사용자 인터페이스 위젯. */
	UPROPERTY(BlueprintReadOnly, Category = "UI")
	// 학습 포인트: 객체 참조: BeginPlay에서 만든 위젯 인스턴스를 UPROPERTY로 보관한다. 클래스 자체를 보관하는 필드와 구분한다.
	TObjectPtr<USideScrollingUI> UserInterface;

	/** 플레이어가 획득한 아이템 수. */
	UPROPERTY(BlueprintReadOnly, Category = "Pickups")
	int32 PickupsCollected = 0;

protected:
	/** 초기화. */
	virtual void BeginPlay() override;

public:
	/** 다른 액터가 보낸 상호작용 이벤트를 받는다. */
	virtual void ProcessPickup();
};
