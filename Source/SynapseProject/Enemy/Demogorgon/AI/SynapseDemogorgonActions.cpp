// 파일 역할: 새 Actions 클래스가 아니라 ASynapseDemogorgonBoss 멤버 구현. 트리 조건·단계 진입·진행 결과를 제공한다.
// 학습 안내: 새 Actions 클래스가 아니라 ASynapseDemogorgonBoss 멤버 구현. 트리 조건·단계 진입·진행 결과를 제공한다.
// 함께 읽기: Docs/Study/07_Boss_StateTree_KO.md (실제 호출 흐름과 확인 문제).
// StateTree action implementation: these phases execute mechanics, never select the next phase.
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

#include "StateTreeExecutionTypes.h"

// ==================================================
// 전투 준비·중단·공격 조건
// StateTree 조건이 읽을 대상/요청/접지/에셋/거리와 쿨다운을 검사한다.
// ==================================================
// 호출: StateTree 조건/Idle 작업. 사망·중단 요청 없이 기존 약한 대상이 살아 있는지 조회한다.
bool ASynapseDemogorgonBoss::IsTreeEncounterReady() const
{
	return !bDeathRequested && !bEncounterStopRequested && IsTargetAlive(CombatTarget.Get());
}

// 호출: StateTree 중단 조건/단계 Tick. 상태와 중단 요청·대상 상실을 보고 전투 중단 필요를 반환한다.
bool ASynapseDemogorgonBoss::ShouldTreeStop() const
{
	if (bDeathRequested || State == ESynapseDemogorgonState::Dead || State == ESynapseDemogorgonState::Idle)
		return false;
	// A lethal pounce still finishes its landing and recovery. Explicit cancellation overrides this.
	return bEncounterStopRequested ||
	       (!IsTargetAlive(CombatTarget.Get()) && State != ESynapseDemogorgonState::Charging &&
	        State != ESynapseDemogorgonState::Recovering);
}

// 호출: StateTree 공격 조건. 접지·대상·시야·각 공격 에셋/거리/쿨다운 조건을 검사한다.
// 조건 함수는 다음 상태를 직접 바꾸지 않는다. 공격 전환의 실제 구성은 트리 에셋에 있다.
bool ASynapseDemogorgonBoss::CanStartTreeAttack(ESynapseDemogorgonState Attack) const
{
	if (!IsTreeEncounterReady() || !GetCharacterMovement()->IsMovingOnGround())
		return false;
	if (Attack == ESynapseDemogorgonState::BurrowEntering)
		return BurrowCooldownRemaining <= 0.f && BurrowEnterAnimation && BurrowExitAnimation;
	if (!HasClearSight(CombatTarget.Get()))
		return false;
	const float Distance = GetDistanceTo(CombatTarget.Get());
	switch (Attack)
	{
	case ESynapseDemogorgonState::GroundCrackWindUp:
		return GroundCrackAnimation && GroundCrackCooldownRemaining <= 0.f &&
		       Distance <= FMath::Max(GroundCrackTriggerRange, 1.f) &&
		       Distance > FMath::Max(GroundSlamTriggerRange, 1.f);
	case ESynapseDemogorgonState::GroundSlamWindUp:
		return GroundSlamAnimation && GroundSlamCooldownRemaining <= 0.f &&
		       Distance <= FMath::Max(GroundSlamTriggerRange, 1.f);
	case ESynapseDemogorgonState::GroundBurstWindUp:
		return GroundBurstAnimation && GroundBurstCooldownRemaining <= 0.f &&
		       Distance <= FMath::Max(GroundBurstTriggerRange, 1.f);
	case ESynapseDemogorgonState::MeleeWindup:
		return Distance <= MeleeRange;
	case ESynapseDemogorgonState::Windup:
		return Cast<ACharacter>(CombatTarget.Get()) && ChargeCooldownRemaining <= 0.f && Distance >= ChargeMinRange &&
		       Distance <= ChargeMaxRange;
	default:
		return false;
	}
}

