// 파일 역할: CombatEnemy의 체력·피해·사망·위험 감지와 피격 착지 처리.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 적의 AI 공격·자체 체력·위험 기록·사망/착지 통지를 담당한다.
// 연결해서 읽기: AI 공격 작업이 이 적을 호출하고 적은 공격 완료·착지 delegate와 사망 multicast로 결과를 알린다.
// 구분할 점: 공격 완료 통지와 사망 통지는 서로 다른 delegate다. CurrentHP는 예제 내부 체력이다.
// 구현 읽기: 적 체력 전용 cpp: 피해·사망·회복·위험 기록과 착지 알림을 처리한다.
// 구현 읽기: OnEnemyDied.Broadcast는 여러 구독자에게, OnEnemyLanded.ExecuteIfBound는 연결된 단일 delegate에 알린다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 예약 읽기: SetTimer는 콜백을 나중에 실행하도록 등록한다. FTimerHandle은 예약 식별자이며 객체 주소나 소유 포인터가 아니다.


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
// 위험 정보 조회와 피해 요청
// AI 공격 작업이 이 적을 호출하고 적은 공격 완료·착지 delegate와 사망 multicast로 결과를 알린다.
// ==================================================
// 기능: 마지막으로 공격받은 위치를 반환한다.
const FVector& ACombatEnemy::GetLastDangerLocation() const
{
	return LastDangerLocation;
}

// 기능: 마지막으로 공격받은 게임 시간을 반환한다.
float ACombatEnemy::GetLastDangerTime() const
{
	return LastDangerTime;
}

// 기능: 피해와 밀려남 이벤트를 처리한다.
void ACombatEnemy::ApplyDamage(
	float Damage, AActor* DamageCauser, const FVector& DamageLocation, const FVector& DamageImpulse)
{
	// 액터에 피해 이벤트를 전달한다.
	FDamageEvent DamageEvent;
	const float ActualDamage = TakeDamage(Damage, DamageEvent, nullptr, DamageCauser);

	// 실제로 받은 피해가 0보다 클 때만 밀림과 효과를 처리한다.
	if (ActualDamage > 0.0f)
	{
		// 밀려나는 충격량을 적용한다.
		GetCharacterMovement()->AddImpulse(DamageImpulse, true);

		// 캐릭터가 래그돌 상태인지 확인한다.
		if (GetMesh()->IsSimulatingPhysics())
		{
			// 래그돌에 충격량을 가한다.
			GetMesh()->AddImpulseAtLocation(DamageImpulse * GetMesh()->GetMass(), DamageLocation);
		}

		// 공격 몽타주를 정지하여 공격을 중단한다.
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(0.1f, ComboAttackMontage);
			AnimInstance->Montage_Stop(0.1f, ChargedAttackMontage);
		}

		// 효과 재생 등의 처리를 블루프린트로 넘긴다.
		ReceivedDamage(ActualDamage, DamageLocation, DamageImpulse.GetSafeNormal());
	}
}

// ==================================================
// 사망·회복·위험 기록과 제거
// 사망 구독자 통지와 제거 예약, 체력 회복 및 마지막 위험 데이터를 처리한다.
// ==================================================
// 기능: 사망 이벤트를 처리한다.
void ACombatEnemy::HandleDeath()
{
	// 체력바를 숨긴다.
	LifeBar->SetHiddenInGame(true);

	// 사망 후 다시 맞지 않도록 캡슐 충돌을 끈다.
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 캐릭터 이동을 비활성화한다.
	GetCharacterMovement()->DisableMovement();

	// 전신 래그돌 물리를 활성화한다.
	GetMesh()->SetSimulatePhysics(true);

	// 사망 이벤트를 호출하여 구독자에게 알린다.
	// 학습 포인트: 여러 구독자: 사망 multicast를 방송한다. 스포너의 다음 생성 예약과 공격 완료 delegate를 구분한다.
	OnEnemyDied.Broadcast();

	// 사망 후 처리 타이머를 설정한다.
	GetWorld()->GetTimerManager().SetTimer(
		DeathTimer, this, &ACombatEnemy::RemoveFromLevel, DeathRemovalTime);
}

// 기능: 회복 이벤트를 처리한다.
void ACombatEnemy::ApplyHealing(float Healing, AActor* Healer)
{
	// 현재는 구현이 비어 있는 자리다.
}

// 기능: 다가오는 공격에 적이 반응하도록 알린다.
void ACombatEnemy::NotifyDanger(const FVector& DangerLocation, AActor* DangerSource)
{
	// 플레이어에게 공격받은 상황인지 확인한다.
	if (DangerSource && DangerSource->ActorHasTag(FName("Player")))
	{
		// 위험 위치와 현재 게임 시간을 저장한다.
		LastDangerLocation = DangerLocation;
		LastDangerTime = GetWorld()->GetTimeSeconds();
	}
}

// 기능: 사망한 캐릭터를 맵에서 제거한다.
void ACombatEnemy::RemoveFromLevel()
{
	// 이 액터를 제거한다.
	Destroy();
}

// ==================================================
// 자체 HP와 착지 완료 통지
// 피해의 체력 소진/피격 반응을 처리하고 착지 시 물리 상태 복원과 delegate 실행을 수행한다.
// ==================================================
// 기능: 기본 피해 수신 함수를 재정의한다.
float ACombatEnemy::TakeDamage(
	float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// 캐릭터가 살아 있을 때만 피해를 처리한다.
	if (CurrentHP <= 0.0f)
	{
		return 0.0f;
	}

	// 현재 체력을 감소시킨다.
	CurrentHP -= Damage;

	// 체력이 소진되었는지 확인한다.
	if (CurrentHP <= 0.0f)
	{
		// 사망 처리를 실행한다.
		HandleDeath();
	}
	else
	{
		// 체력바를 갱신한다.
		LifeBarWidget->SetLifePercentage(CurrentHP / MaxHP);

		// 골반은 수직으로 유지하면서 부분 래그돌 물리를 켠다.
		GetMesh()->SetPhysicsBlendWeight(0.5f);
		GetMesh()->SetBodySimulatePhysics(PelvisBoneName, false);
	}

	// 받은 피해량을 반환한다.
	return Damage;
}

// 기능: 착지 시 피격 래그돌 물리를 초기화한다.
void ACombatEnemy::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	// 캐릭터가 아직 살아 있는지 확인한다.
	if (CurrentHP >= 0.0f)
	{
		// 래그돌 물리를 끈다.
		GetMesh()->SetPhysicsBlendWeight(0.0f);
	}

	// 상태 트리에 착지 알림을 전달한다.
	OnEnemyLanded.ExecuteIfBound();
}
