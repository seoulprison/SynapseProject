// 파일 역할: ACharacter를 상속하는 추상 설정 부모. 기존 편집 속성과 데이터 행 적용 정책을 보스에 제공한다.
// 학습 안내: ACharacter를 상속하는 추상 설정 부모. 기존 편집 속성과 데이터 행 적용 정책을 보스에 제공한다.
// 함께 읽기: Docs/Study/09_DataTable_KO.md (실제 호출 흐름과 확인 문제).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Engine/DataTable.h"
#include "SynapseDemogorgonDefinition.generated.h"

class USynapseHealthComponent;
class UAnimSequence;
class USkeletalMesh;
class UStaticMesh;
class UMaterialInterface;
class ASynapseBurrowPortal;
class AStaticMeshActor;
class UNiagaraSystem;
class UDecalComponent;
class USoundBase;
class UAudioComponent;
class UStateTree;
class UStateTreeComponent;

/** Serialized boss configuration. No combat state or per-frame execution belongs here.
 * Inheritance preserves existing Blueprint/level property names and overrides.
 * Numeric native defaults live in FSynapseDemogorgonBalanceRow.
 */
// ==================================================
// 데이터 프로필 선택과 적용 정책
// 보스의 설정 부모로서 표 경로/행 이름과 기존 조정값 보존 옵션을 제공한다.
// ==================================================
UCLASS(Abstract)
// [설정 부모] ACharacter 상속의 추상 클래스다. 보스가 이 부모의 속성을 그대로 사용한다.
// 숫자는 BalanceRow 네이티브 기본/표로 초기화하며 메시·애니메이션·음향 에셋 속성은 이곳에 유지한다.
class SYNAPSEPROJECT_API ASynapseDemogorgonDefinition : public ACharacter
{
	GENERATED_BODY()

public:
	ASynapseDemogorgonDefinition();

	// Applied once by boss BeginPlay, before effects are prepared or the tree starts.
	bool ApplyBalanceData();

	UPROPERTY(EditAnywhere, Category = "Boss|Data")
	TSoftObjectPtr<UDataTable> BalanceTable;
	// soft 포인터는 에셋 경로를 보관한다. 포인터 이름만으로 현재 메모리 로드/강한 보유를 보장하지 않는다.
	// ApplyBalanceData가 LoadSynchronous로 표를 읽고 이 보스 설정 값으로 행을 복사한다.

	UPROPERTY(EditAnywhere, Category = "Boss|Data")
	FName BalanceRowName = TEXT("Demogorgon");

	// Preserve any legacy BP/placed-instance value differing from the native default.
	// Disable to make the selected table row authoritative for all numeric fields.
	UPROPERTY(EditAnywhere, Category = "Boss|Data")
	bool bPreserveLocalBalanceOverrides = true;

	// ==================================================
	// 전투 숫자와 공통 애니메이션 설정
	// 감지·이동·도약·근접 수치와 이동/도약 클립 참조를 선언한다.
	// ==================================================
protected:
	// [숫자와 에셋] float/FVector는 값이다. UPROPERTY는 편집/저장/반영 정보도 제공하므로,
	// UPROPERTY가 붙었다고 모든 속성이 GC 객체 참조가 되는 것은 아니다.
	// 참이면 감지 거리와 시야 조건을 만족할 때 자동으로 전투를 시작한다.
	UPROPERTY(EditAnywhere, Category = "Boss|Encounter")
	bool bAutoEngage = true;

	// 대기 상태에서 플레이어를 찾는 최대 거리.
	UPROPERTY(EditAnywhere, Category = "Boss|Encounter", meta = (ClampMin = "0"))
	float DetectionRange;

	// 일반 추적 이동 속도. 현재 한소라 기본 이동 기준으로 500을 사용한다.
	UPROPERTY(EditAnywhere, Category = "Boss|Movement", meta = (ClampMin = "1"))
	float StalkSpeed;

	// 도약 준비를 시작할 수 있는 최소 거리.
	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0"))
	float ChargeMinRange;

