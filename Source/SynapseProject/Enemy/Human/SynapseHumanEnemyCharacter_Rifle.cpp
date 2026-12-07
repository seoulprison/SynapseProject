// 파일 역할: 소총 행동 시작·발사 조건·탄약 소비·총성·피해를 실행한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/WidgetComponent.h"
#include "Components/AudioComponent.h"
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Enemy/Human/SynapseHumanRifleAnimInstance.h"
#include "Components/SynapseHealthComponent.h"
#include "Perception/AISense_Hearing.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

// 기능: 지정된 소총 애니메이션을 동적 몽타주로 재생하고 동작 길이를 반환한다.
float ASynapseHumanEnemyCharacter::PlayRifleAction(UAnimSequence* Animation)
{
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (!Anim || !Animation)
		return 0.0f;
	UAnimMontage* Montage = Anim->PlaySlotAnimationAsDynamicMontage(Animation, TEXT("DefaultSlot"), 0.15f, 0.15f);
	return Montage ? Animation->GetPlayLength() : 0.0f;
}

// 기능: 사망·재장전·경직·준비시간 때문에 새 소총 동작을 시작할 수 없는지 확인한다.
bool ASynapseHumanEnemyCharacter::IsRifleBusy() const
{
	return bIsDead || bRifleReloading || IsRifleStaggered() ||
	       (GetWorld() && GetWorld()->GetTimeSeconds() < RifleBusyUntil);
}

// 기능: 생존 상태에 맞춰 조준을 켜고 조준 해제 시 점사 카운트를 초기화한다.
void ASynapseHumanEnemyCharacter::SetRifleAiming(bool bAiming)
{
	bRifleAiming = bAiming && !bIsDead;
	if (!bRifleAiming)
		BurstShots = 0;
}

// 기능: 재장전 시작/종료 시각과 단계별 소리의 중복 재생 마스크를 초기화한다.
void ASynapseHumanEnemyCharacter::StartRifleReload()
{
	if (IsRifleBusy())
		return;
	bRifleReloading = true;
	RifleReloadStartedAt = GetWorld()->GetTimeSeconds();
	RifleBusyUntil = RifleReloadStartedAt + FMath::Max(1.0f, RifleReloadDuration);
	RifleReloadSoundMask = 0;
}

// 기능: 눈/총구 사선과 아군을 검사한 뒤 한 발을 소비하고 반동·총성·피해를 실행한다.
bool ASynapseHumanEnemyCharacter::TryFireRifle(AActor* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bRifleAiming || IsRifleBusy() || Now < NextRifleShotAt || !IsValid(Target) || !RifleMesh->GetStaticMesh() ||
	    !RifleMesh->DoesSocketExist(RifleMuzzleSocketName))
		return false;
	if (RifleAmmo <= 0)
	{
		StartRifleReload();
		return false;
	}
	FVector Aim = Target->GetActorLocation();
	if (const ACharacter* Character = Cast<ACharacter>(Target))
		Aim.Z += Character->BaseEyeHeight * 0.35f;
	// 눈에서 대상까지도 검사해 총구가 벽 밖으로 돌출돼도 벽 너머로 쏘지 않는다.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HumanRifle), true, this);
	FHitResult Sight;
	if (GetWorld()->LineTraceSingleByChannel(Sight, GetPawnViewLocation(), Aim, ECC_Visibility, Params) &&
	    Sight.GetActor() != Target)
		return false;
	const FVector Start = RifleMesh->GetSocketLocation(RifleMuzzleSocketName);
	// 조준선이 몸/총구와 너무 어긋나면 발사를 기다린다.
	const FVector AimDirection = (Aim - Start).GetSafeNormal();
	if (FVector::DotProduct(RifleMesh->GetSocketTransform(RifleMuzzleSocketName).GetUnitAxis(EAxis::X), AimDirection) <
	    0.85f)
		return false;
	const FVector Direction =
	    FMath::VRandCone(AimDirection, FMath::DegreesToRadians(FMath::Clamp(RifleSpreadDegrees, 0.0f, 10.0f)));
	FHitResult Hit;
	const FVector End = Start + Direction * 2000.0f;
	bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
	// 플레이어 캡슐은 Visibility/Camera를 무시한다. Pawn 객체를 별도로 조회하고
	// 환경 충돌보다 가까운 경우에만 선택하여 벽과 다른 적이 탄환을 막게 한다.
	FHitResult PawnHit;
	FCollisionObjectQueryParams PawnObjects;
	PawnObjects.AddObjectTypesToQuery(ECC_Pawn);
	PawnObjects.AddObjectTypesToQuery(ECC_GameTraceChannel2);
	if (GetWorld()->LineTraceSingleByObjectType(PawnHit, Start, End, PawnObjects, Params) &&
	    (!bHit || PawnHit.Distance < Hit.Distance))
	{
		Hit = PawnHit;
		bHit = true;
	}
	// 실제 탄환 사선도 재검사한다. 퍼짐 때문에 아군 쪽으로 향하면 탄약을 소비하지 않는다.
	if (bHit && Cast<ASynapseEnemyCharacter>(Hit.GetActor()))
		return false;
	--RifleAmmo;
	++RifleShotsFired;
	++BurstShots;
	// 한 판단에 한 발만 발사한다. 저프레임에서 누적 탄을 한꺼번에 발사하지 않는다.
	NextRifleShotAt = Now + (BurstShots >= 3 ? 0.9f : FMath::Max(0.05f, RifleShotInterval));
	if (BurstShots >= 3)
		BurstShots = 0;
	RifleRecoil = 3.0f;
	FlashUntil = Now + 0.06;
	MuzzleFlash->SetVisibility(true);
	if (RifleShotSound)
		UGameplayStatics::PlaySoundAtLocation(this, RifleShotSound, Start, 0.45f);
	UAISense_Hearing::ReportNoiseEvent(this, Start, 1.0f, this, 1600.0f, TEXT("HumanCombat"));
	if (bHit && Hit.GetActor() == Target)
	{
		UGameplayStatics::ApplyPointDamage(Target, FMath::Max(0.0f, RifleDamage), Direction, Hit, GetController(), this,
		                                   nullptr);
	}
	UE_LOG(LogTemp, Log, TEXT("[HumanRifle] %s Shot=%d Ammo=%d Hit=%s"), *GetName(), RifleShotsFired, RifleAmmo,
	       *GetNameSafe(Hit.GetActor()));
	return true;
}