// ==================================================
// 선택된 단계의 진입
// 트리에서 받은 Phase에 맞춰 시간과 시작 동작을 준비한다.
// ==================================================
// 호출: FSynapseBossPhaseTask::EnterState. 단계별 시작 함수/시간을 준비하고 SetState 또는 진입 도우미를 호출한다.
// 현재 Dead 진입에서 OnDefeated를 방송한다. Defeated/Escaping 실행 분기는 연결되어 있지 않다.
bool ASynapseDemogorgonBoss::EnterTreePhase(ESynapseDemogorgonState Phase)
{
	bTreePhaseComplete = false;
	if (Phase == ESynapseDemogorgonState::Dead)
	{
		if (State != Phase)
		{
			SetState(Phase);
			OnDefeated.Broadcast();
		}
		return true;
	}
	// 처치 후에는 패배와 포탈 퇴장 상태의 진입을 허용한다.
	if (Phase == ESynapseDemogorgonState::Defeated || Phase == ESynapseDemogorgonState::Escaping)
	{
		// 살아 있는 보스는 퇴장 연출에 들어가지 않는다.
		if (!bDeathRequested)
		{
			return false;
		}

		SetState(Phase);
		return true;
	}
	if (bDeathRequested)
		return false;
	if (Phase == ESynapseDemogorgonState::Idle)
	{
		// Initial idle must not undo the cinematic's hidden/collision/movement setup.
		if (State != Phase)
		{
			StopEncounter();
			SetState(Phase);
		}
		bEncounterStopRequested = false;
		return true;
	}
	if (bEncounterStopRequested)
		return false;
	float Duration = 0.f;
	switch (Phase)
	{
	case ESynapseDemogorgonState::Stalking:
		if (!IsTreeEncounterReady())
			return false;
		PathRefreshRemaining = 0.f;
		break;
	case ESynapseDemogorgonState::Windup:
		Duration = FMath::Max(WindupSeconds, .1f);
		break;
	case ESynapseDemogorgonState::Charging:
		BeginCharge();
		return State == Phase && !bEncounterStopRequested;
	case ESynapseDemogorgonState::MeleeWindup:
		HaltMovement();
		FaceTarget();
		Duration = FMath::Max(MeleeWindupSeconds, .1f);
		break;
	case ESynapseDemogorgonState::Recovering:
	case ESynapseDemogorgonState::GroundSlamRecovery:
	case ESynapseDemogorgonState::GroundCrackRecovery:
	case ESynapseDemogorgonState::GroundBurstRecovery:
		Duration = PendingRecoveryDuration;
		break;
	case ESynapseDemogorgonState::BurrowEntering:
		if (TryBeginBurrow())
			return true;
		BurrowCooldownRemaining = 1.f;
		return false;
	case ESynapseDemogorgonState::BurrowUnderground:
		Duration = FMath::Max(BurrowUndergroundSeconds, .1f);
		break;
	case ESynapseDemogorgonState::BurrowEmerging:
		BeginBurrowEmergence();
		return State == Phase && !bEncounterStopRequested;
	default:
		break;
	}
	SetState(Phase, Duration);
	return true;
}