	// 도약 준비를 시작할 수 있는 최대 거리. 준비가 끝날 때 거리를 다시 제한하지는 않는다.
	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "1"))
	float ChargeMaxRange;

	// 준비 상태를 유지한 뒤 도약을 시작하기까지의 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0.1"))
	float WindupSeconds;

	// 이전 수평 돌진의 속도 설정. 현재 도약 계산에서는 사용하지 않는다.
	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "1"))
	float ChargeSpeed = 1800.f;

	// 이전 수평 돌진의 이동 거리 설정. 현재 도약 계산에서는 사용하지 않는다.
	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "1"))
	float ChargeDistance = 1500.f;

	// 도약 한 번에서 대상 캡슐에 명중했을 때 적용할 피해량.
	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0"))
	float ChargeDamage;

	// 다음 도약까지 기다릴 시간. 명중 착지 시 다시 설정한다.
	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0"))
	float ChargeCooldown;

	// 도약 후 기본 회복 시간. 선택된 회복 클립이 더 길면 그 길이를 사용한다.
	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0.1"))
	float RecoverySeconds;

	// 근접 공격을 시작하고 피해를 적용할 때 확인하는 중심 간 거리.
	UPROPERTY(EditAnywhere, Category = "Boss|Melee", meta = (ClampMin = "1"))
	float MeleeRange;

	// 근접 모션 시작부터 실제 피해 검사까지의 시간. 현재 애니메이션 알림 대신 시간을 사용한다.
	UPROPERTY(EditAnywhere, Category = "Boss|Melee", meta = (ClampMin = "0.1"))
	float MeleeWindupSeconds;

	// 근접 공격의 거리·시야·방향 조건을 모두 만족할 때 줄 피해량.
	UPROPERTY(EditAnywhere, Category = "Boss|Melee", meta = (ClampMin = "0"))
	float MeleeDamage;

	// 근접 피해 검사 후 다음 추적까지 기다리는 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|Melee", meta = (ClampMin = "0.1"))
	float MeleeRecoverySeconds;

	// 단일 클립 재생 방식이다. 아래 슬롯은 보스 블루프린트의 기본값에서 지정한다.
	// EditDefaultsOnly는 클래스 기본값에서, EditAnywhere는 배치한 인스턴스에서도 편집할 수 있다.
	// 일반 대기 및 정지 중 반복 재생할 클립.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> IdleAnimation;

	// 일반 이동의 앞 방향 클립.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> WalkAnimation;

	// 이름과 달리 준비 진입 모션이 아니라 준비 중 앞 이동 클립이다. 현재 앞 방향 WalkHunt를 연결한다.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> WindupAnimation;

	// 일반 이동: 뒤 / 왼쪽 / 오른쪽
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> WalkBackwardAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> WalkLeftAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> WalkRightAnimation;

	// 돌진 준비 중 이동: 뒤 / 왼쪽 / 오른쪽
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> HuntBackwardAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> HuntLeftAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> HuntRightAnimation;

	// 돌진 준비 중 이동 속도
	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "1.0"))
	float HuntWalkSpeed;

	// 돌진 준비 중 멈췄을 때의 자세
	UPROPERTY(EditdefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> HuntIdleAnimation;

	// 도약 시작 시 재생하는 클립. 이 클립 자체가 물리 이동을 계산하지는 않는다.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> ChargeAnimation;

	// 도약 명중 즉시 재생하는 클립.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> ChargeHitAnimation;

	// ==================================================
	// 음향과 지면 공격 표현/수치
	// 음향 후보와 볼륨·타이밍, 지면 공격 에셋과 거리/피해/시간을 보관한다.
	// ==================================================
	// 공격 성공 포효를 시작할 때 이 목록에서 하나만 무작위 재생한다.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TArray<USoundBase*> AttackSuccessRoars;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float AttackSuccessRoarVolume;

	// Pounce_Hit의 입이 다시 벌어지는 구간. 실제 애니메이션 재생 위치를 기준으로 한다.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0", Units = "s"))
	float AttackSuccessRoarStartTime;

	// 도약 시작/강타 타격은 1회, 근접·균열·분출은 팔 모션 기준 2회. 포효와 별도 레이어다.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TArray<USoundBase*> AttackSounds;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float AttackSoundVolume;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	FVector2D MeleeSwingSoundTimes = FVector2D(0.2f, 0.3667f);

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	FVector2D GroundCrackSwingSoundTimes = FVector2D(1.0167f, 2.15f);

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	FVector2D GroundBurstSwingSoundTimes = FVector2D(1.15f, 1.9833f);

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TObjectPtr<USoundBase> GroundSlamEffectSound;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TObjectPtr<USoundBase> GroundSlamVoice;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float GroundSlamEffectVolume;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float GroundSlamVoiceVolume;

	UPROPERTY(VisibleDefaultsOnly, Category = "Boss|Audio")
	TObjectPtr<class USoundAttenuation> GroundSlamAttenuation;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TArray<USoundBase*> GroundBurstRiseSounds;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TObjectPtr<USoundBase> GroundBurstExplosionSound;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float GroundBurstRiseVolume;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float GroundBurstExplosionVolume;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TObjectPtr<USoundBase> DefeatSound;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float DefeatSoundVolume;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TObjectPtr<USoundBase> GroundCrackExplosionSound;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float GroundCrackExplosionVolume;

	// 도약 직전 입을 여는 준비 동작 시작 시 한 번 재생한다.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TObjectPtr<USoundBase> ChargeWindupSound;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float ChargeWindupSoundVolume;

	// 도약이 빗나가 착지했을 때만 재생하는 음성.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TObjectPtr<USoundBase> ChargeMissSound;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float ChargeMissSoundVolume;

	// 추적 중 한 음성이 끝나면 다음 음성을 무작위로 이어서 재생한다.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TArray<USoundBase*> StalkingVoices;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float StalkingVoiceVolume;

	// 전투 중 포탈 이동 진입 동작을 시작할 때 한 번 재생한다.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio")
	TObjectPtr<USoundBase> PortalTravelSound;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float PortalTravelVolume;

	// 도약이 빗나간 뒤 착지했을 때 재생하는 클립.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> ChargeMissAnimation;

	// 근접 공격 준비 상태에 진입할 때 재생하는 클립.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> MeleeAnimation;

	// 지면 강타에 사용할 Destroy Pallet 애니메이션.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|GroundSlam")
	TObjectPtr<UAnimSequence> GroundSlamAnimation;

	// 전방 균열 공격에 사용할 Destroy Wall 애니메이션.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|GroundCrack")
	TObjectPtr<UAnimSequence> GroundCrackAnimation;

	// 전방 균열이 바닥에 표시할 데칼 재질.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|GroundCrack")
	TObjectPtr<UMaterialInterface> GroundCrackMaterial;

	// 지면 강타의 원형 범위를 표시할 데칼 재질.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|GroundSlam")
	TObjectPtr<UMaterialInterface> GroundSlamMaterial;

	// 균열 공격을 시작할 수 있는 최대 거리.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundCrackTriggerRange;

	// 보스 앞쪽으로 균열이 뻗는 길이.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundCrackLength;

	// 균열의 좌우 폭
	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundCrackWidth;

	// 균열에 사용할 Niagara
	UPROPERTY(EditDefaultsOnly, Category = "Boss|GroundCrack")
	TObjectPtr<UNiagaraSystem> GroundCrackDustEffect;

	// 균열 공격의 피해량
	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "0.0"))
	float GroundCrackDamage;

	// 애니메이션 시작부터 균열 피해가 발생하는 순간까지의 시간
	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "0.1", Units = "s"))
	float GroundCrackImpactSeconds;

	// 균열 피해 후 회복하는 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "0.1", Units = "s"))
	float GroundCrackRecoverySeconds;

	// 다음 균열 공격까지 기다리는 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "0.0", Units = "s"))
	float GroundCrackCooldown;

	// Damage_Generator 애니메이션을 활용한 지면 연속 분출 패턴.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|GroundBurst")
	TObjectPtr<UAnimSequence> GroundBurstAnimation;

	// 지면 분출 위치를 표시할 원형 데칼 재질.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|GroundBurst")
	TObjectPtr<UMaterialInterface> GroundBurstMaterial;

	// 피해 순간 바닥에서 솟아오를 가시 묶음 메시.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|GroundBurst")
	TObjectPtr<UStaticMesh> GroundBurstSpikeMesh;

	// 데칼과 같은 Zombie Skin 질감을 사용하는 가시 전용 Surface 재질.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|GroundBurst")
	TObjectPtr<UMaterialInterface> GroundBurstSpikeMaterial;

	// 가시가 바닥 위까지 올라오는 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.01", Units = "s"))
	float GroundBurstSpikeRiseSeconds;

	// 완전히 올라온 가시를 유지하는 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.0", Units = "s"))
	float GroundBurstSpikeHoldSeconds;

	// 가시가 다시 바닥 아래로 내려가는 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.01", Units = "s"))
	float GroundBurstSpikeSinkSeconds;

	// 임포트된 가시 묶음의 전체 크기 배율.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.1"))
	float GroundBurstSpikeScale;

	// 분출 패턴을 시작할 수 있는 최대 거리.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundBurstTriggerRange;

	// 분출 한 번의 피해 범위 반경.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundBurstRadius;

	// 분출 한 번이 주는 피해량.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.0"))
	float GroundBurstDamage;

	// 애니메이션 시작부터 첫 분출 피해까지의 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.1", Units = "s"))
	float GroundBurstImpactSeconds;

	// 분출 애니메이션이 끝난 뒤 회복에 사용하는 최소 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.1", Units = "s"))
	float GroundBurstRecoverySeconds;

	// 다음 지면 분출까지 기다리는 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.0", Units = "s"))
	float GroundBurstCooldown;

	// 한 번의 패턴에서 발생하는 분출 개수
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "1", ClampMax = "10"))
	int32 GroundBurstCount;

	// 첫 분출이 보스에게서 떨어지는 거리
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.0", Units = "cm"))
	float GroundBurstStartDistance;

	// 각 분출 사이의 거리.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundBurstSpacing;

	// 각 분출이 차례로 발생하는 시간 간격.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.01", Units = "s"))
	float GroundBurstIntervalSeconds;

	// 플레이어가 이 거리 안에 있으면 강타를 시작할 수 있다.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundSlamTriggerRange;

	// 강타가 피해를 주는 범위의 반경.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundSlamRadius;

	// 강타 한 번의 피해량
	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "0.0"))
	float GroundSlamDamage;

	// 애니메이션 시작 부터 실제 타격까지 걸리는 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "0.1", Units = "s"))
	float GroundSlamImpactSeconds;

	// 타격 이후 공격하지 않고 기다리는 최소 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "0.1", Units = "s"))
	float GroundSlamRecoverySeconds;

	// 회복 종료부터 다음 강타까지 기다리는 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "0.0", Units = "s"))
	float GroundSlamCooldown;

	// Ground Slam 타격 순간 도넛 형태로 배치할 가시 묶음 개수.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "3", ClampMax = "24"))
	int32 GroundSlamSpikeCount;

	// 보스 중심에서 가시 고리까지의 거리.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundSlamSpikeRingRadius;

	// Ground Slam 고리에 사용하는 가시 묶음의 크기 배율.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "0.1"))
	float GroundSlamSpikeScale;

	// 각 가시 아래에 표시할 원형 경고 데칼의 반경.
	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundSlamSpikeWarningRadius;

	// ==================================================
	// 사망·땅굴·포탈 및 도약 시간 설정
	// 사망/퇴장 도우미와 땅굴·포탈의 모션/숫자를 보관하며 실제 연결은 실행 코드에서 확인한다.
	// ==================================================
	// 체력이 0이 되었을 때 무너지는 패배 동작. 후속 포탈 도주 전의 그로기 연출로 사용한다.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimSequence> DeathAnimation;

	// 처치 후 포탈로 들어가 퇴장할 때 재생할 보스 애니메이션.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Escape|Animation")
	TObjectPtr<UAnimSequence> EscapeAnimation;

	// 패배 애니메이션이 끝난 뒤 추가로 기다리는 시간.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Escape", meta = (ClampMin = "0.0", Units = "s"))
	float DefeatHoldSeconds;

	// 퇴장 애니메이션이 없을 때 사용할 대체 시간.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Escape", meta = (ClampMin = "0.1", Units = "s"))
	float EscapeFallbackSeconds;

	// 데모고르곤이 땅굴로 들어갈 때 재생할 애니메이션.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Burrow|Animation")
	TObjectPtr<UAnimSequence> BurrowEnterAnimation;

	// 데모고르곤이 땅굴에서 나올 때 재생할 애니메이션.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Burrow|Animation")
	TObjectPtr<UAnimSequence> BurrowExitAnimation;

	// 목표까지 날아가는 기준 시간.
	// 같은 거리라면 짧을수록 빠르고 낮게, 길수록 느리고 높게 도약
	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0.1"))
	float PounceFlightSeconds;

	// 이전 에셋의 저장값 호환용. 거리 조건은 더 이상 사용하지 않는다.
	UPROPERTY()
	float BurrowTriggerDistance = 1200.f;

	// 이전 에셋의 저장값 호환용. 거리 유지 조건은 더 이상 사용하지 않는다.
	UPROPERTY()
	float BurrowDistanceHoldSeconds = 2.f;

	// 정상 출현 완료 시 최대 체력의 이 비율만큼 회복한다. 0.1 = 10%.
	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0", ClampMax = "1"))
	float BurrowHealFraction;

	// 지하에서 출현 전조를 보여주며 기다리는 시간. 진입·출현 모션 시간은 별도다.
	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0.1"))
	float BurrowUndergroundSeconds;

	// 땅굴 출현을 마친 뒤 다음 사용까지 기다리는 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0"))
	float BurrowCooldown;

	// 진입/출현 클립의 어느 비율에서 무적을 켜고 끌지 지정한다.
	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0", ClampMax = "1"))
	float BurrowInvulnerableFraction;
	// 출현 클립의 35%가 지나면 진입 전에 저장한 피해 허용 상태로 돌아간다.
	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0", ClampMax = "1"))
	float BurrowVulnerableFraction;

	// 출현 동작 이후 플레이어에게 주는 추가 사격 시간.
	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0"))
	float BurrowRecoverySeconds;

	// 첨부 GLB의 두 메시와 포탈 자체 애니메이션. 보스 몸의 클립과 구분한다.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Burrow")
	TArray<TObjectPtr<USkeletalMesh>> PortalMeshes;
	// 바닥 포탈을 여는 일회성 동작.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Burrow")
	TObjectPtr<UAnimSequence> PortalOpenAnimation;
	// 열린 포탈의 반복 대기 동작.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Burrow")
	TObjectPtr<UAnimSequence> PortalIdleAnimation;
	// 보스가 나올 때 바닥 포탈이 움직이는 동작.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Burrow")
	TObjectPtr<UAnimSequence> PortalExitAnimation;
	// 포탈이 사라지기 직전 닫히는 동작.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Burrow")
	TObjectPtr<UAnimSequence> PortalCloseAnimation;
	// 임포트된 포탈의 크기 보정 배율. 몸 메시의 크기와는 별개다.
	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0.01"))
	float PortalScale;
	// 포탈 메시의 상대 회전. 기본값은 모든 축 0도다.
	UPROPERTY(EditAnywhere, Category = "Boss|Burrow")
	FRotator PortalRotation = FRotator::ZeroRotator;
};