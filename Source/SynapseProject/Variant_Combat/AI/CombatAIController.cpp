// 파일 역할: 전투 예제의 AI 컨트롤러. 상태 트리 컴포넌트를 구성하여 행동을 실행한다. 일반 SynapseEnemyAIController와 별개의 예제 경로다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 AI의 StateTreeAIComponent를 소유하는 컨트롤러다.
// 연결해서 읽기: 생성자에서 컴포넌트를 만들고 빙의 시 AI 로직 시작과 Pawn 부착을 설정한다.
// 구분할 점: 컴포넌트 생성 코드와 실제 StateTree 자산의 상태·전이·바인딩 내용은 구분해서 읽는다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.


#include "CombatAIController.h"
#include "Components/StateTreeAIComponent.h"

// ==================================================
// 전투 StateTree AI 컴포넌트 구성
// 생성자에서 컴포넌트를 만들고 빙의 시 AI 로직 시작과 Pawn 부착을 설정한다.
// ==================================================
// 기능: 생성자.
ACombatAIController::ACombatAIController()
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
