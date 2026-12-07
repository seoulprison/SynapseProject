// 파일 역할: 게임 규칙의 진입점. 현재 의뢰 수락 요청을 게임 흐름 관리자에 전달하며 컷씬 연결 전에는 즉시 완료한다.
// Copyright Epic Games, Inc. All Rights Reserved.

#include "SynapseProjectGameMode.h"

#include "Core/SynapseGameFlowManager.h"
#include "Engine/GameInstance.h"

// ==================================================
// Default Construction
// 엔진이 실제 GameMode를 구성할 때 실행되는 기본 초기화.
// ==================================================
// 기능: 생성자: 현재 추가 초기화는 없으며 기본 게임 모드 동작을 사용한다.
ASynapseProjectGameMode::ASynapseProjectGameMode()
{
	// 현재는 구현이 비어 있는 자리다.
}

// ==================================================
// Contract Acceptance
// 월드의 규칙 객체에서 GameInstance 서비스로 요청을 전달한다.
// ==================================================
// 호출 주체: 이 함수의 프로젝트 C++ 호출은 현재 소스 검색에서 확인되지 않는다.
// 출력: 관리자 조회/시작 요청이 실패하면 false, 성공하면 완료 요청의 bool을 그대로 반환한다.
// 기능: 의뢰 수락 진입점: 게임 인스턴스의 흐름 관리자를 얻어 시작과 완료를 차례로 요청한다. 현재는 컷씬 없이 즉시
// 완료하는 시험 흐름이다.
bool ASynapseProjectGameMode::AcceptContract()
{
	// 선언의 *는 포인터 변수다. 변수에는 기존 GameInstance의 주소가 있고, 객체는 엔진이 관리한다.
	// 지역 raw 포인터를 얻는 것은 소유권 이전이나 GC 강한 참조 등록이 아니다.
	UGameInstance* GameInstance = GetGameInstance();

	if (!IsValid(GameInstance))
	{
		return false;
	}

	// ->는 포인터가 가리키는 객체의 멤버 접근이다. GetSubsystem은 기존 서비스를 조회한다.
	// GameInstance와 그 컬렉션이 수명을 관리하므로 이 함수에서 delete하지 않는다.
	USynapseGameFlowManager* FlowManager = GameInstance->GetSubsystem<USynapseGameFlowManager>();

	if (!IsValid(FlowManager))
	{
		return false;
	}

	if (!FlowManager->TryBeginContractAcceptance())
	{
		return false;
	}

	// 컷씬 연결 전 테스트용: 즉시 수락 완료.
	return FlowManager->CompleteContractAcceptance();
}