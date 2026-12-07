// 파일 역할: 좀비 등장/피격 울음의 위치·변형·반복 간격을 관리한다. 인간 적의 전용 음성과는 별개다.
#include "Enemy/Common/Character/SynapseEnemyCharacter.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"

// 기능: 대기/사망/풀 반환 때 음성을 끊고 다음 활성화의 피격 제한을 초기화한다.
void ASynapseEnemyCharacter::ResetZombieVoice()
{
	if (ZombieVoiceComponent)
		ZombieVoiceComponent->Stop();
	NextZombieHurtVoiceAt = 0.0;
	LastZombieHurtVoiceIndex = INDEX_NONE;
	bLastZombieVoiceWasHurt = false;
	ZombieInstanceVoicePitch = FMath::FRandRange(0.92f, 1.08f);
}

// 기능: 등장 울음은 달리면서 재생하고, 실제 비치명 피격은 등장음을 끊어 신음을 우선한다.
void ASynapseEnemyCharacter::PlayZombieVoice(bool bHurt)
{
	if (!GetWorld() || GetNetMode() == NM_DedicatedServer || !ZombieVoiceComponent || !IsGameplayActive())
		return;
	const TArray<TObjectPtr<USoundBase>>& Voices = bHurt ? ZombieHurtVoices : EmergenceVoices;
	TArray<int32, TInlineAllocator<8>> Candidates;
	for (int32 Index = 0; Index < Voices.Num(); ++Index)
		if (IsValid(Voices[Index]))
			Candidates.Add(Index);
	if (Candidates.IsEmpty())
		return;
	const double Now = GetWorld()->GetTimeSeconds();
	if (bHurt && (Now < NextZombieHurtVoiceAt || (bLastZombieVoiceWasHurt && ZombieVoiceComponent->IsPlaying())))
		return;
	if (bHurt && Candidates.Num() > 1)
		Candidates.Remove(LastZombieHurtVoiceIndex);
	const int32 Selected = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
	ZombieVoiceComponent->Stop();
	ZombieVoiceComponent->AttenuationSettings = ZombieVoiceAttenuation;
	ZombieVoiceComponent->SetSound(Voices[Selected]);
	ZombieVoiceComponent->SetVolumeMultiplier(FMath::Max(0.f, ZombieVoiceVolume));
	ZombieVoiceComponent->SetPitchMultiplier(ZombieInstanceVoicePitch);
	ZombieVoiceComponent->Play();
	bLastZombieVoiceWasHurt = bHurt;
	if (bHurt)
	{
		LastZombieHurtVoiceIndex = Selected;
		NextZombieHurtVoiceAt = Now + 0.55;
		++ZombieHurtVoicesPlayed;
	}
	else
	{
		++EmergenceVoicesPlayed;
	}
}
