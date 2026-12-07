// 파일 역할: 같은 ASynapseDemogorgonBoss의 단일 애니메이션·공격 음향·추적 음성 이벤트 구현.
// 학습 안내: 같은 ASynapseDemogorgonBoss의 단일 애니메이션·공격 음향·추적 음성 이벤트 구현.
// 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제).
// Responsibility: Presentation. Existing boss class and method signatures are preserved.
// 학습 순서: Tick → SetState → BeginCharge → TickCharge → TryChargeHit → Landed.
// 기본 흐름: 대기 → 추적 → 준비 → 도약 → 회복 → 추적. 가까운 대상은 근접 공격으로 분기한다.
// 전투 상태와 물리 이동 모드는 별개다. 명중 후 Recovering 상태여도 Falling 이동 모드로 착지까지 내려온다.
// 헤더(.h)는 사용할 변수·함수의 선언, 이 파일(.cpp)은 그 함수가 실제로 하는 일을 담는다.
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"

#include "AIController.h"
#include "Audio/AudioManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Enemy/Demogorgon/Portal/SynapseBurrowPortal.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Components/DecalComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/StateTreeComponent.h"
#include "StateTree.h"

// ==================================================
// 보스 애니메이션과 음향 이벤트
// 단일 클립·공격 소리·추적 음성의 재생과 종료 콜백을 관리한다.
// ==================================================
// 애니메이션 재생: 같은 반복 클립의 불필요한 재시작을 막는다. 클립이 없으면 재생을 멈추며, 서로 다른 클립 사이의
// 블렌딩은 하지 않는다. 호출: 상태 진입/이동 표현. 동일한 반복 클립의 재시작을 피하고 현재 클립과 휘두르기 음향 시간을
// 기록한다.
void ASynapseDemogorgonBoss::PlayClip(UAnimSequence* Clip, bool bLoop)
{
	// 같은 반복 클립이면 처음부터 재시작하지 않는다.
	if (Clip != nullptr && bLoop && bCurrentAnimationLoops && CurrentAnimation.Get() == Clip)
	{
		return;
	}

	CurrentAnimation = Clip;
	bCurrentAnimationLoops = bLoop;
	NextSwingSoundIndex = 2;
	if (Clip && !bLoop)
	{
		if (Clip == MeleeAnimation)
			ActiveSwingSoundTimes = MeleeSwingSoundTimes;
		else if (Clip == GroundCrackAnimation)
			ActiveSwingSoundTimes = GroundCrackSwingSoundTimes;
		else if (Clip == GroundBurstAnimation)
			ActiveSwingSoundTimes = GroundBurstSwingSoundTimes;
		else
		{
			ActiveSwingSoundTimes = FVector2D::ZeroVector;
		}
		if (Clip == MeleeAnimation || Clip == GroundCrackAnimation || Clip == GroundBurstAnimation)
			NextSwingSoundIndex = 0;
	}

	if (Clip)
	{
		GetMesh()->PlayAnimation(Clip, bLoop);
	}
	else
	{
		GetMesh()->Stop();
	}
}

// 이동 클립 선택: 실제 속도를 몸 기준 앞뒤·좌우로 변환한다. bHunting이 true면 준비 자세용 클립, false면 일반 걷기
// 클립을 반환한다. 호출: Stalking/Windup 트리 Tick. 기존 속도를 액터의 로컬 좌표로 바꾸어 전후좌우 클립 참조를
// 선택한다. 반환 포인터는 설정에 들어 있는 기존 애니메이션 에셋이며 이 함수가 새 에셋을 생성하지 않는다.
UAnimSequence* ASynapseDemogorgonBoss::SelectMovementAnimation(bool bHunting) const
{
	FVector Velocity = GetVelocity();
	Velocity.Z = 0.0f;

	// 정지 상태에서는 걷기 클립을 선택하지 않는다.
	if (Velocity.SizeSquared() < FMath::Square(5.0f))
	{
		return nullptr;
	}

	// 월드 기준 이동 방향을 보스가 바라보는 방향 기준으로 변환한다.
	const FVector LocalVelocity = GetActorTransform().InverseTransformVectorNoScale(Velocity);

	UAnimSequence* SelectedAnimation = nullptr;

	// 몸 기준 X는 앞뒤, Y는 좌우다. 크기가 더 큰 축을 기준으로 네 방향 중 하나를 고른다.
	if (FMath::Abs(LocalVelocity.X) >= FMath::Abs(LocalVelocity.Y))
	{
		if (LocalVelocity.X >= 0.0f)
		{
			SelectedAnimation = bHunting ? WindupAnimation.Get() : WalkAnimation.Get();
		}
		else
		{
			SelectedAnimation = bHunting ? HuntBackwardAnimation.Get() : WalkBackwardAnimation.Get();
		}
	}
	else
	{
		if (LocalVelocity.Y >= 0.0f)
		{
			SelectedAnimation = bHunting ? HuntRightAnimation.Get() : WalkRightAnimation.Get();
		}
		else
		{
			SelectedAnimation = bHunting ? HuntLeftAnimation.Get() : WalkLeftAnimation.Get();
		}
	}

	return SelectedAnimation;
}

