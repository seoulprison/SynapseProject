// 파일 역할: 플레이어의 공통 이동·카메라·조준·사격·총 장착·체력·상호작용을 연결한다. 한소라 외형과 표정은 파생
// 클래스에서 확장한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Data/SynapseWeaponBalanceRow.h"
#include "SynapseProjectCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class USynapseHealthComponent;
class USynapseMovementNoiseComponent;
class USynapseInteractionComponent;
class USphereComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UPointLightComponent;
class UAnimMontage;
class UUserWidget;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/** 플레이어가 조종하는 기본 3인칭 캐릭터. 캐릭터 주위를 회전하는 카메라를 제공한다. */
// ACharacter의 이동·충돌·메시를 상속한다. abstract이므로 실제 플레이어는 한소라 등의 파생 클래스를 사용한다.
// Camera/Combat/Data/Input cpp는 새 클래스가 아니라 아래 클래스의 멤버 구현을 나눠 담은 파일이다.
UCLASS(abstract)
class ASynapseProjectCharacter : public ACharacter
{
	GENERATED_BODY()
	// Unreal Header Tool이 만든 리플렉션 코드 연결 지점. friend는 자동 검사가 비공개 상태를 확인하도록 허용한다.
	friend class FSynapsePistolReloadTest;
	friend class FSynapsePlayerGunshotTest;
	friend class FSynapseWeaponBalanceTest;
	friend class FSynapsePistolDistanceTest;
	friend class FSynapsePistolTravelTest;

	// ── 생성자가 만드는 기본 컴포넌트 ──
	// 아래 원시 포인터와 TObjectPtr 모두 UPROPERTY로 등록되어 UObject 참조가 추적된다.
	// 컴포넌트는 캐릭터의 기본 하위 객체이며, getter로 받은 외부 호출자가 delete하는 대상이 아니다.
	/** 캐릭터 뒤에 카메라를 배치하는 스프링 암. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** 추적 카메라. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USynapseHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USynapseMovementNoiseComponent> MovementNoiseComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USynapseInteractionComponent> InteractionComponent;

	// 주변 아이템을 감지하는 구체. 몸의 충돌 캡슐과 별도로 범위를 조절한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> InteractionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> EquippedGunMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Effects", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> PistolMuzzleBurst;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Effects", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> PistolMuzzleBurstCross;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Effects", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPointLightComponent> PistolMuzzleLight;
	double PistolMuzzleFlashUntil = 0.0;
	void UpdatePistolMuzzleFlash();

	// ── 총의 표시와 장착 몽타주 ──
	// FTransform은 위치·회전·크기를 담는 값 타입이다. 메시 컴포넌트에 이 값을 전달한다.
	// 평소 총을 들고 있을 때: 오른손 기준 위치. 회전. 크기
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Weapon Transform",
		meta = (AllowPrivateAccess = "true"))
	FTransform CarryGunTransform =
		FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(-2.0f, 4.0f, -1.0f), FVector::OneVector);

	// 조준할 때: 오른손 기준 위치. 회전. 크기
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Weapon Transform",
		meta = (AllowPrivateAccess = "true"))
	FTransform AimGunTransform =
		FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(-2.0f, 4.0f, -1.0f), FVector::OneVector);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> EquipPistolMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> AimPistolMontage;

	UPROPERTY(Transient)
	// 획득 아이템의 에셋을 장착 notify까지 보관한다. Transient는 저장 대상에서 제외한다.
	TObjectPtr<UStaticMesh> PendingGunMesh = nullptr;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	bool bIsEquipping = false;

protected:
	// ── 입력 에셋과 무기 데이터 ──
	// EditAnywhere/EditDefaultsOnly는 편집 가능 범위, BlueprintReadOnly는 BP 읽기 허용을 지정한다.
	// UPROPERTY 자체가 이 값을 자동으로 입력 처리하거나 네트워크 복제하는 것은 아니다.
	/** 점프 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;

	/** 이동 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;

	/** 시점 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* LookAction;

	/** 마우스 시점 입력 액션. */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MouseLookAction;

