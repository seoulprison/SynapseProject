// 파일 역할: 한소라 피격 음향·목소리와 사망 애니메이션·패배 화면 예약을 처리한다.
#include "HanSoraCharacter.h"
#include "Player/SynapseProjectPlayerController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

// ==================================================
// 사망 연출과 패배 화면 요청
// 피격 음성을 멈추고 사망 연출 길이에 맞는 화면을 컨트롤러에 요청한다.
// ==================================================
// 기능: HealthComponent의 OnDied가 호출한다. 중복 실행을 막고 피격 음성을 멈춘 뒤 사망 연출/패배 화면을 요청한다.
void AHanSoraCharacter::PlayDeathAnimation()
{
	if (bDeathAnimationStarted)
		return;
	bDeathAnimationStarted = true;
	// const auto&는 배열의 TWeakObjectPtr<UAudioComponent> 원소를 읽는다. IsValid 후에만 ->로 재생 객체에 접근한다.
	for (const auto& Voice : ActiveHurtVoices)
	{
		if (Voice.IsValid())
			Voice->Stop();
	}
	ActiveHurtVoices.Reset();
	if (DeathVoice)
	{
		UGameplayStatics::SpawnSoundAttached(DeathVoice, GetRootComponent(), NAME_None, FVector::ZeroVector,
		                                     EAttachLocation::KeepRelativeOffset, false, DeathVoiceVolume);
	}
	// 캐릭터는 연출 길이만 전달한다. 타이머와 UI 생성은 PlayerController가 맡는다.
	const float DefeatScreenDelay = DeathAnimation ? DeathAnimation->GetPlayLength() : 0.5f;
	if (ASynapseProjectPlayerController* PlayerController = Cast<ASynapseProjectPlayerController>(GetController()))
	{
		PlayerController->ScheduleDefeatScreen(DefeatScreenDelay);
	}
	if (!DeathAnimation || !GetMesh())
		return;
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		Anim->Montage_Stop(0.0f);
	// Replace locomotion on the UEFN driving mesh; the Han Sora retargeted body still follows it.
	// Non-looping single-node playback holds the last pose instead of blending back to idle.
	GetMesh()->PlayAnimation(DeathAnimation, false);
}

// ==================================================
// 체력 감소의 피격 반응
// 회복을 제외한 체력 감소에 충격음과 생존 중 피격 음성을 재생한다.
// ==================================================
// 기능: OnHealthChanged의 이전/현재 체력을 비교한다. 피해만 소리 내며 치명타는 충격음, 별도 OnDied는 사망 음성을
// 맡는다.
void AHanSoraCharacter::HandleHitImpact(float PreviousHealth, float CurrentHealth, float MaxHealth)
{
	// Health changes once per accepted hit; healing and hits after death stay silent.
	if (CurrentHealth >= PreviousHealth)
		return;
	if (HitImpactSound)
	{
		UGameplayStatics::SpawnSoundAttached(HitImpactSound, GetRootComponent(), NAME_None, FVector::ZeroVector,
		                                     EAttachLocation::KeepRelativeOffset, false, HitImpactVolume);
	}
	// The lethal hit keeps its impact sound; OnDied supplies the dedicated voice.
	if (CurrentHealth <= 0.0f)
		return;
	TArray<USoundBase*, TInlineAllocator<4>> AvailableVoices;
	for (USoundBase* Voice : HurtVoices)
	{
		if (IsValid(Voice))
			AvailableVoices.Add(Voice);
	}
	if (!AvailableVoices.IsEmpty())
	{
		ActiveHurtVoices.RemoveAll([](const auto& Voice) { return !Voice.IsValid() || !Voice->IsPlaying(); });
		// SpawnSoundAttached가 만든 재생 컴포넌트를 약한 목록에 추가한다. 이 목록은 오디오를 강하게 소유하지 않는다.
		UAudioComponent* VoiceAudio = UGameplayStatics::SpawnSoundAttached(
		    AvailableVoices[FMath::RandRange(0, AvailableVoices.Num() - 1)], GetRootComponent(), NAME_None,
		    FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, false, HurtVoiceVolume);
		if (VoiceAudio)
			ActiveHurtVoices.Add(VoiceAudio);
	}
}