// 빗나가도 공격 동작의 타격 시점에는 소리가 난다. 피해 성공 검사와 분리한다.
// 호출: 공격 진입·휘두르기 타이밍. GameInstance의 기존 AudioManagerSubsystem을 조회해 부착 음향을 요청한다.
void ASynapseDemogorgonBoss::PlayAttackSound()
{
	if (GetGameInstance())
	{
		if (UAudioManagerSubsystem* Audio = GetGameInstance()->GetSubsystem<UAudioManagerSubsystem>())
		{
			Audio->PlayRandomSoundAttached(AttackSounds, GetRootComponent(), AttackSoundVolume);
		}
	}
}

// 호출: 단계 Tick. 현재 단일 노드 애니메이션 시간과 두 음향 시각을 비교하고 인덱스를 먼저 증가시켜 중복을 막는다.
void ASynapseDemogorgonBoss::TickSwingSounds()
{
	const bool bSwingState =
	    State == ESynapseDemogorgonState::MeleeWindup ||
	    (State == ESynapseDemogorgonState::Recovering && CurrentAnimation == MeleeAnimation) ||
	    State == ESynapseDemogorgonState::GroundCrackWindUp || State == ESynapseDemogorgonState::GroundCrackRecovery ||
	    State == ESynapseDemogorgonState::GroundBurstWindUp || State == ESynapseDemogorgonState::GroundBurstRecovery;
	if (!bSwingState || NextSwingSoundIndex >= 2)
		return;
	const UAnimSingleNodeInstance* Animation = GetMesh()->GetSingleNodeInstance();
	if (!Animation)
		return;
	while (NextSwingSoundIndex < 2)
	{
		const float CueTime = NextSwingSoundIndex == 0 ? ActiveSwingSoundTimes.X : ActiveSwingSoundTimes.Y;
		if (Animation->GetCurrentTime() < FMath::Max(CueTime, 0.f))
			break;
		++NextSwingSoundIndex;
		PlayAttackSound();
	}
}

// 이미 음성이 있으면 유지하고, 없으면 추적 중에만 다음 음성을 시작한다.
// 호출: Stalking 진입/기존 음성 종료. 기존 음원이 없을 때 서브시스템에 재생을 요청하고 OnAudioFinished를 연결한다.
void ASynapseDemogorgonBoss::StartStalkingVoice()
{
	if (State != ESynapseDemogorgonState::Stalking || IsValid(StalkingVoiceComponent) || !GetGameInstance())
	{
		return;
	}
	if (UAudioManagerSubsystem* Audio = GetGameInstance()->GetSubsystem<UAudioManagerSubsystem>())
	{
		StalkingVoiceComponent =
		    Audio->PlayRandomSoundAttached(StalkingVoices, GetRootComponent(), StalkingVoiceVolume);
		if (IsValid(StalkingVoiceComponent))
		{
			StalkingVoiceComponent->OnAudioFinished.AddDynamic(this,
			                                                   &ASynapseDemogorgonBoss::HandleStalkingVoiceFinished);
		}
	}
}

// 호출: Stalking 이탈·중단·사망·종료. 동적 종료 delegate를 먼저 해제한 뒤 음원을 멈추고 보관 참조를 비운다.
void ASynapseDemogorgonBoss::StopStalkingVoice()
{
	if (IsValid(StalkingVoiceComponent))
	{
		// Stop도 완료 이벤트를 발생시키므로 먼저 해제해 다음 음성 시작을 막는다.
		StalkingVoiceComponent->OnAudioFinished.RemoveDynamic(this,
		                                                      &ASynapseDemogorgonBoss::HandleStalkingVoiceFinished);
		StalkingVoiceComponent->Stop();
	}
	StalkingVoiceComponent = nullptr;
}

// 호출: 음원 종료 delegate. 이전 수신을 해제하고 참조를 비운 뒤 아직 추적 중이면 다음 음성을 요청한다.
void ASynapseDemogorgonBoss::HandleStalkingVoiceFinished()
{
	if (IsValid(StalkingVoiceComponent))
	{
		StalkingVoiceComponent->OnAudioFinished.RemoveDynamic(this,
		                                                      &ASynapseDemogorgonBoss::HandleStalkingVoiceFinished);
	}
	StalkingVoiceComponent = nullptr;
	StartStalkingVoice();
}