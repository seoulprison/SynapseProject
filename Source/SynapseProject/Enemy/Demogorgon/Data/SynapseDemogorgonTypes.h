// 파일 역할: 보스 상태 enum·알림 delegate 타입·활성 가시의 일반 C++ 기록 구조체를 정의한다.
// 학습 안내: 보스 상태 enum·알림 delegate 타입·활성 가시의 일반 C++ 기록 구조체를 정의한다.
// 함께 읽기: Docs/Study/07_Boss_StateTree_KO.md (실제 호출 흐름과 확인 문제).
#pragma once

#include "CoreMinimal.h"
#include "SynapseDemogorgonTypes.generated.h"

class AStaticMeshActor;
class UAudioComponent;

// ==================================================
// 보스 상태·알림·가시 기록 타입
// 상태 값과 동적 알림 타입, 활성 가시의 약한 참조 기록을 선언한다.
// ==================================================
UENUM(BlueprintType)
// [상태 이름] enum은 값 목록이다. 실제 진입/진행 효과는 Boss::SetState와 TreePhase 함수에 있다.
enum class ESynapseDemogorgonState : uint8
{
	Idle,        // 대상 감지 전 대기
	Stalking,    // 대상에게 접근하며 공격 거리 확인
	Windup,      // 도약 전 준비 자세와 느린 이동
	Charging,    // 실제 도약 중 피격 검사
	Recovering,  // 공격 후 회복; 공중이면 착지도 기다림
	MeleeWindup, // 근접 공격의 피해 적용 전 대기
	Dead,        // 사망 후 전투 중단

	BurrowEntering,    // 땅굴 진입 애니메이션을 재생하는 상태
	BurrowUnderground, // 지하에서 대기하며 출현 전조를 보여주는 상태
	BurrowEmerging,    // 저장한 위치에서 나오는 상태

	GroundSlamWindUp,   // 지면 강타 모션을 재생하며 타격 순간까지 대기
	GroundSlamRecovery, // 타격 후 남은 모션과 회복 시간을 기다림.

	GroundCrackWindUp,   // 전방 균열 준비
	GroundCrackRecovery, // 전방 균열 회복

	GroundBurstWindUp,   // 지면 분출 준비
	GroundBurstRecovery, // 지면 분출 회복

	Defeated, // 처치 확정 후 공격을 멈추고 퇴장 준비
	// 학습 주의: Defeated/Escaping 이름과 퇴장 도우미는 있지만 현재 native 트리 실행 분기에는 연결되어 있지 않다.
	Escaping // 포탈로 들어가는 퇴장 애니메이션 재생
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSynapseBossStateChanged, ESynapseDemogorgonState, State);

// delegate 타입 선언이다. 보스 OnStateChanged/OnDefeated 멤버가 실제 알림을 Broadcast한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSynapseBossDefeated);

// Ground Burst에서 생성된 가시 하나의 상승·대기·하강 상태를 저장한다.
// USTRUCT/UPROPERTY가 없는 일반 기록. weak 참조는 객체를 살려 두지 않으며 접근 전 유효성을 검사한다.
struct FGroundBurstSpikeRuntime
{
	TWeakObjectPtr<AStaticMeshActor> Actor;
	TWeakObjectPtr<UAudioComponent> RiseAudio;
	FVector BuriedLocation = FVector::ZeroVector;
	FVector ExposedLocation = FVector::ZeroVector;
	float ElapsedSeconds = 0.f;
};