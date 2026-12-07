// 파일 역할: CombatCharacter의 공격 시작·몽타주 진행·타격 검사와 완료 알림.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 캐릭터의 입력·근접 공격·자체 체력·사망을 담당한다.
// 연결해서 읽기: 캐릭터가 카메라와 체력 위젯 컴포넌트를 만들고 AnimNotify/전투 인터페이스/플레이어 컨트롤러와 연결된다.
// 구분할 점: CurrentHP/MaxHP는 이 예제의 자체 체계다. SynapseHealthComponent의 체력과 같은 저장소로 읽지 않는다.
// 구현 읽기: 공격 전용 cpp: 입력 캐시 → 몽타주 → AnimNotify 판정 → sweep 피해 전달과 다음 공격 연결을 처리한다.
// 구현 읽기: TArray<FHitResult>는 값 결과 목록이며 CurrentHit.GetActor()로 기존 액터를 찾아 인터페이스를 빌려 호출한다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "CombatCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "CombatLifeBar.h"
#include "Engine/DamageEvents.h"
#include "TimerManager.h"
#include "Engine/LocalPlayer.h"
#include "CombatPlayerController.h"

// ==================================================
// 공격 입력 캐시와 차지 유지
// 캐릭터가 카메라와 체력 위젯 컴포넌트를 만들고 AnimNotify/전투 인터페이스/플레이어 컨트롤러와 연결된다.
// ==================================================
// 기능: 조작 장치나 UI의 연속 공격 누름 입력을 처리한다.
void ACombatCharacter::DoComboAttackStart()
{
	// 이미 공격 애니메이션을 재생 중인지 확인한다.
	if (bIsAttacking)
	{
		// 나중에 유효 시간을 검사할 수 있도록 입력 시각을 저장한다.
		CachedAttackInputTime = GetWorld()->GetTimeSeconds();

		return;
	}

	// 연속 공격을 실행한다.
	ComboAttack();
}

// 기능: 조작 장치나 UI의 연속 공격 해제 입력을 처리한다.
void ACombatCharacter::DoComboAttackEnd()
{
	// 현재는 구현이 비어 있는 자리다.
}

// 기능: 조작 장치나 UI의 차지 공격 누름 입력을 처리한다.
void ACombatCharacter::DoChargedAttackStart()
{
	// 차지 공격 입력을 누르고 있음을 기록한다.
	bIsChargingAttack = true;

	if (bIsAttacking)
	{
		// 나중에 유효 시간을 검사할 수 있도록 입력 시각을 저장한다.
		CachedAttackInputTime = GetWorld()->GetTimeSeconds();

		return;
	}

	ChargedAttack();
}

// 기능: 조작 장치나 UI의 차지 공격 해제 입력을 처리한다.
void ACombatCharacter::DoChargedAttackEnd()
{
	// 차지 공격 입력 유지 표시를 해제한다.
	bIsChargingAttack = false;

	// 차지 동작을 한 번 이상 반복했다면 즉시 차지 공격을 내보낸다.
	if (bHasLoopedChargedAttack)
	{
		CheckChargedAttack();
	}
}

// ==================================================
// 몽타주 재생과 공격 완료
// 콤보/차지 상태·위험 통지를 준비하고 몽타주를 실행하며 완료 뒤 입력 캐시를 처리한다.
// ==================================================
// 기능: 연속 공격을 실행한다.
void ACombatCharacter::ComboAttack()
{
	// 공격 중임을 기록한다.
	bIsAttacking = true;

	// 연속 공격 횟수를 초기화한다.
	ComboCount = 0;

	// 적에게 곧 공격받을 수 있음을 알린다.
	NotifyEnemiesOfIncomingAttack();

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

// 기능: 차지 공격을 실행한다.
void ACombatCharacter::ChargedAttack()
{
	// 공격 중임을 기록한다.
	bIsAttacking = true;

	// 차지 동작 반복 여부를 초기화한다.
	bHasLoopedChargedAttack = false;

	// 적에게 곧 공격받을 수 있음을 알린다.
	NotifyEnemiesOfIncomingAttack();

	// 차지 공격 몽타주를 재생한다.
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
void ACombatCharacter::AttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// 공격 중 표시를 해제한다.
	bIsAttacking = false;

	// 저장된 입력이 아직 유효한 시간 안인지 검사한다.
	if (GetWorld()->GetTimeSeconds() - CachedAttackInputTime <= AttackInputCacheTimeTolerance)
	{
		// 차지 공격 버튼을 계속 누르고 있는지 확인한다.
		if (bIsChargingAttack)
		{
			// 차지 공격을 실행한다.
			ChargedAttack();
		}
		else
		{
			// 일반 공격을 실행한다.
			ComboAttack();
		}
	}
}

// ==================================================
// 타격 sweep와 피해 전달
// 뼈 위치에서 충돌 결과를 얻고 피해 인터페이스에 피해와 충격을 전달한다.
// ==================================================
// 기능: 공격의 충돌 검사를 수행한다.
// 학습 포인트: 호출 주체: AnimNotify가 ICombatAttacker를 통해 요청한다. 뼈 위치 sweep 결과를 피해 인터페이스로 전달한다.
void ACombatCharacter::DoAttackTrace(FName DamageSourceBone)
{
	// 캐릭터 앞을 스윕하여 공격에 맞을 객체를 찾는다.
	TArray<FHitResult> OutHits;

	// 지정한 소켓 위치에서 시작하여 전방으로 검사한다.
	const FVector TraceStart = GetMesh()->GetSocketLocation(DamageSourceBone);
	const FVector TraceEnd = TraceStart + (GetActorForwardVector() * MeleeTraceDistance);

	// 폰과 동적 월드 객체 타입을 검사한다.
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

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
			// 피해 수신이 가능한 액터에 맞았는지 확인한다.
			// 학습 포인트: 인터페이스 주소: 피격 액터의 피해 계약에 접근한다. actor 메모리를 복사하거나 이 함수가 소유하는 피해 객체를 생성하지 않는다.
			ICombatDamageable* Damageable = Cast<ICombatDamageable>(CurrentHit.GetActor());

			if (Damageable)
			{
				// 충돌 법선 방향과 위쪽으로 밀어낸다.
				const FVector Impulse = (CurrentHit.ImpactNormal * -MeleeKnockbackImpulse) +
					(FVector::UpVector * MeleeLaunchImpulse);

				// 액터에 피해 이벤트를 전달한다.
				Damageable->ApplyDamage(MeleeDamage, this, CurrentHit.ImpactPoint, Impulse);

				// 효과 재생 등을 위해 블루프린트 처리 함수를 호출한다.
				DealtDamage(MeleeDamage, CurrentHit.ImpactPoint);
			}
		}
	}
}