	// 총구 기준 기본 피해 거리(cm). 이 거리 밖에서도 명중하며 피해량만 절반으로 줄어든다.
	// 기존 Blueprint에 저장된 값과 호환되도록 PistolRange 이름을 유지한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat",
		meta = (ClampMin = "1.0", Units = "cm", DisplayName = "Pistol Full Damage Distance"))
	float PistolRange = 1000.f;

	// 소리 전달 범위는 피해 사거리와 별개다. 실제로 발사된 총구 위치만 청각 단서로 전달한다.
	// 최종 감지 거리는 적의 HearingRange에도 제한된다. 0이면 청각 이벤트를 보내지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Noise", meta = (ClampMin = "0.0", Units = "cm"))
	float PistolNoiseRange = 2000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.01", Units = "s"))
	float PistolFireInterval = 0.3f;

	// 행 핸들은 테이블 객체와 행 이름의 조합이다. 둘 중 하나라도 지정되면 명시 선택으로 판단한다.
	// Explicit profile takes precedence over the default table. Select both a table and a row.
	// Existing Blueprint range, interval, animations and audio settings keep their values.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Data",
		meta = (RowType = "/Script/SynapseProject.SynapseWeaponBalanceRow"))
	FDataTableRowHandle WeaponBalanceProfile;

	// 소프트 참조는 에셋 경로를 보관한다. 실제 표 객체는 시작 시 LoadSynchronous로 불러온다.
	// Used with the Pistol row when no explicit profile is selected. Clear it to use native defaults.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Data")
	TSoftObjectPtr<UDataTable> DefaultWeaponBalanceTable;

	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat|Data")
	// 검증된 행을 값으로 복사한 실행용 프로필. 매번 표의 행 포인터를 참조하지 않는다.
	FSynapseWeaponBalanceRow WeaponBalance;

	// BeginPlay가 호출한다. 행 전체를 검증한 뒤 시작 탄약까지 설정한다.
	void InitializeWeaponBalance();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Reload")
	TObjectPtr<UAnimMontage> ReloadPistolMontage;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat|Reload")
	int32 PistolAmmo = FSynapseWeaponBalanceRow().MagazineCapacity;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat|Reload")
	bool bIsReloading = false;

	// ── 재장전과 발사 시간 상태 ──
	// 마지막 탄약 소비 시 발사 함수가 예약하고, Tick은 발사 간격 뒤 재장전을 시작한다.
	// 탄약 충전은 정상 몽타주 종료 때만 한다.
	bool bAutoReloadPending = false;
	void CancelReload();
	void HandleReloadMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Audio")
	TObjectPtr<class USoundBase> PistolShotTailSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Audio", meta = (ClampMin = "0.0"))
	float PistolShotVolume = 1.f;

	// 유효한 발사만 기록한다. 첫 발은 즉시 가능하며 조준 해제로 초기화하지 않는다.
	double NextPistolFireTime = 0.0;

	// 총을 장착했는 지 여부, 나중에 장착 해제 기능에서 변경한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	bool bHasGunEquipped = false;

	// 우클릭을 누르고 있는 지 여부
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bFocusHeld = false;

	// 실제로 총을 조준하고 있는 지 여부
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bIsAiming = false;

	// 에디터에서 지정할 조준점 위젯 클래스.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|UI")
	TSubclassOf<UUserWidget> CrosshairWidgetClass;

	// 게임 실행 중 생성한 실제 조준점 위젯.
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CrosshairWidget;

	// 조준 중 이동속도. 단위는 cm/s
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Movement", meta = (ClampMin = "0.0"))
	float AimWalkSpeed = 100.0f;

	// 조준을 시작하기 직전의 이동속도.
	float WalkSpeedBeforeAim = 0.0f;

	// 원래 이동속도를 저장했는지 여부.
	bool bHasSavedWalkSpeed = false;

	// ── 카메라 목표와 보간 상태 ──
	// 입력은 목표값을 바꾸고 Camera.cpp의 Tick이 실제 컴포넌트를 부드럽게 갱신한다.
	// 맨손으로 주변을 확대해서 볼 때의 시야각
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Focus", meta = (ClampMin = "5.0", ClampMax = "170.0"))
	float FocusFOV = 65.0f;

	// 총을 조준할 때의 시야각
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Focus", meta = (ClampMin = "5.0", ClampMax = "170.0"))
	float AimFOV = 55.0f;

	// 조준할 때 카메라와 캐릭터 사이의 거리
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Aim", meta = (ClampMin = "50.0"))
	float AimArmLength = 180.0f;

	// 오른쪽 어깨 방향으로 이동할 카메라 위치
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Aim")
	FVector AimSocketOffset = FVector(0.0f, 70.0f, 35.0f);

	// 게임을 시작했을 때의 기본 카메라 거리
	float DefaultCameraArmLength = 300.0f;

	// 게임을 시작했을 때의 기본 카메라 위치
	FVector DefaultCameraSocketOffset = FVector::ZeroVector;

	// 카메라가 이동해야 할 목표 거리
	float TargetCameraArmLength = 300.0f;

	// 카메라가 이동해야 할 목표 위치
	FVector TargetCameraSocketOffset = FVector::ZeroVector;

	// 확대 전 시야각을 보관한다.
	float DefaultFOV = 90.0f;

	// 카메라가 도달해야 할 시야각
	float TargetFOV = 90.0f;

	// 확대 또는 복귀가 진행 중인지 여부
	bool bIsFocusTransitioning = false;

	// 카메라가 목표 시야각으로 바뀌는 속도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Focus", meta = (ClampMin = "0.1"))
	float FocusInterpSpeed = 10.0f;

	// 조준 시작: 생존·총 장착·획득 연출 상태를 확인한다. 조준점과 총 위치·카메라 목표를 설정하고 이동 속도를 저장한 뒤
	// 조준 속도로 전환한다.
	void StartFocus();
	// 조준 해제: 조준점을 숨기고 총 위치·카메라 목표·몸 회전 방식을 복원한다. 저장된 이동 속도가 있을 때만 되돌린다.
	void StopFocus();

	// 좌클릭했을 때 발사를 처리할 함수.
	// 사격: 카메라 선 검사로 조준점을 정한 뒤 총구에서 그 지점까지 다시 검사한다. 총구 앞 장애물을 반영하고 실제 적중
	// 액터에 점 피해를 전달한다.
	void Fire();

	// 장착 모션: 메시·애니메이션 인스턴스·몽타주가 유효하면 재생을 요청한다. 재생 길이가 양수일 때 성공으로 판단한다.
	bool PlayEquipAnimation();
	// 장착 확정: 대기 중인 총 메시를 손의 컴포넌트에 반영하고 장착 완료 상태로 바꾼다.
	void CompleteGunEquip();

	UFUNCTION()
	// 몽타주 알림: 장착 중 AttachWeapon 이름의 알림이 오면 실제 총 부착을 확정한다. 모든 알림에 반응하지 않도록 이름을
	// 검사한다.
	void HandleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);

	UFUNCTION()
	// 장착 모션 종료: 알림 전에 중단돼도 총을 잃지 않게 장착을 마무리한다. 살아 있는 경우에만 지상 이동을 복원한다.
	void HandleEquipMontageEnded(UAnimMontage* Montage, bool bInterrupted);

