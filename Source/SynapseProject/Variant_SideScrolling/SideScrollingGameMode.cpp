// 파일 역할: 횡스크롤 예제의 획득 개수와 UI를 관리한다. 첫 아이템 획득 시 UI를 보여준다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 획득 개수와 화면 위젯을 관리한다.
// 연결해서 읽기: BeginPlay에서 UserInterfaceClass로 위젯을 생성하고 ProcessPickup이 카운트와 UpdatePickups를 갱신한다.
// 구분할 점: TSubclassOf는 위젯 클래스, TObjectPtr는 생성된 위젯 인스턴스 참조다. 실제 표시 디자인은 BP 이벤트 영역이다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.


#include "SideScrollingGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"
#include "SideScrollingUI.h"
#include "SideScrollingPickup.h"

// ==================================================
// 획득 수와 화면 위젯 관리
// BeginPlay에서 UserInterfaceClass로 위젯을 생성하고 ProcessPickup이 카운트와 UpdatePickups를 갱신한다.
// ==================================================
// 기능: 초기화.
void ASideScrollingGameMode::BeginPlay()
{
	Super::BeginPlay();

	// 게임 UI를 생성한다.
	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(GetWorld(), 0);

	UserInterface = CreateWidget<USideScrollingUI>(OwningPlayer, UserInterfaceClass);

	check(UserInterface);
}

// 기능: 다른 액터가 보낸 상호작용 이벤트를 받는다.
// 학습 포인트: 호출 주체: Pickup의 overlap 처리다. 개수를 늘리고 첫 획득에 화면에 추가한 뒤 BP 표시 갱신을 요청한다.
void ASideScrollingGameMode::ProcessPickup()
{
	// 획득한 아이템 개수를 증가시킨다.
	++PickupsCollected;

	// 첫 아이템 획득이면 UI를 표시한다.
	if (PickupsCollected == 1)
	{
		UserInterface->AddToViewport(0);
	}

	// UI의 아이템 개수를 갱신한다.
	UserInterface->UpdatePickups(PickupsCollected);
}