// ==================================================
// 다음 공격 연결과 위험 통지
// 입력 유지/캐시에 맞는 섹션으로 연결하고 근처 적에 다가오는 공격을 알린다.
// ==================================================
// 기능: 연속 공격 연결 여부를 검사한다.
void ACombatCharacter::CheckCombo()
{
	// 차지 공격이 아닌 공격 애니메이션을 재생 중인지 확인한다.
	if (bIsAttacking && !bIsChargingAttack)
	{
		// 마지막 공격 입력이 아직 유효한지 확인한다.
		if (GetWorld()->GetTimeSeconds() - CachedAttackInputTime <= ComboInputCacheTimeTolerance)
		{
			// 같은 입력으로 두 번 실행되지 않도록 입력 기록을 소비한다.
			CachedAttackInputTime = 0.0f;

			// 연속 공격 카운터를 증가시킨다.
			++ComboCount;

			// 이어갈 연속 공격 섹션이 있는지 확인한다.
			if (ComboCount < ComboSectionNames.Num())
			{
				// 적에게 곧 공격받을 수 있음을 알린다.
				NotifyEnemiesOfIncomingAttack();

				// 다음 연속 공격 섹션으로 이동한다.
				if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
				{
					AnimInstance->Montage_JumpToSection(ComboSectionNames[ComboCount], ComboAttackMontage);
				}
			}
		}
	}
}

// 기능: 차지 공격 입력 유지 여부를 검사한다.
void ACombatCharacter::CheckChargedAttack()
{
	// 차지 동작을 한 번 이상 반복했음을 기록한다.
	bHasLoopedChargedAttack = true;

	// 버튼 유지 여부에 따라 차지 반복 또는 실제 공격 섹션으로 이동한다.
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->Montage_JumpToSection(
			bIsChargingAttack ? ChargeLoopSection : ChargeAttackSection, ChargedAttackMontage);
	}
}

// 기능: 주변 적에게 공격이 다가옴을 알려 반응할 기회를 준다.
void ACombatCharacter::NotifyEnemiesOfIncomingAttack()
{
	// 캐릭터 앞을 스윕하여 공격에 맞을 객체를 찾는다.
	TArray<FHitResult> OutHits;

	// 액터 위치에서 시작하여 전방으로 스윕한다.
	const FVector TraceStart = GetActorLocation();
	const FVector TraceEnd = TraceStart + (GetActorForwardVector() * DangerTraceDistance);

	// 폰 객체 타입만 검사한다.
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	// 구 모양으로 스윕한다.
	FCollisionShape CollisionShape;
	CollisionShape.SetSphere(DangerTraceRadius);

	// 자기 자신은 검사에서 제외한다.
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	if (GetWorld()->SweepMultiByObjectType(
		OutHits, TraceStart, TraceEnd, FQuat::Identity, ObjectParams, CollisionShape, QueryParams))
	{
		// 검출된 객체를 하나씩 처리한다.
		for (const FHitResult& CurrentHit : OutHits)
		{
			// 피해 수신이 가능한 액터에 맞았는지 확인한다.
			ICombatDamageable* Damageable = Cast<ICombatDamageable>(CurrentHit.GetActor());

			if (Damageable)
			{
				// 적에게 알린다.
				Damageable->NotifyDanger(GetActorLocation(), this);
			}
		}
	}
}
