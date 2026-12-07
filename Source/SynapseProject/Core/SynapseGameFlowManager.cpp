// 파일 역할: 게임 인스턴스 서브시스템으로 의뢰 수락의 시작·완료·취소 상태를 관리한다. 현재 코드는 디스크 저장 기능이
// 아니라 실행 중 상태 관리다.
#include "SynapseGameFlowManager.h"

#include "SynapseProject.h"

// ==================================================
// Contract State Transitions
// 시작/완료/취소 각각의 허용 조건으로 실행 중 의뢰 상태를 관리한다.
// ==================================================
// 호출 주체: SynapseProjectGameMode::AcceptContract. 성공 bool을 확인한 뒤 완료 함수로 이어진다.
// 출력: 시작을 받아들였으면 true, 이미 진행/완료 상태이면 false.
// 기능: 수락 시작: 이미 수락했거나 연출 중이면 거절한다. 시작만 기록하며 최종 수락 여부는 완료 함수가 결정한다.
bool USynapseGameFlowManager::TryBeginContractAcceptance()
{
	if (bHasAcceptedContract || bContractAcceptancePlaying)
	{
		return false;
	}

	bContractAcceptancePlaying = true;

	UE_LOG(LogSynapseProject, Log, TEXT("Contract: acceptance started."));

	return true;
}

// 기능: 수락 완료: 진행 중이던 수락만 확정하고 연출 중 표시를 해제한다. 시작 없이 완료를 호출하면 실패한다.
bool USynapseGameFlowManager::CompleteContractAcceptance()
{
	// 시작하지 않았거나 이미 완료된 요청은 무시.
	if (!bContractAcceptancePlaying)
	{
		return false;
	}

	bContractAcceptancePlaying = false;
	bHasAcceptedContract = true;

	UE_LOG(LogSynapseProject, Log, TEXT("Contract: accepted."));

	return true;
}

// 기능: 수락 취소: 진행 중 표시만 해제한다. 이미 완료한 의뢰를 취소하는 함수는 아니다.
bool USynapseGameFlowManager::CancelContractAcceptance()
{
	if (!bContractAcceptancePlaying)
	{
		return false;
	}

	bContractAcceptancePlaying = false;

	UE_LOG(LogSynapseProject, Log, TEXT("Contract: acceptance cancelled."));

	return true;
}

// ==================================================
// Explicit Session Reset
// 새 게임용 진입점이며 맵 시작마다 자동으로 실행되는 함수는 아니다.
// ==================================================
// 호출 주체: 이 함수의 프로젝트 C++ 호출은 현재 소스 검색에서 확인되지 않는다.
// 기능: 새 게임 초기화: 수락 완료와 수락 진행 중 기록을 모두 비운다.
void USynapseGameFlowManager::ResetForNewGame()
{
	bHasAcceptedContract = false;
	bContractAcceptancePlaying = false;

	UE_LOG(LogSynapseProject, Log, TEXT("Contract: reset for new game."));
}