// ==================================================
// 단계 진행과 완료 결과
// 현재 단계의 시간/이동/피해/복원을 진행하고 트리 실행 결과를 반환한다.
// ==================================================
// 호출: FSynapseBossPhaseTask::Tick. 단계 시간과 모션/타격/출현을 진행하고 Running/Succeeded/Failed 값을 돌려준다.
// 회복 시간·단계 완료 bool은 보스 인스턴스 값이다. 성공 결과를 받은 뒤의 상태 선택은 StateTree 전환이 담당한다.
EStateTreeRunStatus ASynapseDemogorgonBoss::TickTreePhase(ESynapseDemogorgonState Phase, float DeltaSeconds)
{
	// 퇴장 단계는 사망 후에도 계속 진행한다.
	if (Phase == ESynapseDemogorgonState::Defeated || Phase == ESynapseDemogorgonState::Escaping)
	{
		if (!bDeathRequested || State != Phase)
		{
			return EStateTreeRunStatus::Failed;
		}

		if (bTreePhaseComplete)
		{
			return EStateTreeRunStatus::Succeeded;
		}

		// 포탈이 사라졌다면 연출을 생략하고 완료한다.
		if (Phase == ESynapseDemogorgonState::Escaping && !IsValid(EscapePortal))
		{
			bTreePhaseComplete = true;
			return EStateTreeRunStatus::Succeeded;
		}

		StateTimeRemaining -= DeltaSeconds;

		if (StateTimeRemaining > 0.f)
		{
			return EStateTreeRunStatus::Running;
		}

		// 포탈 열림이 끝났으면 진입 모션을 한 번 시작한다.
		if (Phase == ESynapseDemogorgonState::Escaping && !bEscapeAnimationStarted)
		{
			bEscapeAnimationStarted = true;
			StateTimeRemaining = GetEscapeDuration();
			PlayClip(EscapeAnimation, false);

			return EStateTreeRunStatus::Running;
		}

		// 패배 대기 또는 진입 모션이 끝났다.
		bTreePhaseComplete = true;
		return EStateTreeRunStatus::Succeeded;
	}
	if (bDeathRequested || bEncounterStopRequested)
		return EStateTreeRunStatus::Running;
	if (State != Phase)
		return EStateTreeRunStatus::Failed;
	if (Phase == ESynapseDemogorgonState::Idle)
		return IsTreeEncounterReady() ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
	if (ShouldTreeStop())
		return EStateTreeRunStatus::Running;
	if (bTreePhaseComplete)
		return EStateTreeRunStatus::Succeeded;
	StateTimeRemaining -= DeltaSeconds;
	TickSwingSounds();
	switch (State)
	{
	case ESynapseDemogorgonState::Stalking:
	{
		UAnimSequence* MovementAnimation = SelectMovementAnimation(false);

		if (MovementAnimation)
		{
			PlayClip(MovementAnimation, true);
		}
		else
		{
			PlayClip(IdleAnimation, true);
		}

		// 길찾기는 매 프레임 요청하지 않고 0.3초마다 갱신한다.
		PathRefreshRemaining -= DeltaSeconds;
		if (PathRefreshRemaining <= 0.f)
		{
			PathRefreshRemaining = .3f;
			GetCharacterMovement()->MaxWalkSpeed = FMath::Max(StalkSpeed, 1.f);
			if (auto* AI = Cast<AAIController>(GetController()))
			{
				AI->MoveToActor(CombatTarget.Get(), FMath::Max(10.f, MeleeRange * .5f), false);
			}
		}
		break;
	}
	case ESynapseDemogorgonState::Windup:
	{
		// 준비 중에는 계속 플레이어를 바라본다.
		FaceTarget();

		if (StateTimeRemaining <= 0.0f)
		{
			return EStateTreeRunStatus::Succeeded;
		}
		UAnimSequence* MovementAnimation = SelectMovementAnimation(true);

		if (MovementAnimation)
		{
			PlayClip(MovementAnimation, true);
		}
		else
		{
			PlayClip(HuntIdleAnimation, true);
		}

		break;
	}
	case ESynapseDemogorgonState::Charging:
		// 실제 이동은 캐릭터 이동 컴포넌트가 처리하고 여기서는 접촉만 검사한다.
		TickCharge(DeltaSeconds);
		break;
	case ESynapseDemogorgonState::Recovering:
		if (bAttackSuccessRoarPending && CurrentAnimation == ChargeHitAnimation)
		{
			const UAnimSingleNodeInstance* Animation = GetMesh()->GetSingleNodeInstance();
			if (Animation && Animation->GetCurrentTime() >= FMath::Max(AttackSuccessRoarStartTime, 0.f))
			{
				bAttackSuccessRoarPending = false;
				if (GetGameInstance())
				{
					if (UAudioManagerSubsystem* Audio = GetGameInstance()->GetSubsystem<UAudioManagerSubsystem>())
						AttackSuccessRoarComponent = Audio->PlayRandomSoundAttached(
						    AttackSuccessRoars, GetRootComponent(), AttackSuccessRoarVolume);
				}
			}
		}
		// 명중 직후 공중에서 회복을 시작할 수 있으므로 시간과 착지를 모두 확인한다.
		if (StateTimeRemaining <= 0.f && GetCharacterMovement()->IsMovingOnGround())
		{
			if (!IsTargetAlive(CombatTarget.Get()))
			{
				StopEncounter();
				return EStateTreeRunStatus::Running;
			}
			PathRefreshRemaining = 0.f;
			bTreePhaseComplete = true;
		}
		break;
	case ESynapseDemogorgonState::MeleeWindup:
		if (StateTimeRemaining <= 0.f)
		{
			ApplyMeleeDamage();
			if (State != ESynapseDemogorgonState::Dead)
			{
				PendingRecoveryDuration = FMath::Max(MeleeRecoverySeconds, .1f);
				bTreePhaseComplete = true;
			}
		}
		break;
	case ESynapseDemogorgonState::GroundSlamWindUp:
	{
		if (StateTimeRemaining <= 0.f)
		{
			// 타격 시간이 되었으므로 한 번 피해를 검사한다.
			PlayAttackSound();
			if (GroundSlamVoice)
			{
				UGameplayStatics::SpawnSoundAttached(
				    GroundSlamVoice, GetRootComponent(), NAME_None, FVector::ZeroVector, FRotator::ZeroRotator,
				    EAttachLocation::KeepRelativeOffset, true, FMath::Max(GroundSlamVoiceVolume, 0.f), 1.f, 0.f,
				    GroundSlamAttenuation);
			}
			ShowGroundSlamDecal();
			SpawnGroundSlamSpikeRing();
			ApplyGroundSlamDamage();

			// 피해 처리 중 사망하거나 전투가 중단됐다면 덮어쓰지 않는다.
			if (State != ESynapseDemogorgonState::GroundSlamWindUp)
			{
				break;
			}

			// 강타 시작부터 지금까지 실제로 지난 시간.
			const float ElapsedSeconds = FMath::Max(GroundSlamImpactSeconds, 0.1f) - StateTimeRemaining;

			const float AnimationLength = GroundSlamAnimation ? GroundSlamAnimation->GetPlayLength() : 0.f;

			// 1. 남은 애니메이션 시간을 계산한다.
			const float RemainingAnimationSeconds = FMath::Max(AnimationLength - ElapsedSeconds, 0.f);

			// 2. 최소 회복 시간과 비교해서 최종 회복 시간을 계산한다.
			const float RecoveryDuration =
			    FMath::Max(FMath::Max(GroundSlamRecoverySeconds, 0.1f), RemainingAnimationSeconds);

			PendingRecoveryDuration = RecoveryDuration;
			bTreePhaseComplete = true;
		}
		break;
	}
	case ESynapseDemogorgonState::GroundSlamRecovery:
	{
		if (StateTimeRemaining <= 0.f && GetCharacterMovement()->IsMovingOnGround())
		{
			// 회복을 마친 순간부터 재사용 대기를 시작한다.
			GroundSlamCooldownRemaining = FMath::Max(GroundSlamCooldown, 0.f);

			// 추적으로 돌아가면 바로 경로를 다시 요청한다.
			PathRefreshRemaining = 0.f;
			bTreePhaseComplete = true;
		}
		break;
	}
	case ESynapseDemogorgonState::GroundCrackWindUp:
	{
		if (StateTimeRemaining <= 0.f)
		{
			ShowGroundCrackDecal();

			FVector ImpactLocation;
			if (TraceGroundCrackImpact(ImpactLocation))
			{
				const FRotator DustRotation(0.f, GetActorRotation().Yaw, 0.f);
				ShowGroundCrackDust(ImpactLocation, DustRotation);
				if (GroundCrackExplosionSound)
					UGameplayStatics::SpawnSoundAtLocation(
					    this, GroundCrackExplosionSound, ImpactLocation, FRotator::ZeroRotator,
					    FMath::Max(GroundCrackExplosionVolume, 0.f), 1.f, 0.f, GroundSlamAttenuation);
			}

			ApplyGroundCrackDamage();

			// 피해 처리 중 전투가 끝났다면 회복 상태로 덮어쓰지 않는다.
			if (State != ESynapseDemogorgonState::GroundCrackWindUp)
			{
				break;
			}

			const float ElapsedSeconds = FMath::Max(GroundCrackImpactSeconds, 0.1f) - StateTimeRemaining;
			const float AnimationLength = GroundCrackAnimation ? GroundCrackAnimation->GetPlayLength() : 0.f;
			const float RemainingAnimationSeconds = FMath::Max(AnimationLength - ElapsedSeconds, 0.f);
			const float RecoveryDuration =
			    FMath::Max(FMath::Max(GroundCrackRecoverySeconds, 0.1f), RemainingAnimationSeconds);

			PendingRecoveryDuration = RecoveryDuration;
			bTreePhaseComplete = true;
		}
		break;
	}
	case ESynapseDemogorgonState::GroundCrackRecovery:
	{
		if (StateTimeRemaining <= 0.f && GetCharacterMovement()->IsMovingOnGround())
		{
			GroundCrackCooldownRemaining = FMath::Max(GroundCrackCooldown, 0.f);
			PathRefreshRemaining = 0.f;
			bTreePhaseComplete = true;
		}
		break;
	}
	case ESynapseDemogorgonState::GroundBurstWindUp:
	{
		// 애니메이션의 첫 타격 시간이 지나면 연속 분출을 시작한다.
		if (!bGroundBurstSequenceStarted && StateTimeRemaining <= 0.f)
		{
			bGroundBurstSequenceStarted = true;
			// 54번은 보스의 포효이므로 연속 분출 전체에서 한 번만 재생한다.
			if (GroundBurstExplosionSound)
				UGameplayStatics::SpawnSoundAttached(
				    GroundBurstExplosionSound, GetRootComponent(), NAME_None, FVector::ZeroVector,
				    FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true,
				    FMath::Max(GroundBurstExplosionVolume, 0.f), 1.f, 0.f, GroundSlamAttenuation);
			GroundBurstNextIndex = 0;
			GroundBurstStepTimeRemaining = 0.f;
		}

		if (bGroundBurstSequenceStarted)
		{
			TickGroundBurst(DeltaSeconds);
		}

		break;
	}
	case ESynapseDemogorgonState::GroundBurstRecovery:
	{
		if (StateTimeRemaining <= 0.f && GetCharacterMovement()->IsMovingOnGround())
		{
			GroundBurstCooldownRemaining = FMath::Max(GroundBurstCooldown, 0.f);

			PathRefreshRemaining = 0.f;
			bTreePhaseComplete = true;
		}

		break;
	}
	case ESynapseDemogorgonState::BurrowEntering:
		BurrowClipElapsed += DeltaSeconds;
		if (BurrowEnterAnimation && BurrowClipElapsed >= BurrowEnterAnimation->GetPlayLength() *
		                                                     FMath::Clamp(BurrowInvulnerableFraction, 0.f, 1.f))
		{
			SetCanBeDamaged(false);
		}
		// 진입 동작이 끝나면 지하 대기 상태로 넘어간다.
		if (StateTimeRemaining <= 0.f)
		{
			bTreePhaseComplete = true;
		}
		break;
	case ESynapseDemogorgonState::BurrowUnderground:
		if (StateTimeRemaining <= 0.f)
		{
			bTreePhaseComplete = true;
		}
		break;
	case ESynapseDemogorgonState::BurrowEmerging:
		BurrowClipElapsed += DeltaSeconds;
		if (BurrowExitAnimation && BurrowClipElapsed >= BurrowExitAnimation->GetPlayLength() *
		                                                    FMath::Clamp(BurrowVulnerableFraction, 0.f, 1.f))
		{
			SetCanBeDamaged(bDamageableBeforeBurrow);
		}
		if (StateTimeRemaining <= 0.f)
		{
			RestoreBurrowSettings();
			if (bDeathRequested || bEncounterStopRequested || State == ESynapseDemogorgonState::Dead)
			{
				return EStateTreeRunStatus::Running;
			}
			BurrowCooldownRemaining = FMath::Max(BurrowCooldown, 0.f);
			GetCharacterMovement()->SetMovementMode(MOVE_Falling);
			PathRefreshRemaining = 0.f;
			bTreePhaseComplete = true;
			// 정상 출현을 마친 경우에만 한 번 회복한다. 중단/사망 경로에서는 호출하지 않는다.
			if (bTreePhaseComplete && IsTargetAlive(CombatTarget.Get()) && IsValid(HealthComponent) &&
			    HealthComponent->GetCurrentHealth() > 0.f)
			{
				const float BeforeHealth = HealthComponent->GetCurrentHealth();
				const float Healed =
				    HealthComponent->Heal(HealthComponent->GetMaxHealth() * FMath::Clamp(BurrowHealFraction, 0.f, 1.f));
				UE_LOG(LogTemp, Log, TEXT("Burrow heal: %s | %.1f -> %.1f | healed %.1f"), *GetName(), BeforeHealth,
				       HealthComponent->GetCurrentHealth(), Healed);
			}
		}
		break;
	default:
		break;
	}
	return bTreePhaseComplete ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}