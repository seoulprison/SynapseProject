// 파일 역할: 권총 사격·장착·해제·재장전과 관련 몽타주 알림을 처리한다.
// Copyright Epic Games, Inc. All Rights Reserved.
#include "SynapseProjectCharacter.h"
#include "SynapseProject.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/DamageType.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "EngineDefines.h"
#include "Components/PointLightComponent.h"
#include "Sound/SoundBase.h"
#include "Perception/AISense_Hearing.h"
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "EngineUtils.h"

// ==================================================
// 권총 발사와 피해 전달
// 카메라 조준점을 총구 경로로 다시 검사하고 유효한 발사의 탄약과 피해를 처리한다.
// ==================================================
// 기능: 사격: 카메라 선 검사로 조준점을 정한 뒤 총구에서 그 지점까지 다시 검사한다. 총구 앞 장애물을 반영하고 실제 적중
// 액터에 점 피해를 전달한다. 호출 주체는 좌클릭 입력이다. PistolRange는 사거리 제한 대신 총구 기준 기본 피해 거리다.
void ASynapseProjectCharacter::Fire()
{
	// 체력 컴포넌트가 없거나 사망했다면 발사하지 않는다.
	if (!IsValid(HealthComponent) || HealthComponent->GetCurrentHealth() <= 0.0f)
	{
		return;
	}

	// 총이 없거나, 조준하지 않거나, 획득 연출 중이면 발사하지 않는다.
	if (!bHasGunEquipped || !bIsAiming || bIsEquipping || bIsReloading)
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());

	UWorld* World = GetWorld();

	if (!IsValid(PlayerController) || !PlayerController->IsLocalController() || !IsValid(World))
	{
		return;
	}

	// 1. 플레이어가 실제로 보고 있는 카메라 위치와 방향.
	FVector CameraLocation;
	FRotator CameraRotation;

	// 두 지역 값은 출력 인자로 채워진다. 컨트롤러/월드 포인터는 기존 객체를 빌려 쓰며 여기서 소유하지 않는다.
	PlayerController->GetPlayerViewPoint(CameraLocation, CameraRotation);

	const double ShotTime = World->GetTimeSeconds();
	if (ShotTime < NextPistolFireTime)
	{
		return;
	}
	if (PistolAmmo <= 0)
	{
		ReloadPistol();
		return;
	}

	// 2. 무기 사거리로 자르지 않고 엔진의 float 충돌 검사 정밀도 범위까지 조준한다.
	// 무한대 좌표는 물리 검사에 사용할 수 없으므로 엔진이 정의한 넓은 유한 길이를 쓴다.
	const double TraceDistance = UE_FLOAT_HUGE_DISTANCE;

	const FVector TraceStart = CameraLocation;
	const FVector TraceEnd = TraceStart + CameraRotation.Vector() * TraceDistance;

	// 3. 자신은 충돌 검사에서 제외한다.
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	FHitResult HitResult;

	// 4. 선과 처음 부딪힌 물체를 찾는다.
	// FHitResult는 값 구조체다. 결과를 받는 참조 인자로 전달하고 이후 .으로 그 안의 값을 읽는다.
	const bool bHit = World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);

	// 맞았다면 충돌 지점, 아니면 최대 거리의 끝을 목표로 사용한다.
	const FVector TargetPoint = bHit ? HitResult.ImpactPoint : TraceEnd;

	// 5. 총 메시와 총구 소켓을 확인한다.
	static const FName MuzzleSocketName(TEXT("Muzzle"));

	if (!IsValid(EquippedGunMesh) || !EquippedGunMesh->DoesSocketExist(MuzzleSocketName))
	{
		UE_LOG(LogSynapseProject, Warning, TEXT("Frie cancelled: Muzzle socket is missing."));
		return;
	}

	// 6. 총구의 월드 위치에서 조준 목표를 향한다.
	const FVector MuzzleLocation = EquippedGunMesh->GetSocketLocation(MuzzleSocketName);

	const FVector ShotDirection = (TargetPoint - MuzzleLocation).GetSafeNormal();

	if (ShotDirection.IsNearlyZero())
	{
		return;
	}

	// 유효한 발사는 피해 거리에 관계없이 같은 탄약·발사 간격·총성 정책을 사용한다.
	NextPistolFireTime = ShotTime + FMath::Max(PistolFireInterval, 0.01f);
	--PistolAmmo;
	bAutoReloadPending = PistolAmmo == 0;
	// Only an accepted shot flashes; rejected clicks and reloads have no effect.
	PistolMuzzleFlashUntil = ShotTime + 0.07;
	const FVector FlashLocation = MuzzleLocation + ShotDirection * 3.f;
	PistolMuzzleBurst->SetWorldLocation(FlashLocation);
	PistolMuzzleBurstCross->SetWorldLocation(FlashLocation);
	const FQuat ShotRotation = FRotationMatrix::MakeFromX(ShotDirection).ToQuat();
	PistolMuzzleBurst->SetWorldRotation(ShotRotation * FRotator(90.f, 0.f, 0.f).Quaternion());
	PistolMuzzleBurstCross->SetWorldRotation(ShotRotation * FRotator(0.f, 0.f, 90.f).Quaternion());
	UpdatePistolMuzzleFlash();
	// 재생되는 오디오는 귀에 들리는 연출이고, AI 청각은 별도의 감지 이벤트다.
	// 취소/빈 탄창/발사 간격 거부는 여기까지 오지 않으므로 적에게 가짜 총성을 주지 않는다.
	// 명중 여부와 음량 설정에 관계없이 실제 발사 당시 총구를 조사할 단서로 남긴다.
	if (PistolNoiseRange > 0.f)
	{
		UAISense_Hearing::ReportNoiseEvent(World, MuzzleLocation, 1.f, this, PistolNoiseRange, TEXT("PlayerGunshot"));
	}
	// 청각 반경과 음량 설정에 관계없이 실제 발사는 전체 적의 전투를 시작한다.
	// 취소/빈 탄창/발사 간격 거부는 이 지점까지 도달하지 않는다.
	for (TActorIterator<ASynapseHumanEnemyAIController> It(World); It; ++It)
	{
		It->NotifyPlayerGunshot(this, MuzzleLocation);
	}
	if (PistolShotTailSound)
	{
		UGameplayStatics::SpawnSoundAttached(
		    PistolShotTailSound, EquippedGunMesh, MuzzleSocketName, FVector::ZeroVector, FRotator::ZeroRotator,
		    EAttachLocation::KeepRelativeOffset, true, FMath::Max(PistolShotVolume, 0.f));
	}
	// 총구 경로를 조준 표면까지 검사한다. PistolRange를 넘겨도 탄환을 잘라 버리지 않는다.
	const double ShotDistance = FVector::Distance(MuzzleLocation, TargetPoint) + 1.0;
	const FVector ShotEnd = MuzzleLocation + ShotDirection * ShotDistance;

	FHitResult ShotHit;

	// QueryParams는 위에서 만든 자신을 제외하는 검사 설정이다.
	const bool bShotHit =
	    World->LineTraceSingleByChannel(ShotHit, MuzzleLocation, ShotEnd, ECC_Visibility, QueryParams);

	const FVector ShotImpactPoint = bShotHit ? ShotHit.ImpactPoint : ShotEnd;

	if (bShotHit)
	{
		UE_LOG(LogSynapseProject, Log, TEXT("Shot hit: %s | Position: %s"), *GetNameSafe(ShotHit.GetActor()),
		       *ShotImpactPoint.ToString());
	}
	else
	{
		UE_LOG(LogSynapseProject, Log, TEXT("Shot: no hit"));
	}

	if (AActor* HitActor = ShotHit.GetActor())
	{
		// 거리 기준은 카메라/적 피벗이 아니라 실제 총구에서 적중 표면까지다.
		const double HitDistance = FVector::Distance(MuzzleLocation, ShotHit.ImpactPoint);
		const float DamageScale = HitDistance > FMath::Max(PistolRange, 1.f) ? 0.5f : 1.f;
		// HitActor가 피해를 받는 객체, GetController()는 가해자의 컨트롤러, this는 피해를 일으킨 캐릭터다.
		// 대상의 OnTakeAnyDamage를 구독한 HealthComponent로 체력 처리와 후속 이벤트가 이어진다.
		UGameplayStatics::ApplyPointDamage(HitActor, WeaponBalance.FireDamage * DamageScale, ShotDirection, ShotHit,
		                                   GetController(), this, UDamageType::StaticClass());
	}
}

