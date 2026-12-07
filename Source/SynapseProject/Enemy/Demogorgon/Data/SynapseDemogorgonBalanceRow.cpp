// 파일 역할: FTableRowBase 기반 보스 숫자 프로필. 기본 수치와 행 전체의 유효성 검증을 제공하며 에셋 참조는 보스 설정에
// 남긴다. 학습 안내: FTableRowBase 기반 보스 숫자 프로필. 기본 수치와 행 전체의 유효성 검증을 제공하며 에셋 참조는 보스
// 설정에 남긴다. 함께 읽기: Docs/Study/09_DataTable_KO.md (실제 호출 흐름과 확인 문제).
#include "Enemy/Demogorgon/Data/SynapseDemogorgonBalanceRow.h"

// ==================================================
// 보스 수치 행 전체 검증
// 유한성·허용 범위·도약 거리 관계를 검사하고 실패 이유를 출력 참조에 기록한다.
// ==================================================
// 호출: 보스 표 로더의 원본 행/합성 행 검증. 전체 숫자의 유한성·범위와 도약 최소/최대 거리 관계를 검사한다.
// const는 행을 바꾸지 않으며 FString& OutError에는 호출자가 보관한 오류 문자열을 기록한다. 검증 자체는 보스를 수정하지
// 않는다.
bool FSynapseDemogorgonBalanceRow::Validate(FString& OutError) const
{
	OutError.Reset();
	if (!FMath::IsFinite(DetectionRange) || DetectionRange < 0.f)
	{
		OutError = TEXT("Invalid DetectionRange");
		return false;
	}
	if (!FMath::IsFinite(StalkSpeed) || StalkSpeed < 1.f)
	{
		OutError = TEXT("Invalid StalkSpeed");
		return false;
	}
	if (!FMath::IsFinite(ChargeMinRange) || ChargeMinRange < 0.f)
	{
		OutError = TEXT("Invalid ChargeMinRange");
		return false;
	}
	if (!FMath::IsFinite(ChargeMaxRange) || ChargeMaxRange < 1.f)
	{
		OutError = TEXT("Invalid ChargeMaxRange");
		return false;
	}
	if (!FMath::IsFinite(WindupSeconds) || WindupSeconds < 0.1f)
	{
		OutError = TEXT("Invalid WindupSeconds");
		return false;
	}
	if (!FMath::IsFinite(ChargeDamage) || ChargeDamage < 0.f)
	{
		OutError = TEXT("Invalid ChargeDamage");
		return false;
	}
	if (!FMath::IsFinite(ChargeCooldown) || ChargeCooldown < 0.f)
	{
		OutError = TEXT("Invalid ChargeCooldown");
		return false;
	}
	if (!FMath::IsFinite(RecoverySeconds) || RecoverySeconds < 0.1f)
	{
		OutError = TEXT("Invalid RecoverySeconds");
		return false;
	}
	if (!FMath::IsFinite(MeleeRange) || MeleeRange < 1.f)
	{
		OutError = TEXT("Invalid MeleeRange");
		return false;
	}
	if (!FMath::IsFinite(MeleeWindupSeconds) || MeleeWindupSeconds < 0.1f)
	{
		OutError = TEXT("Invalid MeleeWindupSeconds");
		return false;
	}
	if (!FMath::IsFinite(MeleeDamage) || MeleeDamage < 0.f)
	{
		OutError = TEXT("Invalid MeleeDamage");
		return false;
	}
	if (!FMath::IsFinite(MeleeRecoverySeconds) || MeleeRecoverySeconds < 0.1f)
	{
		OutError = TEXT("Invalid MeleeRecoverySeconds");
		return false;
	}
	if (!FMath::IsFinite(HuntWalkSpeed) || HuntWalkSpeed < 1.0f)
	{
		OutError = TEXT("Invalid HuntWalkSpeed");
		return false;
	}
	if (!FMath::IsFinite(AttackSuccessRoarVolume) || AttackSuccessRoarVolume < 0.0f)
	{
		OutError = TEXT("Invalid AttackSuccessRoarVolume");
		return false;
	}
	if (!FMath::IsFinite(AttackSuccessRoarStartTime) || AttackSuccessRoarStartTime < 0.0f)
	{
		OutError = TEXT("Invalid AttackSuccessRoarStartTime");
		return false;
	}
	if (!FMath::IsFinite(AttackSoundVolume) || AttackSoundVolume < 0.0f)
	{
		OutError = TEXT("Invalid AttackSoundVolume");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamEffectVolume) || GroundSlamEffectVolume < 0.0f)
	{
		OutError = TEXT("Invalid GroundSlamEffectVolume");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamVoiceVolume) || GroundSlamVoiceVolume < 0.0f)
	{
		OutError = TEXT("Invalid GroundSlamVoiceVolume");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstRiseVolume) || GroundBurstRiseVolume < 0.0f)
	{
		OutError = TEXT("Invalid GroundBurstRiseVolume");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstExplosionVolume) || GroundBurstExplosionVolume < 0.0f)
	{
		OutError = TEXT("Invalid GroundBurstExplosionVolume");
		return false;
	}
	if (!FMath::IsFinite(DefeatSoundVolume) || DefeatSoundVolume < 0.0f)
	{
		OutError = TEXT("Invalid DefeatSoundVolume");
		return false;
	}
	if (!FMath::IsFinite(GroundCrackExplosionVolume) || GroundCrackExplosionVolume < 0.0f)
	{
		OutError = TEXT("Invalid GroundCrackExplosionVolume");
		return false;
	}
	if (!FMath::IsFinite(ChargeWindupSoundVolume) || ChargeWindupSoundVolume < 0.0f)
	{
		OutError = TEXT("Invalid ChargeWindupSoundVolume");
		return false;
	}
	if (!FMath::IsFinite(ChargeMissSoundVolume) || ChargeMissSoundVolume < 0.0f)
	{
		OutError = TEXT("Invalid ChargeMissSoundVolume");
		return false;
	}
	if (!FMath::IsFinite(StalkingVoiceVolume) || StalkingVoiceVolume < 0.0f)
	{
		OutError = TEXT("Invalid StalkingVoiceVolume");
		return false;
	}
	if (!FMath::IsFinite(PortalTravelVolume) || PortalTravelVolume < 0.0f)
	{
		OutError = TEXT("Invalid PortalTravelVolume");
		return false;
	}
	if (!FMath::IsFinite(GroundCrackTriggerRange) || GroundCrackTriggerRange < 1.0f)
	{
		OutError = TEXT("Invalid GroundCrackTriggerRange");
		return false;
	}
	if (!FMath::IsFinite(GroundCrackLength) || GroundCrackLength < 1.0f)
	{
		OutError = TEXT("Invalid GroundCrackLength");
		return false;
	}
	if (!FMath::IsFinite(GroundCrackWidth) || GroundCrackWidth < 1.0f)
	{
		OutError = TEXT("Invalid GroundCrackWidth");
		return false;
	}
	if (!FMath::IsFinite(GroundCrackDamage) || GroundCrackDamage < 0.0f)
	{
		OutError = TEXT("Invalid GroundCrackDamage");
		return false;
	}
	if (!FMath::IsFinite(GroundCrackImpactSeconds) || GroundCrackImpactSeconds < 0.1f)
	{
		OutError = TEXT("Invalid GroundCrackImpactSeconds");
		return false;
	}
	if (!FMath::IsFinite(GroundCrackRecoverySeconds) || GroundCrackRecoverySeconds < 0.1f)
	{
		OutError = TEXT("Invalid GroundCrackRecoverySeconds");
		return false;
	}
	if (!FMath::IsFinite(GroundCrackCooldown) || GroundCrackCooldown < 0.0f)
	{
		OutError = TEXT("Invalid GroundCrackCooldown");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstSpikeRiseSeconds) || GroundBurstSpikeRiseSeconds < 0.01f)
	{
		OutError = TEXT("Invalid GroundBurstSpikeRiseSeconds");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstSpikeHoldSeconds) || GroundBurstSpikeHoldSeconds < 0.0f)
	{
		OutError = TEXT("Invalid GroundBurstSpikeHoldSeconds");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstSpikeSinkSeconds) || GroundBurstSpikeSinkSeconds < 0.01f)
	{
		OutError = TEXT("Invalid GroundBurstSpikeSinkSeconds");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstSpikeScale) || GroundBurstSpikeScale < 0.1f)
	{
		OutError = TEXT("Invalid GroundBurstSpikeScale");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstTriggerRange) || GroundBurstTriggerRange < 1.0f)
	{
		OutError = TEXT("Invalid GroundBurstTriggerRange");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstRadius) || GroundBurstRadius < 1.0f)
	{
		OutError = TEXT("Invalid GroundBurstRadius");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstDamage) || GroundBurstDamage < 0.0f)
	{
		OutError = TEXT("Invalid GroundBurstDamage");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstImpactSeconds) || GroundBurstImpactSeconds < 0.1f)
	{
		OutError = TEXT("Invalid GroundBurstImpactSeconds");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstRecoverySeconds) || GroundBurstRecoverySeconds < 0.1f)
	{
		OutError = TEXT("Invalid GroundBurstRecoverySeconds");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstCooldown) || GroundBurstCooldown < 0.0f)
	{
		OutError = TEXT("Invalid GroundBurstCooldown");
		return false;
	}
	if (GroundBurstCount < 1 || GroundBurstCount > 10)
	{
		OutError = TEXT("Invalid GroundBurstCount");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstStartDistance) || GroundBurstStartDistance < 0.0f)
	{
		OutError = TEXT("Invalid GroundBurstStartDistance");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstSpacing) || GroundBurstSpacing < 1.0f)
	{
		OutError = TEXT("Invalid GroundBurstSpacing");
		return false;
	}
	if (!FMath::IsFinite(GroundBurstIntervalSeconds) || GroundBurstIntervalSeconds < 0.01f)
	{
		OutError = TEXT("Invalid GroundBurstIntervalSeconds");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamTriggerRange) || GroundSlamTriggerRange < 1.0f)
	{
		OutError = TEXT("Invalid GroundSlamTriggerRange");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamRadius) || GroundSlamRadius < 1.0f)
	{
		OutError = TEXT("Invalid GroundSlamRadius");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamDamage) || GroundSlamDamage < 0.0f)
	{
		OutError = TEXT("Invalid GroundSlamDamage");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamImpactSeconds) || GroundSlamImpactSeconds < 0.1f)
	{
		OutError = TEXT("Invalid GroundSlamImpactSeconds");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamRecoverySeconds) || GroundSlamRecoverySeconds < 0.1f)
	{
		OutError = TEXT("Invalid GroundSlamRecoverySeconds");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamCooldown) || GroundSlamCooldown < 0.0f)
	{
		OutError = TEXT("Invalid GroundSlamCooldown");
		return false;
	}
	if (GroundSlamSpikeCount < 3 || GroundSlamSpikeCount > 24)
	{
		OutError = TEXT("Invalid GroundSlamSpikeCount");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamSpikeRingRadius) || GroundSlamSpikeRingRadius < 1.0f)
	{
		OutError = TEXT("Invalid GroundSlamSpikeRingRadius");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamSpikeScale) || GroundSlamSpikeScale < 0.1f)
	{
		OutError = TEXT("Invalid GroundSlamSpikeScale");
		return false;
	}
	if (!FMath::IsFinite(GroundSlamSpikeWarningRadius) || GroundSlamSpikeWarningRadius < 1.0f)
	{
		OutError = TEXT("Invalid GroundSlamSpikeWarningRadius");
		return false;
	}
	if (!FMath::IsFinite(DefeatHoldSeconds) || DefeatHoldSeconds < 0.0f)
	{
		OutError = TEXT("Invalid DefeatHoldSeconds");
		return false;
	}
	if (!FMath::IsFinite(EscapeFallbackSeconds) || EscapeFallbackSeconds < 0.1f)
	{
		OutError = TEXT("Invalid EscapeFallbackSeconds");
		return false;
	}
	if (!FMath::IsFinite(PounceFlightSeconds) || PounceFlightSeconds < 0.1f)
	{
		OutError = TEXT("Invalid PounceFlightSeconds");
		return false;
	}
	if (!FMath::IsFinite(BurrowHealFraction) || BurrowHealFraction < 0.f || BurrowHealFraction > 1.f)
	{
		OutError = TEXT("Invalid BurrowHealFraction");
		return false;
	}
	if (!FMath::IsFinite(BurrowUndergroundSeconds) || BurrowUndergroundSeconds < 0.1f)
	{
		OutError = TEXT("Invalid BurrowUndergroundSeconds");
		return false;
	}
	if (!FMath::IsFinite(BurrowCooldown) || BurrowCooldown < 0.f)
	{
		OutError = TEXT("Invalid BurrowCooldown");
		return false;
	}
	if (!FMath::IsFinite(BurrowInvulnerableFraction) || BurrowInvulnerableFraction < 0.f ||
	    BurrowInvulnerableFraction > 1.f)
	{
		OutError = TEXT("Invalid BurrowInvulnerableFraction");
		return false;
	}
	if (!FMath::IsFinite(BurrowVulnerableFraction) || BurrowVulnerableFraction < 0.f || BurrowVulnerableFraction > 1.f)
	{
		OutError = TEXT("Invalid BurrowVulnerableFraction");
		return false;
	}
	if (!FMath::IsFinite(BurrowRecoverySeconds) || BurrowRecoverySeconds < 0.f)
	{
		OutError = TEXT("Invalid BurrowRecoverySeconds");
		return false;
	}
	if (!FMath::IsFinite(PortalScale) || PortalScale < 0.01f)
	{
		OutError = TEXT("Invalid PortalScale");
		return false;
	}
	if (ChargeMinRange > ChargeMaxRange)
	{
		OutError = TEXT("ChargeMinRange exceeds ChargeMaxRange");
		return false;
	}
	return true;
}