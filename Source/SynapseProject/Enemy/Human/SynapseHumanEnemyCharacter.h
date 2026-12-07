// 파일 역할: 인간 적의 소총/탄약/재장전·피격/사망·음성과 애니메이션 전달 상태를 선언한다.
// 인간형 적의 몸. 공통 체력/피격/사망에 순찰 경로와 소총 실행/애니메이션을 더한다.
#pragma once

#include "CoreMinimal.h"
#include "Enemy/Common/Character/SynapseEnemyCharacter.h"
#include "SynapseHumanEnemyCharacter.generated.h"

// 헤더에서는 이 클래스가 존재한다는 것만 알려준다.
// 실제 기능을 사용하는 cpp에서 WidgetComponent.h를 포함한다.
class UWidgetComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class USoundBase;
class UNiagaraSystem;
class UAudioComponent;
class USoundAttenuation;

UCLASS()
class SYNAPSEPROJECT_API ASynapseHumanEnemyCharacter : public ASynapseEnemyCharacter
{
	GENERATED_BODY()

public:
	ASynapseHumanEnemyCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
	                         AActor* DamageCauser) override;

	// 실제 체력이 감소한 명중에만 혈흔을 표시한다. 위치는 총알의 HitResult를 사용한다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Hit Effects")
	TObjectPtr<UNiagaraSystem> BloodHitEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Hit Effects", meta = (ClampMin = "0.05"))
	float BloodHitScale = 0.45f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Hit Effects", meta = (ClampMin = "0.0", Units = "s"))
	float BloodHitMinimumInterval = 0.05f;

	// 에디터에서 실제 생성 횟수를 확인할 수 있다. 피해 계산에는 사용하지 않는다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|Hit Effects")
	int32 BloodHitEffectsSpawned = 0;

	// Each guard Blueprint can have its own voice set. Empty sets stay silent.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|Voice")
	TArray<TObjectPtr<USoundBase>> HurtVoices;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|Voice")
	TArray<TObjectPtr<USoundBase>> DeathVoices;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|Voice")
	TObjectPtr<USoundAttenuation> VoiceAttenuation;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|Voice", meta = (ClampMin = "0.0"))
	float VoiceVolume = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|Voice", meta = (ClampMin = "0.0", Units = "s"))
	float HurtVoiceMinimumInterval = 0.65f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Human Enemy|Voice")
	TObjectPtr<UAudioComponent> DamageVoiceComponent;
	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|Voice")
	int32 HurtVoicesPlayed = 0;
	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|Voice")
	int32 DeathVoicesPlayed = 0;

	void SetRifleAiming(bool bAiming);
	bool TryFireRifle(AActor* Target);
	bool IsRifleBusy() const;
	// AI가 재장전을 요청해도 생존·탄약·진행 중 동작 검사는 몸 쪽에서 다시 수행한다.
	bool RequestRifleReload();
	UFUNCTION(BlueprintPure, Category = "Human Enemy|Rifle")
	bool IsRifleStaggered() const;
	float GetRifleHitReaction() const { return RifleHitReaction; }
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "0.0", Units = "s"))
	float RifleHitStaggerDuration = 0.32f;
	// 연속 피격이 매번 경직을 연장하면 적이 영원히 행동하지 못한다. 재사용 간격을 둔다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "0.1", Units = "s"))
	float RifleHitStaggerCooldown = 0.85f;
	float GetRifleRecoil() const { return RifleRecoil; }
	float GetRifleAimPitch() const;
	FVector GetLeftGripInHandSpace() const;
	FRotator GetRifleLeftWristRotation() const;
	float GetRifleLoweringAngle() const;
	UFUNCTION(BlueprintPure, Category = "Human Enemy|Rifle")
	float GetRifleReloadProgress() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Human Enemy|Rifle")
	TObjectPtr<UStaticMeshComponent> RifleMagazineMesh;
	UPROPERTY(EditAnywhere, Category = "Human Enemy|Rifle")
	TObjectPtr<UStaticMesh> RifleMagazineAsset;
	UPROPERTY(EditAnywhere, Category = "Human Enemy|Rifle|Animation")
	FRotator RifleLeftGripRotation = FRotator(0, 0, 70);
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle|Animation", meta = (ClampMin = "1.0"))
	float RifleReloadDuration = 3.1f;
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle")
	TObjectPtr<USoundBase> RifleMagOutSound;
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle")
	TObjectPtr<USoundBase> RifleMagDrawSound;
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle")
	TObjectPtr<USoundBase> RifleChargeSound;
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle")
	TObjectPtr<USoundBase> RifleEquipSound;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Human Enemy|Rifle")
	TObjectPtr<UStaticMeshComponent> RifleMesh;

	UPROPERTY(EditAnywhere, Category = "Human Enemy|Rifle")
	TObjectPtr<UStaticMesh> RifleAsset;

	UPROPERTY(EditAnywhere, Category = "Human Enemy|Rifle")
	FTransform RifleAttachmentTransform;

	// 메시별로 이름이 다른 뼈대/소켓을 레벨 인스턴스에서 지정한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Human Enemy|Rifle|Animation")
	FName RifleWeaponHandBoneName = TEXT("hand_r");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Human Enemy|Rifle|Animation")
	FName RifleAimBoneName = TEXT("spine_03");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Human Enemy|Rifle|Animation")
	FName RifleLeftHandBoneName = TEXT("hand_l");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Human Enemy|Rifle|Animation")
	FName RifleRightHandBoneName = TEXT("hand_r");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Human Enemy|Rifle")
	FName RifleMuzzleSocketName = TEXT("Muzzle");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Human Enemy|Rifle")
	FName RifleLeftGripSocketName = TEXT("LeftGrip");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|Rifle|Animation")
	TArray<TObjectPtr<UAnimSequence>> RifleWalkAnimations;

	UPROPERTY(EditAnywhere, Category = "Human Enemy|Rifle|Animation")
	TObjectPtr<UAnimSequence> RifleEquipAnimation;

	UPROPERTY(EditAnywhere, Category = "Human Enemy|Rifle|Animation")
	TObjectPtr<UAnimSequence> RifleReloadAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle")
	TObjectPtr<USoundBase> RifleShotSound;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle")
	TObjectPtr<USoundBase> RifleReloadSound;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "0.0"))
	float RifleDamage = 8.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "0.05"))
	float RifleShotInterval = 0.22f;
	// 완벽한 명중 대신 작은 탄 퍼짐을 준다. 조준 방향 검사 뒤 실제 탄환에만 적용한다.
	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle",
	          meta = (ClampMin = "0.0", ClampMax = "10.0", Units = "deg"))
	float RifleSpreadDegrees = 0.9f;

	UPROPERTY(EditDefaultsOnly, Category = "Human Enemy|Rifle", meta = (ClampMin = "1"))
	int32 RifleMagazineSize = 24;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|Rifle")
	int32 RifleAmmo = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|Rifle")
	bool bRifleAiming = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|Rifle")
	bool bRifleReloading = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Human Enemy|Rifle")
	int32 RifleShotsFired = 0;

	// 월드 좌표 순서대로 순찰한다. 비어 있으면 시작 위치 주변의 이동 가능한 지점을 고른다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|Patrol")
	TArray<FVector> PatrolLocations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|Patrol",
	          meta = (ClampMin = "100.0", Units = "cm"))
	float PatrolRadius = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Human Enemy|Patrol", meta = (ClampMin = "0.0", Units = "s"))
	float PatrolWaitTime = 1.5f;

	UFUNCTION(BlueprintPure, Category = "Human Enemy")
	bool IsHumanDead() const { return bIsDead; }

