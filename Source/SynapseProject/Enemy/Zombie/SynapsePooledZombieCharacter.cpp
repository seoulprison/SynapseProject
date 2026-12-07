// 파일 역할: 공통 적의 좀비를 숨김 대기 → 활성화/추적 → 사망 표시 → 풀 반환 순서로 재사용한다.
#include "Enemy/Zombie/SynapsePooledZombieCharacter.h"
#include "Enemy/Common/AI/SynapseEnemyAIController.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

// 기능: 공통 좀비 AI를 사용하고 피격 중 이동 정지 및 풀 재사용 정책을 설정한다.
ASynapsePooledZombieCharacter::ASynapsePooledZombieCharacter()
{
	bFreezeMovementDuringHit = true;
	AIControllerClass = ASynapseEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

// 기능: 사망 반환 이벤트를 연결하고 첫 활성화 전까지 풀 대기 상태로 만든다.
void ASynapsePooledZombieCharacter::BeginPlay()
{
	Super::BeginPlay();
	HealthComponent->OnDied.AddUniqueDynamic(this, &ASynapsePooledZombieCharacter::HandlePoolDeath);
	ReturnToPool();
}

// 기능: 전투/애니메이션/체력/충돌을 복구하고 지정 플레이어 강제 추적을 시작한다.
bool ASynapsePooledZombieCharacter::ActivateFromPool(const FVector& Location, AActor* Player)
{
	if (bPoolActive || !IsValid(Player))
		return false;
	GetWorldTimerManager().ClearTimer(ReturnTimer);
	SetLifeSpan(0.0f);
	bIsDead = false;
	bIsHitReacting = false;
	bIsAlerting = false;
	ActiveHitMontage = nullptr;
	ActiveAlertMontage = nullptr;
	CancelAttack();
	NextAttackAllowedTime = 0.0;
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		Anim->StopAllMontages(0.0f);
	GetMesh()->SetComponentTickEnabled(true);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	bPoolActive = true;
	HealthComponent->ResetForReuse();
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
		ReturnToPool();
		return false;
	}
	AI->BeginForcedChase(Player);
	ResetZombieVoice();
	PlayZombieVoice(false);
	return true;
}

// 기능: 타이머·공격·피격·AI를 정지하고 몸을 숨겨 다음 활성화 때까지 대기시킨다.
void ASynapsePooledZombieCharacter::ReturnToPool()
{
	ResetZombieVoice();
	bPoolActive = false;
	GetWorldTimerManager().ClearTimer(ReturnTimer);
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

// 기능: 사망한 몸을 잠시 보여 준 뒤 같은 인스턴스를 풀로 반환하도록 예약한다.
void ASynapsePooledZombieCharacter::HandlePoolDeath()
{
	if (!bPoolActive)
		return;
	if (ASynapseEnemyAIController* AI = Cast<ASynapseEnemyAIController>(GetController()))
		AI->SuspendBehaviour();
	GetWorldTimerManager().SetTimer(ReturnTimer, this, &ASynapsePooledZombieCharacter::ReturnToPool,
	                                FMath::Max(0.1f, CorpseVisibleSeconds), false);
}

// 기능: 월드 종료나 액터 제거 시 타이머와 외부 이벤트 연결을 해제한다.
void ASynapsePooledZombieCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	GetWorldTimerManager().ClearTimer(ReturnTimer);
	HealthComponent->OnDied.RemoveDynamic(this, &ASynapsePooledZombieCharacter::HandlePoolDeath);
	Super::EndPlay(Reason);
}
