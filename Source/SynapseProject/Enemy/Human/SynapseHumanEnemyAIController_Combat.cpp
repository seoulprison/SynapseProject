// 파일 역할: 추적 중 조준·소총 발사를 결정하고 저장 호환용 근접 공격 경로를 보존한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Navigation/PathFollowingComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

// 기능: 사격 거리의 흔들림을 억제하고 후퇴/재장전·조준·아군 사선·발사와 접근을 결정한다.
void ASynapseHumanEnemyAIController::UpdateChase(double Now)
{
	AActor* Target = ObservedTarget.Get();
	if (!bHasVisualContact || !IsLivingPlayer(Target))
	{
		return;
	}

	const float Distance = FVector::Dist(Target->GetActorLocation(), HumanCharacter->GetActorLocation());
	const float StopDistance = FMath::Clamp(RiflePreferredDistance, 100.0f, RifleAttackRange * 0.8f);
	// 정지/추적 경계를 다르게 두어 사격 거리에서 앞뒤로 떨리지 않는다.
	if (Distance <= StopDistance)
		bRiflePositionReached = true;
	if (Distance > StopDistance + 250.0f)
		bRiflePositionReached = false;
	SetFocalPoint(LastKnownLocation, EAIFocusPriority::Gameplay);
	// 후퇴/재장전 이동이 우선이다. 이동을 시작했다면 이 판단에서 사격하지 않는다.
	if (UpdateRifleTactics(Target, Distance, Now))
		return;
	if (bRiflePositionReached && Distance <= RifleAttackRange && LineOfSightTo(Target))
	{
		StopMovement();
		bMovementRequested = false;
		HumanCharacter->SetRifleAiming(true);
		if (RifleAimReadyAt <= 0.0)
			RifleAimReadyAt = Now + FMath::Max(0.1f, RifleAimTime);
		const FVector Direction = (Target->GetActorLocation() - HumanCharacter->GetActorLocation()).GetSafeNormal2D();
		const float Facing = FVector::DotProduct(HumanCharacter->GetActorForwardVector(), Direction);
		if (Now >= RifleAimReadyAt && Facing >= FMath::Cos(FMath::DegreesToRadians(12.0f)) && Target->CanBeDamaged())
		{
			// 눈으로는 보이더라도 총구 사선에 아군이 있을 수 있다. 먼저 안전한 사선을 찾는다.
			const FVector Feet = HumanCharacter->GetActorLocation() -
			                     FVector(0, 0, HumanCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
			if (HasClearRifleLane(Feet, Target))
			{
				RifleLaneBlockedSince = 0.0;
				HumanCharacter->TryFireRifle(Target);
			}
			else if (!HumanCharacter->IsRifleBusy())
			{
				if (RifleLaneBlockedSince <= 0.0)
					RifleLaneBlockedSince = Now;
				if (Now - RifleLaneBlockedSince >= 1.2 && Now >= NextRifleRepositionAt)
				{
					BeginRifleReposition(Target, false, false, Now);
				}
			}
		}
		return;
	}
	HumanCharacter->SetRifleAiming(false);
	RifleAimReadyAt = 0.0;
	if (Now < NextMoveRequestTime)
	{
		return;
	}
	const bool bGoalMoved = FVector::DistSquared(LastMoveDestination, LastKnownLocation) > FMath::Square(100.0f);
	if (!bMovementRequested || bGoalMoved || GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		const float Acceptance = FMath::Max(1.0f, StopDistance - 75.0f);
		RequestLocationMove(LastKnownLocation, Acceptance);
		NextMoveRequestTime = Now + 0.6;
	}
}

// 기능: 보존된 근접 공격 경로의 생존·관측·거리·정면·벽 가림 조건을 검사한다.
bool ASynapseHumanEnemyAIController::CanMeleeAttackTarget(AActor* Target) const
{
	// 순서: 적 생존 → 발견 확정 → 실제 관측 대상 → 거리 → 정면 → 벽 가림.
	if (!bRunning || !HumanCharacter.IsValid() || HumanCharacter->IsHumanDead() ||
	    (ControlledHealth.IsValid() && ControlledHealth->GetCurrentHealth() <= 0.0f))
	{
		return false;
	}
	if ((CurrentState != ESynapseHumanAIState::Chase && CurrentState != ESynapseHumanAIState::MeleeWindup) ||
	    !bHasVisualContact || !IsLivingPlayer(Target) || ObservedTarget.Get() != Target || !Target->CanBeDamaged())
	{
		return false;
	}
	const FVector Offset = Target->GetActorLocation() - HumanCharacter->GetActorLocation();
	if (Offset.ContainsNaN() || Offset.SizeSquared() > FMath::Square(FMath::Max(10.0f, MeleeAttackRange)))
	{
		return false;
	}
	const FVector Direction = Offset.GetSafeNormal2D();
	const float Facing = FVector::DotProduct(HumanCharacter->GetActorForwardVector().GetSafeNormal2D(), Direction);
	if (!Direction.IsNearlyZero() &&
	    Facing < FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(MeleeHalfAngle, 1.0f, 90.0f))))
	{
		return false;
	}
	return LineOfSightTo(Target);
}

