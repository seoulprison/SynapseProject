// 파일 역할: 인간 적의 피격 신음/사망 음성을 선택하고 중복·연속 반복·사망 후 재생을 제어한다.
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"

// 기능: 신음 간격·재생 중복·직전 클립 반복을 막고 사망 음성은 신음을 끊어 한 번 재생한다.
void ASynapseHumanEnemyCharacter::PlayDamageVoice(bool bDeath)
{
	if (!GetWorld() || GetNetMode() == NM_DedicatedServer || !DamageVoiceComponent)
		return;
	const double Now = GetWorld()->GetTimeSeconds();
	if (bDeath)
	{
		if (bDeathVoicePlayed)
			return;
		bDeathVoicePlayed = true;
		// 사망 음성은 신음의 재생/대기 간격을 무시하고 현재 신음을 중단한다.
		DamageVoiceComponent->Stop();
	}
	else if (bDeathVoicePlayed || Now < NextHurtVoiceAt || DamageVoiceComponent->IsPlaying())
	{
		return;
	}

	const TArray<TObjectPtr<USoundBase>>& Voices = bDeath ? DeathVoices : HurtVoices;
	TArray<int32, TInlineAllocator<8>> Candidates;
	for (int32 Index = 0; Index < Voices.Num(); ++Index)
		if (IsValid(Voices[Index]))
			Candidates.Add(Index);
	if (Candidates.IsEmpty())
		return;
	if (!bDeath && Candidates.Num() > 1)
		Candidates.Remove(LastHurtVoiceIndex);
	const int32 Selected = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
	DamageVoiceComponent->AttenuationSettings = VoiceAttenuation;
	DamageVoiceComponent->SetVolumeMultiplier(FMath::Max(0.f, VoiceVolume));
	DamageVoiceComponent->SetSound(Voices[Selected]);
	DamageVoiceComponent->Play();
	if (bDeath)
	{
		++DeathVoicesPlayed;
	}
	else
	{
		LastHurtVoiceIndex = Selected;
		NextHurtVoiceAt = Now + FMath::Max(0.f, HurtVoiceMinimumInterval);
		++HurtVoicesPlayed;
	}
}