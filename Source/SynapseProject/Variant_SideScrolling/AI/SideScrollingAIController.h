// 파일 역할: 횡스크롤 NPC의 상태 트리 실행 컨트롤러. 상태 트리가 이동과 대상 탐색을 결정하도록 구성한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 AI의 StateTreeAIComponent를 소유하는 컨트롤러다.
// 연결해서 읽기: 생성자에서 컴포넌트를 생성하고 빙의 시 로직 시작과 Pawn 부착을 설정한다.
// 구분할 점: 실제 실행할 StateTree 자산/바인딩은 이 생성자 본문에 정의되어 있지 않다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "SideScrollingAIController.generated.h"

class UStateTreeAIComponent;

// ==================================================
// 횡스크롤 StateTree AI 구성
// 생성자에서 컴포넌트를 생성하고 빙의 시 로직 시작과 Pawn 부착을 설정한다.
// ==================================================
/** 상태 트리를 실행하는 기본 AI 컨트롤러. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ASideScrollingAIController : public AAIController
{
	GENERATED_BODY()

	/** 상태 트리 컴포넌트. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI", meta = (AllowPrivateAccess = "true"))
	UStateTreeAIComponent* StateTreeAI;

public:
	/** 생성자. */
	ASideScrollingAIController();
};
