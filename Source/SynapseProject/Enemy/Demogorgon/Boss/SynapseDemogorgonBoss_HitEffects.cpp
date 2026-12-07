// 파일 역할: Bullet hit feedback only. Existing health, attack phases and defeat flow remain authoritative.
// Bullet hit feedback only. Existing health, attack phases and defeat flow remain authoritative.
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "Components/SynapseHealthComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "NiagaraFunctionLibrary.h"

float ASynapseDemogorgonBoss::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
                                         AController* EventInstigator, AActor* DamageCauser)
{
	const float PreviousHealth = HealthComponent ? HealthComponent->GetCurrentHealth() : 0.f;
	const float AppliedDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	// Show damage that was actually accepted, including the final hit. Burrow immunity,
	// dead targets, blocked/missed shots and locationless damage produce no blood impact.
	if (!HealthComponent || PreviousHealth <= HealthComponent->GetCurrentHealth() || !BloodHitEffect || !GetWorld() ||
	    GetNetMode() == NM_DedicatedServer || !DamageEvent.IsOfType(FPointDamageEvent::ClassID))
		return AppliedDamage;

	const FHitResult& Hit = static_cast<const FPointDamageEvent&>(DamageEvent).HitInfo;
	if (Hit.GetActor() != this || !Hit.bBlockingHit || Hit.ImpactPoint.ContainsNaN() || Hit.ImpactNormal.ContainsNaN())
		return AppliedDamage;
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextBloodHitAt)
		return AppliedDamage;
	const FVector Normal = Hit.ImpactNormal.IsNearlyZero() ? FVector::UpVector : Hit.ImpactNormal.GetSafeNormal();
	// A pooled world-space burst remains at the hit surface while the boss keeps moving.
	if (UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, BloodHitEffect, Hit.ImpactPoint + Normal * 2.f,
	                                                   Normal.Rotation(), FVector(FMath::Max(0.05f, BloodHitScale)),
	                                                   true, true, ENCPoolMethod::AutoRelease, true))
	{
		++BloodHitEffectsSpawned;
		NextBloodHitAt = Now + FMath::Max(0.f, BloodHitMinimumInterval);
	}
	return AppliedDamage;
}