public:
	// ── 외부 요청과 읽기 전용 조회 ──
	// BlueprintCallable은 BP 호출을 허용한다. 실제 BP 그래프 호출은 이 헤더만으로 확인할 수 없다.
	// BlueprintPure/const getter는 상태를 읽으며, 반환 포인터는 기존 컴포넌트에 대한 빌린 참조다.
	UFUNCTION(BlueprintCallable, Category = "Combat")
	// 총 획득 요청: 중복 장착을 막고 대기 메시를 저장한다. 장착 모션이 있으면 이동을 잠시 멈추고, 없으면 즉시 장착을
	// 완료한다.
	bool EquipGun(UStaticMesh* GunMesh);

	UFUNCTION(BlueprintCallable, Category = "Combat|Reload")
	void ReloadPistol();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	// 총 해제: 조준을 끝내고 장착 표시와 손의 메시를 비운다.
	void UnequipGun();

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool HasGunEquipped() const { return bHasGunEquipped; }

	UFUNCTION(BlueprintPure, Category = "Combat|Reload")
	int32 GetPistolAmmo() const { return PistolAmmo; }

	UFUNCTION(BlueprintPure, Category = "Combat|Reload")
	int32 GetPistolMagazineCapacity() const { return WeaponBalance.MagazineCapacity; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsAiming() const { return bIsAiming; }

	/** 생성자. */
	ASynapseProjectCharacter();

	// 카메라 전환: 조준 전환 중에만 시야각·거리·오프셋을 보간한다. 목표 오차 안에 도달하면 정확한 목표값으로 맞추고
	// 갱신을 멈춘다.
	virtual void Tick(float DeltaSeconds) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

protected:
	// ── 엔진 진입점과 체력 이벤트 수신 ──
	// override는 부모의 virtual 함수를 재정의한다. Super는 이 클래스의 부모 구현을 가리킨다.
	/** 입력 액션과 처리 함수의 연결을 초기화한다. */
	// 입력 연결: 피해 시험·상호작용·조준·사격을 연결한다. 외부 이동 입력을 쓰면 기본 이동 연결은 생략하여 중복 조작을
	// 피한다.
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual bool UsesExternalLocomotionInput() const { return false; }

	// 시작: 평소 총 위치와 카메라 기준값을 저장하고 장착 몽타주 알림·종료 및 사망 이벤트를 구독한다.
	virtual void BeginPlay() override;
	// 종료: 사망·몽타주 이벤트 연결을 해제하고 생성한 조준점 위젯을 제거한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	void StorePistolForTravel();
	void RestorePistolAfterTravel();

	UFUNCTION()
	// 사망: 조준과 점프를 끝내고 이동을 정지·비활성화한다. 현재 이 함수에는 재시작 화면 처리가 없다.
	void HandleDeath();

	// 시험 입력: 자기 자신에게 25 피해를 전달하고 실제 체력 감소량을 로그로 확인한다.
	void TestApplyDamage();

	// 상호작용 입력: 살아 있고 컴포넌트가 있을 때 탐색·실행을 요청한다. 대상이 없으면 실패 로그를 남긴다.
	void HandleInteract();

protected:
	/** 이동 입력 시 호출된다. */
	// 이동 액션의 2차원 값을 읽어 오른쪽·앞쪽 입력 처리 함수로 전달한다.
	void Move(const FInputActionValue& Value);

	/** 시점 입력 시 호출된다. */
	// 시점 액션의 2차원 값을 읽어 좌우·상하 회전 처리 함수로 전달한다.
	void Look(const FInputActionValue& Value);

public:
	/** 조작 장치나 UI에서 전달한 이동 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	// 카메라를 제어하는 회전에서 수평 방향만 추출해 앞·오른쪽 이동 입력으로 변환한다.
	virtual void DoMove(float Right, float Forward);

	/** 조작 장치나 UI에서 전달한 시점 입력을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	// 컨트롤러가 있을 때 좌우·상하 회전 입력을 더한다.
	virtual void DoLook(float Yaw, float Pitch);

	/** 조작 장치나 UI에서 전달한 점프 누름을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	// 캐릭터의 기본 점프 요청을 시작한다.
	virtual void DoJumpStart();

	/** 조작 장치나 UI에서 전달한 점프 누름을 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	// 점프 입력 유지를 종료한다.
	virtual void DoJumpEnd();

public:
	/** 카메라 스프링 암 하위 객체를 반환한다. */
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** 추적 카메라 하위 객체를 반환한다. */
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	USphereComponent* GetInteractionSphere() const { return InteractionSphere; }
};