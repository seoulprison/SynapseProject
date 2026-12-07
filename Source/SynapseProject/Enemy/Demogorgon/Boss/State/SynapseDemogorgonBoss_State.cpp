// 파일 역할: 같은 ASynapseDemogorgonBoss의 SetState 구현. 상태 진입의 모션·음향·이동·땅굴 효과를 처리한다.
// 학습 안내: 같은 ASynapseDemogorgonBoss의 SetState 구현. 상태 진입의 모션·음향·이동·땅굴 효과를 처리한다.
// 함께 읽기: Docs/Study/07_Boss_StateTree_KO.md (실제 호출 흐름과 확인 문제).
// Responsibility: State. Existing boss class and method signatures are preserved.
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
// 상태 진입 효과와 변경 알림
// State 값을 기록하고 단계별 이동/모션/음향/지하 표현을 적용한다.
// ==================================================
// 상태 진입 처리: 상태와 남은 시간을 기록하고 해당 상태의 이동 설정·애니메이션을 적용한다.
// 호출: 트리 단계 진입 또는 실행 도우미. 상태/남은 시간 기록 → 진입 효과 실행 → OnStateChanged 방송.
// enum 값 멤버가 현재 상태다. switch는 진입 효과를 처리하며 다음 공격의 우선순위를 여기서 고르지 않는다.
void ASynapseDemogorgonBoss::SetState(ESynapseDemogorgonState NewState, float Duration)
{
	bTreePhaseComplete = false;
	const ESynapseDemogorgonState PreviousState = State;
	bAttackSuccessRoarPending = false;
	if (IsValid(AttackSuccessRoarComponent))
	{
		AttackSuccessRoarComponent->Stop();
		AttackSuccessRoarComponent = nullptr;
	}
	if (NewState != ESynapseDemogorgonState::Stalking)
	{
		StopStalkingVoice();
	}
	State = NewState;
	StateTimeRemaining = Duration;
	switch (State)
	{
	case ESynapseDemogorgonState::Idle:
		PlayClip(IdleAnimation, true);
		break;
	case ESynapseDemogorgonState::Stalking:
	{
		UCharacterMovementComponent* Movement = GetCharacterMovement();

		// 일반 추적에서는 이동 방향으로 몸을 돌린다.
		Movement->bOrientRotationToMovement = true;
		Movement->MaxWalkSpeed = FMath::Max(StalkSpeed, 1.0f);

		PlayClip(IdleAnimation, true);
		StartStalkingVoice();
		break;
	}
	case ESynapseDemogorgonState::Windup:
	{
		HaltMovement();

		UCharacterMovementComponent* Movement = GetCharacterMovement();

		// 몸의 방향은 FaceTarget() 이 결정하도록 한다.
		Movement->bOrientRotationToMovement = false;
		Movement->MaxWalkSpeed = FMath::Max(HuntWalkSpeed, 1.0f);

		FaceTarget();
		PlayClip(HuntIdleAnimation, true);
		if (ChargeWindupSound)
		{
			UGameplayStatics::SpawnSoundAttached(ChargeWindupSound, GetRootComponent(), NAME_None, FVector::ZeroVector,
			                                     FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true,
			                                     FMath::Max(ChargeWindupSoundVolume, 0.f));
		}

		if (AAIController* AI = Cast<AAIController>(GetController()))
		{
			AI->MoveToActor(CombatTarget.Get(), FMath::Max(MeleeRange, 50.0f),
			                false, // 도착 거리에 캡슐 크기를 추가하지 않음
			                true,  // 길찾기 사용
			                true   // 이동방향과 바라보는 방향이 달라도 허용
			);
		}
		break;
	}
	case ESynapseDemogorgonState::Charging:
		PlayClip(ChargeAnimation);
		PlayAttackSound();
		break;
	case ESynapseDemogorgonState::Recovering:
		// 근접 타격 직후 도약 실패 모션으로 교체하면 효과음과 팔 동작이 끊어진다.
		if (PreviousState == ESynapseDemogorgonState::MeleeWindup)
		{
			bChargeHitTarget = false;
			break;
		}
		PlayClip(bChargeHitTarget ? ChargeHitAnimation : ChargeMissAnimation);
		bAttackSuccessRoarPending = bChargeHitTarget && ChargeHitAnimation != nullptr;
		bChargeHitTarget = false;
		break;
	case ESynapseDemogorgonState::MeleeWindup:
		PlayClip(MeleeAnimation);
		break;
	case ESynapseDemogorgonState::GroundSlamWindUp:
	{
		// 이동과 길찾기를 멈춘다.
		HaltMovement();

		// 이동 방향으로 몸이 자동 회전하지 않도록 한다.
		GetCharacterMovement()->bOrientRotationToMovement = false;

		// 공격 시작 순간에 한 번만 플레이어를 바라본다.
		FaceTarget();

		// 타격 순간까지 기다릴 시간을 설정한다.
		StateTimeRemaining = FMath::Max(GroundSlamImpactSeconds, 0.1f);

		// 도넛형 가시 위치를 미리 확정하고 각 위치에 경고 장판을 표시한다.
		PrepareGroundSlamSpikeRing();

		// 강타 애니메이션을 반복 없이 재생한다.
		PlayClip(GroundSlamAnimation, false);
		break;
	}
	case ESynapseDemogorgonState::GroundSlamRecovery:
	{
		HaltMovement();

		// 강타 애니메이션을 다시 시작하지 않고 끝까지 이어간다.
		// 회복 시간은 이 상태로 전환하는 쪽에서 Duration으로 전달한다.
		break;
	}
	case ESynapseDemogorgonState::GroundCrackWindUp:
	{
		HaltMovement();
		GetCharacterMovement()->bOrientRotationToMovement = false;
		FaceTarget();
		StateTimeRemaining = FMath::Max(GroundCrackImpactSeconds, 0.1f);
		PlayClip(GroundCrackAnimation, false);
		break;
	}
	case ESynapseDemogorgonState::GroundCrackRecovery:
		HaltMovement();
		break;
	case ESynapseDemogorgonState::GroundBurstWindUp:
	{
		HaltMovement();
		GetCharacterMovement()->bOrientRotationToMovement = false;
		FaceTarget();

		StateTimeRemaining = FMath::Max(GroundBurstImpactSeconds, 0.1f);

		// 현재 바라보는 방향을 기준으로 분출 위치를 미리 저장한다.
		PrepareGroundBurst();

		PlayClip(GroundBurstAnimation, false);
		break;
	}
	case ESynapseDemogorgonState::GroundBurstRecovery:
	{
		HaltMovement();

		GroundBurstLocations.Reset();
		GroundBurstNextIndex = 0;
		GroundBurstStepTimeRemaining = 0.f;
		bGroundBurstSequenceStarted = false;

		break;
	}
	case ESynapseDemogorgonState::BurrowEntering:
		// 땅굴 진입 동작을 한 번 재생한다.
		// 무적은 몸이 지하로 들어가는 시점에 별도로 적용한다.
		BurrowClipElapsed = 0.f;
		BurrowEntryPortal =
		    SpawnBurrowPortal(BurrowOrigin - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
		PlayClip(BurrowEnterAnimation, false);
		if (PortalTravelSound)
		{
			UGameplayStatics::SpawnSoundAttached(PortalTravelSound, GetRootComponent(), NAME_None, FVector::ZeroVector,
			                                     FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true,
			                                     FMath::Max(PortalTravelVolume, 0.f));
		}
		break;
	case ESynapseDemogorgonState::BurrowUnderground:
		// 무적 숨김 충돌을 변경하기 전에 원래 설정을 한 번 저장한다.
		if (!bBurrowSettingsSaved)
		{
			bHiddenBeforeBurrow = IsHidden();
			bDamageableBeforeBurrow = CanBeDamaged();
			CollisionBeforeBurrow = GetCapsuleComponent()->GetCollisionEnabled();

			bBurrowSettingsSaved = true;
		}
		// 지하에서는 길찾기와 물리 이동을 멈춘다.
		HaltMovement();
		GetCharacterMovement()->DisableMovement();

		// 피해를 받지 않고 플레이어의 이동도 막지 않도록 한다.
		SetCanBeDamaged(false);
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// 분리된 신체 메시를 포함해 보스 액터를 숨긴다.
		SetActorHiddenInGame(true);
		if (IsValid(BurrowEntryPortal))
			BurrowEntryPortal->ClosePortal();
		BurrowEntryPortal = nullptr;
		ShowBurrowWarning();
		break;
	case ESynapseDemogorgonState::BurrowEmerging:
	{
		BurrowClipElapsed = 0.f;
		SetActorHiddenInGame(bHiddenBeforeBurrow);
		GetCapsuleComponent()->SetCollisionEnabled(CollisionBeforeBurrow);
		if (State != ESynapseDemogorgonState::BurrowEmerging)
		{
			return;
		}
		// 복귀 위치가 달라졌다면 출현하는 곳에도 실제 포탈을 보여준다.
		const FVector ExitGround =
		    GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		if (!IsValid(BurrowWarningActor) || FVector::Dist2D(BurrowWarningActor->GetActorLocation(), ExitGround) > 30.f)
		{
			ClearBurrowWarning();
			BurrowWarningActor = SpawnBurrowPortal(ExitGround);
		}
		if (IsValid(BurrowWarningActor))
			BurrowWarningActor->PlayExit(BurrowExitAnimation ? BurrowExitAnimation->GetPlayLength() : 1.f);
		PlayClip(BurrowExitAnimation, false);
		break;
	}
	case ESynapseDemogorgonState::Defeated:
	{
		// 추적과 이동을 멈춘다.
		HaltMovement();

		// 포탈 진입 모션은 아직 시작하지 않았다.
		bEscapeAnimationStarted = false;

		// 패배 모션 길이와 추가 대기 시간을 합친다.
		const float DefeatDuration = IsValid(DeathAnimation) ? DeathAnimation->GetPlayLength() : 0.f;

		StateTimeRemaining = FMath::Max(DefeatDuration + FMath::Max(DefeatHoldSeconds, 0.f), 0.1f);

		// 패배 모션을 한 번 재생한다.
		PlayClip(DeathAnimation, false);

		// 패배 모션을 시작할 때 효과음을 한 번 재생한다.
		if (PreviousState != ESynapseDemogorgonState::Defeated && DefeatSound)
		{
			UGameplayStatics::SpawnSoundAttached(DefeatSound, GetRootComponent(), NAME_None, FVector::ZeroVector,
			                                     FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true,
			                                     FMath::Max(DefeatSoundVolume, 0.f), 1.f, 0.f, GroundSlamAttenuation);
		}
		break;
	}
	case ESynapseDemogorgonState::Escaping:
	{
		HaltMovement();
		bEscapeAnimationStarted = false;

		// 포탈을 확보하지 못하면 퇴장 연출을 생략한다.
		if (!OpenEscapePortal())
		{
			bTreePhaseComplete = true;
			break;
		}

		// 포탈이 완전히 열릴때 까지 기다린다.
		StateTimeRemaining = IsValid(PortalOpenAnimation) ? FMath::Max(PortalOpenAnimation->GetPlayLength(), 0.f) : 0.f;

		break;
	}
	case ESynapseDemogorgonState::Dead:
		HaltMovement();
		CloseEscapePortal();
		SetActorHiddenInGame(true);
		break;
	}
	// 이 이벤트를 구독한 블루프린트나 다른 코드에 상태 변경을 알린다.
	OnStateChanged.Broadcast(State);
}