protected:
	// 적에게 붙어 있는 UI 표시 컴포넌트.
	// 컴포넌트 자체는 C++에서 생성하고,
	// 표시할 위젯 클래스는 적 Blueprint에서 지정한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Human Enemy|UI")
	TObjectPtr<UWidgetComponent> AlertWidget;

private:
	void PlayDamageVoice(bool bDeath);
	double NextHurtVoiceAt = 0.0;
	int32 LastHurtVoiceIndex = INDEX_NONE;
	bool bDeathVoicePlayed = false;
	double NextBloodHitAt = 0.0;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> MuzzleFlash;
	double RifleBusyUntil = 0.0;
	double NextRifleShotAt = 0.0;
	double FlashUntil = 0.0;
	int32 BurstShots = 0;
	float RifleRecoil = 0.0f;
	float RifleHitReaction = 0.0f;
	double RifleStaggerUntil = 0.0;
	double NextRifleStaggerAt = 0.0;
	UFUNCTION()
	void HandleRifleHealthChanged(float PreviousHealth, float CurrentHealth, float MaxHealth);
	UFUNCTION()
	void HandleRifleDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy,
	                       AActor* DamageCauser);
	UFUNCTION()
	void HandleRifleDeath();
	void BeginRifleRagdoll();
	double RifleEquipStartedAt = 0.0;
	double RifleReloadStartedAt = 0.0;
	float RifleLowering = 0.0f;
	uint8 RifleReloadSoundMask = 0;
	FVector GetRifleReloadHandLocation() const;
	FVector GetRifleMagazineOffset() const;
	void StartRifleReload();
	float PlayRifleAction(UAnimSequence* Animation);
};