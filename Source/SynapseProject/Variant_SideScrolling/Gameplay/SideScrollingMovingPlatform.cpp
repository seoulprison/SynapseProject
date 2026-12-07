// 파일 역할: 상호작용으로 이동을 시작하는 발판. 실제 시간에 따른 이동은 블루프린트가 구현하고 완료 시 상태를 초기화한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 상호작용을 받아 발판 이동을 시작하고 중복 요청을 차단한다.
// 연결해서 읽기: bMoving을 설정하고 BP_MoveToTarget 이벤트를 호출하며 BP가 ResetInteraction으로 사용 상태를 복원한다.
// 구분할 점: 실제 시간에 따른 위치 변경은 C++에 없다. BP 구현을 확인하기 전 이동 경로나 완료 시점을 단정하지 않는다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.


#include "SideScrollingMovingPlatform.h"
#include "Components/SceneComponent.h"

// ==================================================
// 발판 이동 요청과 BP 완료 연결
// bMoving을 설정하고 BP_MoveToTarget 이벤트를 호출하며 BP가 ResetInteraction으로 사용 상태를 복원한다.
// ==================================================
// 기능: 생성자.
ASideScrollingMovingPlatform::ASideScrollingMovingPlatform()
{
	PrimaryActorTick.bCanEverTick = false;

	// 루트 컴포넌트를 만든다.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

// 기능: 다른 액터가 요청한 상호작용을 수행한다.
// 학습 포인트: BP 호출 경계: C++은 bMoving을 기록하고 이벤트를 호출한다. 실제 위치 갱신과 완료 시 ResetInteraction 호출은 BP 구현에서 확인한다.
void ASideScrollingMovingPlatform::Interaction(AActor* Interactor)
{
	// 이미 이동 중이면 상호작용을 무시한다.
	if (bMoving)
	{
		return;
	}

	// 이동 중임을 기록한다.
	bMoving = true;

	// 실제 이동 처리는 블루프린트에 넘긴다.
	BP_MoveToTarget();
}

// 기능: 상호작용 상태를 초기화한다. 발판을 다시 쓰려면 블루프린트에서 호출해야 한다.
void ASideScrollingMovingPlatform::ResetInteraction()
{
	// 한 번만 움직이는 발판이면 무시한다.
	if (bOneShot)
	{
		return;
	}

	// 이동 중 표시를 해제한다.
	bMoving = false;
}
