// 파일 역할: 게임 인스턴스 서브시스템으로 의뢰 수락의 시작·완료·취소 상태를 관리한다. 현재 코드는 디스크 저장 기능이
// 아니라 실행 중 상태 관리다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수
// 있다.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SynapseGameFlowManager.generated.h"

// 책임/수명: GameInstance가 생성·관리하는 UObject 서비스로, 맵의 개별 NPC보다 긴 의뢰 상태를 보관한다.
// 관계: SynapseProjectGameMode::AcceptContract가 시작/완료를 호출한다. 실제 다른 BP 연결은 이 소스만으로 확인할 수
// 없다. UCLASS와 GENERATED_BODY는 타입 등록과 생성 코드를 연결한다. 이 클래스에는 Actor Tick이 없다.
UCLASS()
class SYNAPSEPROJECT_API USynapseGameFlowManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// ==================================================
	// Contract State Transitions
	// 의뢰 수락 진행/완료의 중복 요청을 함수 경계에서 거절한다.
	// ==================================================
	// 수락 연출 시작 요청. 이미 진행중이거나 수락했다면 실패
	// 수락 시작: 이미 수락했거나 연출 중이면 거절한다. 시작만 기록하며 최종 수락 여부는 완료 함수가 결정한다.
	bool TryBeginContractAcceptance();

	// 정상 종료 또는 스킵 시 수락 확정
	// 수락 완료: 진행 중이던 수락만 확정하고 연출 중 표시를 해제한다. 시작 없이 완료를 호출하면 실패한다.
	bool CompleteContractAcceptance();

	// 연출 취소, 수락 전 상태로 돌아감.
	// 수락 취소: 진행 중 표시만 해제한다. 이미 완료한 의뢰를 취소하는 함수는 아니다.
	bool CancelContractAcceptance();

	// ==================================================
	// Queries and New Game Reset
	// 다른 코드가 내부 플래그에 직접 대입하지 않고 상태를 조회/초기화한다.
	// ==================================================
	// 읽기 전용 조회. 함수 뒤 const는 이 호출을 통해 상태 멤버를 변경하지 않는다는 약속이다.
	// bool 값 복사 반환이므로 호출자가 내부 변수의 주소를 얻는 것이 아니다.
	bool HasAcceptedContract() const { return bHasAcceptedContract; }

	bool IsContractAcceptancePlaying() const { return bContractAcceptancePlaying; }

	// 새 게임을 시작할 때만 호출
	// 새 게임 초기화: 수락 완료와 수락 진행 중 기록을 모두 비운다.
	void ResetForNewGame();

private:
	// ==================================================
	// Session State
	// 두 bool은 서비스 객체 안의 값 멤버이며 UObject 포인터/GC 참조가 아니다.
	// UPROPERTY나 저장 코드가 없으므로 이것만으로 디스크 저장을 수행하지 않는다.
	// ==================================================
	bool bHasAcceptedContract = false;
	bool bContractAcceptancePlaying = false;
};