// 파일 역할: CombatEnemy의 공격 시작·몽타주 진행·타격 검사와 완료 알림.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 적의 AI 공격·자체 체력·위험 기록·사망/착지 통지를 담당한다.
// 연결해서 읽기: AI 공격 작업이 이 적을 호출하고 적은 공격 완료·착지 delegate와 사망 multicast로 결과를 알린다.
// 구분할 점: 공격 완료 통지와 사망 통지는 서로 다른 delegate다. CurrentHP는 예제 내부 체력이다.
// 구현 읽기: 적 공격 전용 cpp: AI 콤보/차지 요청을 몽타주로 실행하고 알림 시 타격 검사와 반복 구간을 처리한다.
// 구현 읽기: 몽타주 종료는 OnAttackCompleted를 실행하여 기다리는 StateTree 작업에 완료를 알린다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "CombatEnemy.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CombatAIController.h"
#include "Components/WidgetComponent.h"
#include "Engine/DamageEvents.h"
#include "CombatLifeBar.h"
#include "TimerManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"

// ==================================================
// AI 공격 시작과 몽타주 완료
// AI 공격 작업이 이 적을 호출하고 적은 공격 완료·착지 delegate와 사망 multicast로 결과를 알린다.
// ==================================================
// 기능: AI가 연속 공격을 시작한다. 공격 횟수는 캐릭터가 결정한다.
void ACombatEnemy::DoAIComboAttack()
{
	// 이미 공격 애니메이션 중이면 요청을 무시한다.
	if (bIsAttacking)
	{
		return;
	}

	// 공격 중임을 기록한다.
	bIsAttacking = true;

	// 이번 연속 공격의 횟수를 정한다.
	TargetComboCount = FMath::RandRange(1, ComboSectionNames.Num() - 1);

	// 공격 횟수 카운터를 초기화한다.
	CurrentComboAttack = 0;

	// 공격 몽타주를 재생한다.
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		const float MontageLength = AnimInstance->Montage_Play(
			ComboAttackMontage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, true);

		// 몽타주 완료 및 중단 이벤트를 연결한다.
		if (MontageLength > 0.0f)
		{
			// 몽타주의 종료 델리게이트를 지정한다.
			AnimInstance->Montage_SetEndDelegate(OnAttackMontageEnded, ComboAttackMontage);
		}
	}
}

// 기능: AI가 차지 공격을 시작한다. 차지 시간은 캐릭터가 결정한다.
void ACombatEnemy::DoAIChargedAttack()
{
	// 이미 공격 애니메이션 중이면 요청을 무시한다.
	if (bIsAttacking)
	{
		return;
	}

	// 공격 중임을 기록한다.
	bIsAttacking = true;

	// 차지 동작을 몇 번 반복할지 정한다.
	TargetChargeLoops = FMath::RandRange(MinChargeLoops, MaxChargeLoops);

	// 차지 반복 카운터를 초기화한다.
	CurrentChargeLoop = 0;

	// 공격 몽타주를 재생한다.
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		const float MontageLength = AnimInstance->Montage_Play(
			ChargedAttackMontage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, true);

		// 몽타주 완료 및 중단 이벤트를 연결한다.
		if (MontageLength > 0.0f)
		{
			// 몽타주의 종료 델리게이트를 지정한다.
			AnimInstance->Montage_SetEndDelegate(OnAttackMontageEnded, ChargedAttackMontage);
		}
	}
}

// 기능: 공격 몽타주가 끝나면 델리게이트를 통해 호출된다.
void ACombatEnemy::AttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// 공격 중 표시를 해제한다.
	bIsAttacking = false;

	// 공격 완료 알림을 호출하여 상태 트리가 다음 처리를 진행하게 한다.
	// 학습 포인트: 완료 전달: 연결된 단일 delegate를 실행한다. StateTree 공격 작업은 이 통지로 자신의 실행을 Succeeded로 끝낸다.
	OnAttackCompleted.ExecuteIfBound();
}

// ==================================================
// 적 근접 충돌과 피해 전달
// 적의 뼈 기준 sweep 결과에 피해/충격을 전달한다.
// ==================================================
// 기능: 공격 충돌 검사를 수행한다.
void ACombatEnemy::DoAttackTrace(FName DamageSourceBone)
{
	// 캐릭터 앞을 스윕하여 공격에 맞을 객체를 찾는다.
	TArray<FHitResult> OutHits;

	// 지정한 소켓 위치에서 시작하여 전방으로 검사한다.
	const FVector TraceStart = GetMesh()->GetSocketLocation(DamageSourceBone);
	const FVector TraceEnd = TraceStart + (GetActorForwardVector() * MeleeTraceDistance);

	// 적의 공격은 폰 객체만 대상으로 하며 상자를 밀어내지는 않는다.
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	// 구 모양으로 스윕한다.
	FCollisionShape CollisionShape;
	CollisionShape.SetSphere(MeleeTraceRadius);

	// 자기 자신은 검사에서 제외한다.
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	if (GetWorld()->SweepMultiByObjectType(
		OutHits, TraceStart, TraceEnd, FQuat::Identity, ObjectParams, CollisionShape, QueryParams))
	{
		// 검출된 객체를 하나씩 처리한다.
		for (const FHitResult& CurrentHit : OutHits)
		{
			/** 액터에 플레이어 태그가 있는지 확인한다. */
			if (CurrentHit.GetActor()->ActorHasTag(FName("Player")))
			{
				// 피해를 받을 수 있는 액터인지 확인한다.
				ICombatDamageable* Damageable = Cast<ICombatDamageable>(CurrentHit.GetActor());

				if (Damageable)
				{
					// 충돌 법선 방향과 위쪽으로 밀어낸다.
					const FVector Impulse = (CurrentHit.ImpactNormal * -MeleeKnockbackImpulse) +
						(FVector::UpVector * MeleeLaunchImpulse);

					// 액터에 피해 이벤트를 전달한다.
					Damageable->ApplyDamage(MeleeDamage, this, CurrentHit.ImpactPoint, Impulse);
				}
			}
		}
	}
}

// ==================================================
// AI 콤보·차지 반복 연결
// AI가 정한 공격 횟수와 반복 수를 읽어 다음 몽타주 섹션을 선택한다.
// ==================================================
// 기능: 연속 공격의 다음 단계를 이어갈지 검사한다.
void ACombatEnemy::CheckCombo()
{
	// 연속 공격 카운터를 증가시킨다.
	++CurrentComboAttack;

	// 이번 연속 공격에서 남은 공격이 있는지 확인한다.
	if (CurrentComboAttack < TargetComboCount)
	{
		// 다음 공격 섹션으로 이동한다.
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_JumpToSection(ComboSectionNames[CurrentComboAttack], ComboAttackMontage);
		}
	}
}

// 기능: 차지 공격의 준비 동작을 반복할지 검사한다.
void ACombatEnemy::CheckChargedAttack()
{
	// 차지 반복 횟수를 증가시킨다.
	++CurrentChargeLoop;

	// 목표 반복 횟수에 따라 몽타주의 반복 또는 공격 섹션으로 이동한다.
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->Montage_JumpToSection(
			CurrentChargeLoop >= TargetChargeLoops ? ChargeAttackSection : ChargeLoopSection,
			ChargedAttackMontage);
	}
}
