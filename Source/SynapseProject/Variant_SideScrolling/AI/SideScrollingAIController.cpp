// 파일 역할: 횡스크롤 NPC의 상태 트리 실행 컨트롤러. 상태 트리가 이동과 대상 탐색을 결정하도록 구성한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 AI의 StateTreeAIComponent를 소유하는 컨트롤러다.
// 연결해서 읽기: 생성자에서 컴포넌트를 생성하고 빙의 시 로직 시작과 Pawn 부착을 설정한다.
// 구분할 점: 실제 실행할 StateTree 자산/바인딩은 이 생성자 본문에 정의되어 있지 않다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.


#include "SideScrollingAIController.h"
#include "GameplayStateTreeModule/Public/Components/StateTreeAIComponent.h"

// ==================================================
// 횡스크롤 StateTree AI 구성
// 생성자에서 컴포넌트를 생성하고 빙의 시 로직 시작과 Pawn 부착을 설정한다.
// ==================================================
// 기능: 생성자.
ASideScrollingAIController::ASideScrollingAIController()
{
	// 상태 트리 AI 컴포넌트를 만든다.
	StateTreeAI = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("StateTreeAI"));
	check(StateTreeAI);

	// 폰을 빙의했을 때 상태 트리가 시작되도록 설정한다.
	bStartAILogicOnPossess = true;

	// 컨트롤러를 빙의한 캐릭터에 연결해 둔다.
	// 환경 쿼리가 올바른 위치에서 작동하기 위한 설정이다.
	bAttachToPawn = true;
}