// 기능: 보존된 근접 경로의 준비/회복 종료 시각을 설정한다. 현재 소총 추적에서는 호출하지 않는다.
void ASynapseHumanEnemyAIController::BeginMeleeAttack(AActor* Target, double Now)
{
	if (Now < NextMeleeAttackTime || !CanMeleeAttackTarget(Target))
	{
		return;
	}
	SetHumanState(ESynapseHumanAIState::MeleeWindup);
	MeleeTarget = Target;
	const float Windup = FMath::Max(0.1f, MeleeWindupTime);
	MeleePhaseEndsAt = Now + Windup;
	NextMeleeAttackTime = MeleePhaseEndsAt + FMath::Max(0.1f, MeleeRecoveryTime) + FMath::Max(0.0f, MeleeCooldown);
	SetFocalPoint(LastKnownLocation, EAIFocusPriority::Gameplay);
}

// 기능: 보존된 근접 경로에서 타격 순간 조건을 재검사하고 회복 및 다음 행동을 결정한다.
void ASynapseHumanEnemyAIController::UpdateMeleeAttack(double Now)
{
	if (Now < MeleePhaseEndsAt)
	{
		return;
	}
	if (CurrentState == ESynapseHumanAIState::MeleeRecovery)
	{
		// 회복이 끝나면 기존 추적/단서 조사 흐름으로 돌려준다.
		if (bHasVisualContact && IsLivingPlayer(ObservedTarget.Get()))
		{
			SetHumanState(ESynapseHumanAIState::Chase);
			SetFocalPoint(LastKnownLocation, EAIFocusPriority::Gameplay);
		}
		else if (bHasKnownLocation)
		{
			BeginInvestigation(LastKnownLocation);
		}
		else
		{
			BeginSearch();
		}
		return;
	}

	AActor* Target = MeleeTarget.Get();
	// 준비 시작 때의 거리로 명중을 예약하지 않는다.
	// 타격 순간 거리/정면/시야/생존을 다시 검사하여 회피가 가능하다.
	const bool bHit = CanMeleeAttackTarget(Target);
	// 피해 이벤트가 다른 행동을 호출해도 중복 타격하지 않도록 먼저 회복으로 전환한다.
	SetHumanState(ESynapseHumanAIState::MeleeRecovery);
	MeleePhaseEndsAt = Now + FMath::Max(0.1f, MeleeRecoveryTime);
	// 낮은 프레임에서는 실제 타격 시각이 늦어진다. 다음 공격도 그만큼 늦춘다.
	NextMeleeAttackTime = FMath::Max(NextMeleeAttackTime, MeleePhaseEndsAt + FMath::Max(0.0f, MeleeCooldown));
	if (bHit)
	{
		UGameplayStatics::ApplyDamage(Target, FMath::Max(0.0f, MeleeDamage), this, HumanCharacter.Get(), nullptr);
	}
#if !UE_BUILD_SHIPPING
	if (bDrawPerceptionDebug)
	{
		UE_LOG(LogTemp, Log, TEXT("[HumanMelee] %s | %s"), *GetName(), bHit ? TEXT("Hit") : TEXT("Miss"));
	}
#endif
}