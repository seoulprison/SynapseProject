// 학습 안내: 같은 ASynapseEnemyCharacter의 체력 변화·사망 이벤트 수신과 모션/이동/충돌 처리.
// 함께 읽기: Docs/Study/06_Enemy_AI_KO.md (실제 호출 흐름과 확인 문제).
// 파일 역할: 일반 적의 피격 반응과 사망 시 이동·피해·충돌 중단, 피격/사망 몽타주 재생을 처리한다.
#include "Enemy/Common/Character/SynapseEnemyCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "AIController.h"
#include "Enemy/Common/AI/SynapseEnemyAIController.h"
#include "Components/SynapseHealthComponent.h"
#include "TimerManager.h"

// 기능: 배치 좀비를 숨겨 대기시키고 AI·이동·피격 타이머를 정리한다. 맵의 원래 위치는 유지한다.
void ASynapseEnemyCharacter::DeactivateForWave()
{
	ResetZombieVoice();
	bWaveActive = false;
	bFreezeMovementDuringHit = true;
	GetWorldTimerManager().ClearTimer(HitReactionTimer);
	bIsHitReacting = false;
	ActiveHitMontage = nullptr;
	CancelAttack();
	bIsAlerting = false;
	ActiveAlertMontage = nullptr;
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		Anim->StopAllMontages(0.0f);
	if (ASynapseEnemyAIController* AI = Cast<ASynapseEnemyAIController>(GetController()))
		AI->SuspendBehaviour();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->SetComponentTickEnabled(false);
	GetMesh()->SetComponentTickEnabled(false);
	SetCanBeDamaged(false);
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
}

// 기능: 배치 좀비를 복구하고 발견 거리/시야 검사 없이 지정 플레이어 추적을 시작한다.
bool ASynapseEnemyCharacter::ActivateForWave(AActor* Target)
{
	if (bWaveActive || !IsValid(Target))
		return false;
	bWaveActive = true;
	bIsDead = false;
	bIsHitReacting = false;
	bFreezeMovementDuringHit = true;
	SetLifeSpan(0.0f);
	NextAttackAllowedTime = 0.0;
	HealthComponent->ResetForReuse();
	GetMesh()->SetComponentTickEnabled(true);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetCanBeDamaged(true);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	GetCharacterMovement()->SetComponentTickEnabled(true);
	if (!GetController())
		SpawnDefaultController();
	ASynapseEnemyAIController* AI = Cast<ASynapseEnemyAIController>(GetController());
	if (!AI)
	{
		DeactivateForWave();
		return false;
	}
	AI->BeginForcedChase(Target);
	ResetZombieVoice();
	PlayZombieVoice(false);
	return true;
}

// ==================================================
// 일반 적 피격과 사망 수신
// 체력 이벤트를 받아 공격을 취소하고 피격/사망 모션과 이동/충돌을 처리한다.
// ==================================================
// 기능: 피격 반응: 체력이 줄었고 아직 살아 있다면 공격·추적을 중단하고 피격 몽타주를 선택한다. 회복 이벤트에는 반응하지
// 않는다. 호출: HealthComponent의 OnHealthChanged. 실제 체력 감소이고 생존 중일 때 공격을 취소하고 무작위 피격 몽타주를
// 재생한다.
void ASynapseEnemyCharacter::HandleHealthChanged(float PreviousHealth, float CurrentHealth, float MaxHealth)
{
	if (bIsDead || CurrentHealth <= 0.0f)
	{
		return;
	}

	if (CurrentHealth >= PreviousHealth)
	{
		return;
	}

	CancelAttack();

	// 피격 순간 현재 추적 경로와 남아 있는 이동 속도를 모두 제거합니다.
	PlayZombieVoice(true);
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		if (bFreezeMovementDuringHit)
		{
			bIsHitReacting = true;
			ActiveHitMontage = nullptr;
			Movement->DisableMovement();
			// 애니메이션 누락/재생 실패도 영구 정지를 만들지 않도록 짧은 대체 시간을 둔다.
			GetWorldTimerManager().SetTimer(HitReactionTimer, this, &ASynapseEnemyCharacter::FinishHitReaction, 0.35f,
			                                false);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("%s hit: %.1f -> %.1f"), *GetName(), PreviousHealth, CurrentHealth);

	if (!IsValid(GetMesh()) || HitAnimations.IsEmpty())
	{
		return;
	}

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (!IsValid(AnimInstance))
	{
		return;
	}

	const int32 Index = FMath::RandRange(0, HitAnimations.Num() - 1);

	UAnimMontage* HitMontage = HitAnimations[Index].Get();

	if (!IsValid(HitMontage))
	{
		return;
	}

	const float Duration = AnimInstance->Montage_Play(HitMontage);
	if (bFreezeMovementDuringHit && Duration > 0.0f)
	{
		ActiveHitMontage = HitMontage;
		FOnMontageEnded EndDelegate;
		EndDelegate.BindUObject(this, &ASynapseEnemyCharacter::HandleHitMontageEnded);
		AnimInstance->Montage_SetEndDelegate(EndDelegate, HitMontage);
		GetWorldTimerManager().SetTimer(HitReactionTimer, this, &ASynapseEnemyCharacter::FinishHitReaction,
		                                Duration + 0.1f, false);
	}
}

void ASynapseEnemyCharacter::HandleHitMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (ActiveHitMontage != Montage)
		return;
	// 같은 피격 몽타주를 연속 재생하면 이전 재생의 종료 콜백이 늦게 도착할 수 있다.
	// 새 재생이 진행 중인 동안에는 이동 잠금을 풀지 않는다.
	if (const UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		if (Anim->Montage_IsPlaying(Montage))
			return;
	FinishHitReaction();
}

void ASynapseEnemyCharacter::FinishHitReaction()
{
	GetWorldTimerManager().ClearTimer(HitReactionTimer);
	ActiveHitMontage = nullptr;
	if (!bIsHitReacting)
		return;
	bIsHitReacting = false;
	if (!bIsDead && IsGameplayActive())
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

// 기능: 사망: 중복 처리를 막고 공격·이동·피해·충돌을 중단한 뒤 사망 몽타주를 재생한다.
// 호출: HealthComponent의 OnDied. 중복 처리 차단 → 공격 취소 → 피해/이동/충돌 정지 → 사망 몽타주.
void ASynapseEnemyCharacter::HandleDeath()
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	ResetZombieVoice();
	GetWorldTimerManager().ClearTimer(HitReactionTimer);
	bIsHitReacting = false;
	ActiveHitMontage = nullptr;
	CancelAttack();
	SetCanBeDamaged(false);

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UE_LOG(LogTemp, Log, TEXT("%s died"), *GetName());

	if (!IsValid(GetMesh()))
	{
		return;
	}

	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (!IsValid(AnimInstance) || DeathAnimations.IsEmpty())
	{
		return;
	}

	const int32 Index = FMath::RandRange(0, DeathAnimations.Num() - 1);

	UAnimMontage* DeathMontage = DeathAnimations[Index].Get();

	if (!IsValid(DeathMontage))
	{
		return;
	}

	// 진행 중인 피격 몽타주를 중단하고 사망 몽타주로 전환한다.
	AnimInstance->Montage_Play(DeathMontage);
}
