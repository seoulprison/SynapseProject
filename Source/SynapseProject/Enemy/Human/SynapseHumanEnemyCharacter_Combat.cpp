// 파일 역할: 공통 적 체력 처리를 이어받아 소총 경직·피해 단서·사망 음성·래그돌을 관리한다.
// 공통 적의 체력/피격/사망 처리를 유지하고, 인간 적의 소총 상태만 보완한다.
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

// 기능: 월드 종료나 액터 제거 시 타이머와 외부 이벤트 연결을 해제한다.
void ASynapseHumanEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 등록한 수신 함수는 생명주기가 끝날 때 해제한다. 재빙의/PIE 재시작의 중복을 막는다.
	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.RemoveDynamic(this, &ASynapseHumanEnemyCharacter::HandleRifleHealthChanged);
		HealthComponent->OnDied.RemoveDynamic(this, &ASynapseHumanEnemyCharacter::HandleRifleDeath);
	}
	OnTakeAnyDamage.RemoveDynamic(this, &ASynapseHumanEnemyCharacter::HandleRifleDamage);
	if (DamageVoiceComponent)
		DamageVoiceComponent->Stop();
	Super::EndPlay(EndPlayReason);
}

// 기능: 현재 게임 시각이 소총 경직 종료 전인지 검사한다.
bool ASynapseHumanEnemyCharacter::IsRifleStaggered() const
{
	return !bIsDead && GetWorld() && GetWorld()->GetTimeSeconds() < RifleStaggerUntil;
}

// 기능: 탄약/무기/행동 조건을 확인한 뒤 재장전을 요청한다.
bool ASynapseHumanEnemyCharacter::RequestRifleReload()
{
	if (IsRifleBusy() || !RifleAsset || RifleAmmo >= FMath::Max(1, RifleMagazineSize))
		return false;
	StartRifleReload();
	return bRifleReloading;
}

// 기능: 비치명 체력 감소에만 신음과 피격 반응을 적용하고 경직 재사용 시간을 지킨다.
void ASynapseHumanEnemyCharacter::HandleRifleHealthChanged(float PreviousHealth, float CurrentHealth, float MaxHealth)
{
	if (bIsDead || CurrentHealth <= 0 || CurrentHealth >= PreviousHealth || !GetWorld())
		return;
	PlayDamageVoice(false);
	// 회복에는 반응하지 않는다. 피해가 와도 경직 재사용 시간 안이면 시각 반응만 갱신한다.
	RifleHitReaction = 1.0f;
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextRifleStaggerAt)
		return;
	RifleStaggerUntil = Now + FMath::Max(0.0f, RifleHitStaggerDuration);
	NextRifleStaggerAt = Now + FMath::Max(RifleHitStaggerDuration, RifleHitStaggerCooldown);
	SetRifleAiming(false);
	BurstShots = 0;
	// 재장전 시간/탄창 단계는 취소하지 않는다. 중간 탄창 상태가 남는 것을 방지한다.
}

// 기능: 실제 피해의 공격자를 인간 AI에 조사/전투 단서로 전달한다.
void ASynapseHumanEnemyCharacter::HandleRifleDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
                                                    AController* InstigatedBy, AActor* DamageCauser)
{
	if (bIsDead || Damage <= 0 || !HealthComponent || HealthComponent->GetCurrentHealth() <= 0)
		return;
	AActor* Source = InstigatedBy ? InstigatedBy->GetPawn() : DamageCauser;
	if (auto* AI = Cast<ASynapseHumanEnemyAIController>(GetController()))
		AI->NotifyIncomingDamage(Source);
}

// 기능: 사망 음성을 한 번 재생하고 소총/UI를 정리한 뒤 필요하면 다음 프레임 래그돌을 예약한다.
void ASynapseHumanEnemyCharacter::HandleRifleDeath()
{
	PlayDamageVoice(true);
	// 공통 사망 처리와 함께 총구 빛/재장전/경직/UI를 끝낸다. 물리는 다음 프레임에 켠다.
	bRifleAiming = false;
	bRifleReloading = false;
	RifleStaggerUntil = 0.0;
	MuzzleFlash->SetVisibility(false);
	RifleMagazineMesh->SetRelativeLocation(FVector::ZeroVector);
	RifleMagazineMesh->SetVisibility(true);
	RifleMesh->SetRelativeTransform(RifleAttachmentTransform);
	if (AlertWidget)
		AlertWidget->SetVisibility(false);
	// 현재 마네킹에는 사망 montage가 없다. PhysicsAsset이 있으면 서 있는 시체 대신 래그돌을 쓴다.
	// 전용 사망 montage를 나중에 지정하면 부모의 애니메이션을 우선한다.
	if (DeathAnimations.IsEmpty() && GetMesh()->GetPhysicsAsset())
	{
		// OnDied 수신 순서에 의존하지 않는다. 모든 공통 사망 수신자가 충돌 정리를 마친
		// 다음 프레임에 물리를 켜야, 부모의 NoCollision이 래그돌 설정을 덮어쓰지 않는다.
		GetWorldTimerManager().SetTimerForNextTick(this, &ASynapseHumanEnemyCharacter::BeginRifleRagdoll);
	}
	// 이후 소총 보간/사운드를 갱신할 필요가 없다. 사망 montage/물리는 컴포넌트가 수행한다.
	SetActorTickEnabled(false);
}

// 기능: 공통 사망 정리가 끝난 뒤 몸의 충돌/중력/물리를 래그돌 설정으로 전환한다.
void ASynapseHumanEnemyCharacter::BeginRifleRagdoll()
{
	if (!bIsDead || !DeathAnimations.IsEmpty() || !GetMesh()->GetPhysicsAsset())
		return;
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetEnableGravity(true);
	GetMesh()->SetAllBodiesSimulatePhysics(true);
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->WakeAllRigidBodies();
}