void ASynapseProjectCharacter::UpdatePistolMuzzleFlash()
{
	const bool bVisible = bHasGunEquipped && !IsHidden() && IsValid(HealthComponent) &&
	                      HealthComponent->GetCurrentHealth() > 0.f && GetWorld() &&
	                      GetWorld()->GetTimeSeconds() < PistolMuzzleFlashUntil;
	PistolMuzzleBurst->SetVisibility(bVisible);
	PistolMuzzleBurstCross->SetVisibility(bVisible);
	PistolMuzzleLight->SetVisibility(bVisible);
}

// ==================================================
// 재장전 요청·완료·취소
// 몽타주 종료 조건으로 탄약을 채우고 종료·사망·해제에서는 재생과 예약을 취소한다.
// ==================================================
// 재장전은 몽타주가 정상 종료된 경우에만 탄약을 채운다.
// 기능: R 입력·탄약 없는 발사·Tick의 자동 예약이 호출한다. 조준을 잠시 풀되 우클릭 유지 상태를 따로 보존한다.
void ASynapseProjectCharacter::ReloadPistol()
{
	if (bIsReloading || bIsEquipping || !bHasGunEquipped || PistolAmmo >= WeaponBalance.MagazineCapacity ||
	    !IsValid(HealthComponent) || HealthComponent->GetCurrentHealth() <= 0.f || !ReloadPistolMontage ||
	    !GetMesh()->GetAnimInstance())
		return;
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	const bool bRestoreAim = bFocusHeld;
	StopFocus();
	bFocusHeld = bRestoreAim;
	bIsReloading = true;
	bAutoReloadPending = false;
	if (Anim->Montage_Play(ReloadPistolMontage) <= 0.f)
	{
		bIsReloading = false;
		if (bFocusHeld)
			StartFocus();
		return;
	}
	// 지역 델리게이트를 특정 몽타주의 종료 콜백으로 전달한다. bInterrupted를 받아 정상 종료와 중단을 구분한다.
	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &ASynapseProjectCharacter::HandleReloadMontageEnded);
	Anim->Montage_SetEndDelegate(EndDelegate, ReloadPistolMontage);
}

