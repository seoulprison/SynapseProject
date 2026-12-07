// 파일 역할: 인간 적의 실제 PointDamage 명중 위치에 혈흔 효과를 생성하고 부모 피해 처리를 유지한다.
// 인간 적의 명중 혈흔. 체력/사망/AI 처리는 기존 부모 및 체력 컴포넌트가 담당한다.
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/SynapseHealthComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "NiagaraFunctionLibrary.h"

float ASynapseHumanEnemyCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
                                              AController* EventInstigator, AActor* DamageCauser)
{
	const float PreviousHealth = HealthComponent ? HealthComponent->GetCurrentHealth() : 0.0f;
	const float AppliedDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	// 벽 명중, 무효 피해, 이미 죽은 대상, 위치가 없는 일반 피해에는 혈흔을 만들지 않는다.
	// 사망을 일으킨 마지막 명중도 실제 체력 감소가 있으므로 아래 효과를 표시할 수 있다.
	if (!HealthComponent || PreviousHealth <= HealthComponent->GetCurrentHealth() || !BloodHitEffect || !GetWorld() ||
	    !DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		return AppliedDamage;
	}

	const FHitResult& Hit = static_cast<const FPointDamageEvent&>(DamageEvent).HitInfo;
	if (Hit.GetActor() != this || !Hit.bBlockingHit || Hit.ImpactPoint.ContainsNaN() || Hit.ImpactNormal.ContainsNaN())
	{
		return AppliedDamage;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextBloodHitAt)
		return AppliedDamage;
	const FVector Normal = Hit.ImpactNormal.IsNearlyZero() ? FVector::UpVector : Hit.ImpactNormal.GetSafeNormal();
	// 표면 바깥쪽에 생성한다. 몸에 붙이지 않아 사망/이동 중에도 혈흔이 원래 명중점에 남는다.
	if (UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, BloodHitEffect, Hit.ImpactPoint + Normal * 2.0f,
	                                                   Normal.Rotation(), FVector(FMath::Max(0.05f, BloodHitScale)),
	                                                   true, true, ENCPoolMethod::AutoRelease, true))
	{
		++BloodHitEffectsSpawned;
		NextBloodHitAt = Now + FMath::Max(0.0f, BloodHitMinimumInterval);
	}
	return AppliedDamage;
}