// 파일 역할: FTableRowBase 기반 보스 숫자 프로필. 기본 수치와 행 전체의 유효성 검증을 제공하며 에셋 참조는 보스 설정에
// 남긴다. 학습 안내: FTableRowBase 기반 보스 숫자 프로필. 기본 수치와 행 전체의 유효성 검증을 제공하며 에셋 참조는 보스
// 설정에 남긴다. 함께 읽기: Docs/Study/09_DataTable_KO.md (실제 호출 흐름과 확인 문제).
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "SynapseDemogorgonBalanceRow.generated.h"

/** One numeric tuning profile. Asset references stay on the boss Blueprint. */
// ==================================================
// 보스 숫자 프로필의 기본값
// 표로 편집할 숫자 행과 검증 진입점을 정의하고 에셋 참조는 설정 부모에 둔다.
// ==================================================
USTRUCT(BlueprintType)
// [표의 행 타입] FTableRowBase를 상속한 값 구조체이며 Actor/UObject 인스턴스가 아니다.
// USTRUCT/GENERATED_BODY/UPROPERTY로 표 편집에 필요한 반영 정보를 제공한다.
struct SYNAPSEPROJECT_API FSynapseDemogorgonBalanceRow : public FTableRowBase
{
	GENERATED_BODY()

	// Atomic validation also works in cooked builds, where editor metadata is absent.
	bool Validate(FString& OutError) const;

	UPROPERTY(EditAnywhere, Category = "Boss|Encounter", meta = (ClampMin = "0"))
	float DetectionRange = 2000.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Movement", meta = (ClampMin = "1"))
	float StalkSpeed = 500.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0"))
	float ChargeMinRange = 450.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "1"))
	float ChargeMaxRange = 1400.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0.1"))
	float WindupSeconds = 0.85f;

	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0"))
	float ChargeDamage = 30.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0"))
	float ChargeCooldown = 4.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0.1"))
	float RecoverySeconds = 1.6f;

	UPROPERTY(EditAnywhere, Category = "Boss|Melee", meta = (ClampMin = "1"))
	float MeleeRange = 220.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Melee", meta = (ClampMin = "0.1"))
	float MeleeWindupSeconds = 0.65f;

	UPROPERTY(EditAnywhere, Category = "Boss|Melee", meta = (ClampMin = "0"))
	float MeleeDamage = 15.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Melee", meta = (ClampMin = "0.1"))
	float MeleeRecoverySeconds = 1.1f;

	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "1.0"))
	float HuntWalkSpeed = 180.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float AttackSuccessRoarVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0", Units = "s"))
	float AttackSuccessRoarStartTime = 1.1f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float AttackSoundVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float GroundSlamEffectVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float GroundSlamVoiceVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float GroundBurstRiseVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float GroundBurstExplosionVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float DefeatSoundVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float GroundCrackExplosionVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float ChargeWindupSoundVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float ChargeMissSoundVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float StalkingVoiceVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Audio", meta = (ClampMin = "0.0"))
	float PortalTravelVolume = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundCrackTriggerRange = 900.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundCrackLength = 700.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundCrackWidth = 180.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "0.0"))
	float GroundCrackDamage = 20.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "0.1", Units = "s"))
	float GroundCrackImpactSeconds = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "0.1", Units = "s"))
	float GroundCrackRecoverySeconds = 1.3f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundCrack", meta = (ClampMin = "0.0", Units = "s"))
	float GroundCrackCooldown = 6.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.01", Units = "s"))
	float GroundBurstSpikeRiseSeconds = 0.18f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.0", Units = "s"))
	float GroundBurstSpikeHoldSeconds = 0.9f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.01", Units = "s"))
	float GroundBurstSpikeSinkSeconds = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.1"))
	float GroundBurstSpikeScale = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundBurstTriggerRange = 900.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundBurstRadius = 220.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.0"))
	float GroundBurstDamage = 15.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.1", Units = "s"))
	float GroundBurstImpactSeconds = 0.8f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.1", Units = "s"))
	float GroundBurstRecoverySeconds = 1.2f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.0", Units = "s"))
	float GroundBurstCooldown = 10.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "1", ClampMax = "10"))
	int32 GroundBurstCount = 5;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.0", Units = "cm"))
	float GroundBurstStartDistance = 180.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundBurstSpacing = 170.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundBurst", meta = (ClampMin = "0.01", Units = "s"))
	float GroundBurstIntervalSeconds = 0.18f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundSlamTriggerRange = 250.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundSlamRadius = 450.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "0.0"))
	float GroundSlamDamage = 25.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "0.1", Units = "s"))
	float GroundSlamImpactSeconds = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "0.1", Units = "s"))
	float GroundSlamRecoverySeconds = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "0.0", Units = "s"))
	float GroundSlamCooldown = 8.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "3", ClampMax = "24"))
	int32 GroundSlamSpikeCount = 12;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundSlamSpikeRingRadius = 320.f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "0.1"))
	float GroundSlamSpikeScale = 0.65f;

	UPROPERTY(EditAnywhere, Category = "Boss|GroundSlam", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundSlamSpikeWarningRadius = 85.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Escape", meta = (ClampMin = "0.0", Units = "s"))
	float DefeatHoldSeconds = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Boss|Escape", meta = (ClampMin = "0.1", Units = "s"))
	float EscapeFallbackSeconds = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Boss|Charge", meta = (ClampMin = "0.1"))
	float PounceFlightSeconds = 0.65f;

	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0", ClampMax = "1"))
	float BurrowHealFraction = 0.1f;

	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0.1"))
	float BurrowUndergroundSeconds = 1.8f;

	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0"))
	float BurrowCooldown = 18.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0", ClampMax = "1"))
	float BurrowInvulnerableFraction = 0.65f;

	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0", ClampMax = "1"))
	float BurrowVulnerableFraction = 0.35f;

	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0"))
	float BurrowRecoverySeconds = 1.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Burrow", meta = (ClampMin = "0.01"))
	float PortalScale = 0.02f;
};