// 기능: 재장전 몽타주 종료가 호출한다. 다른 몽타주/이미 취소한 재장전을 무시하고 정상 종료 때만 탄약을 채운다.
void ASynapseProjectCharacter::HandleReloadMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != ReloadPistolMontage || !bIsReloading)
		return;
	bIsReloading = false;
	if (!bInterrupted && bHasGunEquipped && HealthComponent->GetCurrentHealth() > 0.f)
		PistolAmmo = WeaponBalance.MagazineCapacity;
	if (bFocusHeld && bHasGunEquipped && HealthComponent->GetCurrentHealth() > 0.f)
		StartFocus();
}

// 기능: 사망·EndPlay·총 해제에서 호출한다. 종료 콜백이 탄약을 채우지 않도록 상태를 먼저 해제하고 몽타주를 멈춘다.
void ASynapseProjectCharacter::CancelReload()
{
	bAutoReloadPending = false;
	bIsReloading = false;
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		if (ReloadPistolMontage)
			Anim->Montage_Stop(0.1f, ReloadPistolMontage);
}

// ==================================================
// 총 장착과 해제
// 대기 메시·몽타주·notify·종료 콜백을 연결하여 손의 총 표시를 확정한다.
// ==================================================
// 기능: EquipGun의 내부 단계다. 기존 메시의 AnimInstance에 장착 몽타주 재생을 요청하고 성공 여부만 반환한다.
bool ASynapseProjectCharacter::PlayEquipAnimation()
{
	if (!IsValid(EquipPistolMontage) || !IsValid(GetMesh()))
	{
		return false;
	}

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (!IsValid(AnimInstance))
	{
		return false;
	}

	const float MontageLength = AnimInstance->Montage_Play(EquipPistolMontage);

	return MontageLength > 0.0f;
}

// 기능: 장착 확정: 대기 중인 총 메시를 손의 컴포넌트에 반영하고 장착 완료 상태로 바꾼다.
void ASynapseProjectCharacter::CompleteGunEquip()
{
	if (!IsValid(PendingGunMesh) || !IsValid(EquippedGunMesh))
	{
		PendingGunMesh = nullptr;
		bIsEquipping = false;
		return;
	}

	// Get()은 TObjectPtr이 가리키는 원시 UObject 포인터를 꺼낸다. 에셋을 복제하거나 소유권을 넘기지 않는다.
	EquippedGunMesh->SetStaticMesh(PendingGunMesh.Get());
	EquippedGunMesh->SetVisibility(true);
	EquippedGunMesh->SetHiddenInGame(false);

	bHasGunEquipped = true;
	bIsEquipping = false;
	PendingGunMesh = nullptr;
}

// 기능: 몽타주 알림: 장착 중 AttachWeapon 이름의 알림이 오면 실제 총 부착을 확정한다. 모든 알림에 반응하지 않도록
// 이름을 검사한다.
void ASynapseProjectCharacter::HandleMontageNotifyBegin(FName NotifyName,
                                                        const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	static const FName AttachWeaponNotifyName(TEXT("AttachWeapon"));

	if (NotifyName != AttachWeaponNotifyName || !bIsEquipping)
	{
		return;
	}

	CompleteGunEquip();
}

// 기능: 장착 모션 종료: 알림 전에 중단돼도 총을 잃지 않게 장착을 마무리한다. 살아 있는 경우에만 지상 이동을 복원한다.
void ASynapseProjectCharacter::HandleEquipMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != EquipPistolMontage)
	{
		return;
	}

	// 몽타주가 AttachWeapon 전에 중단되어도 총을 잃지 않게 한다.
	if (bIsEquipping && IsValid(PendingGunMesh))
	{
		CompleteGunEquip();
	}

	// 사망 상태에서는 이동을 다시 활성화하지 않는다.
	if (!IsValid(HealthComponent) || HealthComponent->GetCurrentHealth() <= 0.0f)
	{
		return;
	}

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->SetMovementMode(MOVE_Walking);
	}
}

// 기능: 총 획득 요청: 중복 장착을 막고 대기 메시를 저장한다. 장착 모션이 있으면 이동을 잠시 멈추고, 없으면 즉시 장착을
// 완료한다.
bool ASynapseProjectCharacter::EquipGun(UStaticMesh* GunMesh)
{
	if (!IsValid(GunMesh) || !IsValid(EquippedGunMesh) || bHasGunEquipped || bIsEquipping)
	{
		return false;
	}

	// GunMesh는 월드 아이템의 메시 에셋이다. 아이템 액터가 사라져도 장착할 에셋은 UPROPERTY 멤버로 참조한다.
	PendingGunMesh = GunMesh;
	bIsEquipping = true;

	if (PlayEquipAnimation())
	{
		if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
		{
			MovementComponent->StopMovementImmediately();
			MovementComponent->DisableMovement();
		}
	}
	else
	{
		CompleteGunEquip();
	}

	return true;
}

// 기능: 총 해제: 조준을 끝내고 장착 표시와 손의 메시를 비운다.
void ASynapseProjectCharacter::UnequipGun()
{
	CancelReload();
	StopFocus();
	bHasGunEquipped = false;
	UpdatePistolMuzzleFlash();
	if (IsValid(EquippedGunMesh))
	{
		EquippedGunMesh->SetHiddenInGame(true);
		EquippedGunMesh->SetStaticMesh(nullptr);
	}
}