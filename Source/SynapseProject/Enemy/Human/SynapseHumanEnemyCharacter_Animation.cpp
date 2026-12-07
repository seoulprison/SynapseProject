// 파일 역할: 애니메이션에서 사용할 소총/탄창/왼손 위치와 조준 각도를 계산한다.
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

// 기능: 재장전 경과시간을 애니메이션에서 사용할 0~1 진행도로 변환한다.
float ASynapseHumanEnemyCharacter::GetRifleReloadProgress() const
{
	return bRifleReloading && GetWorld()
	           ? FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds() - RifleReloadStartedAt) /
	                                             FMath::Max(1.0f, RifleReloadDuration)),
	                          0.0f, 1.0f)
	           : 0.0f;
}

// 기능: 재장전 단계에 따라 탄창 인출·대기·새 탄창 삽입 위치를 계산한다.
FVector ASynapseHumanEnemyCharacter::GetRifleMagazineOffset() const
{
	if (!bRifleReloading)
		return FVector::ZeroVector;
	const float P = GetRifleReloadProgress();
	const FVector Withdrawn(-8, 5, -22);
	if (P < 0.16f || P >= 0.74f)
		return FVector::ZeroVector;
	if (P < 0.39f)
		return Withdrawn * FMath::SmoothStep(0.16f, 0.39f, P);
	if (P < 0.52f)
		return Withdrawn;
	const FVector Drawn(-14.5f, 11.65f, -26.5f);
	return Drawn * (1 - FMath::SmoothStep(0.52f, 0.74f, P));
}

// 기능: 왼손이 손잡이·탄창·탄창 주머니·장전 손잡이를 거치는 위치를 계산한다.
FVector ASynapseHumanEnemyCharacter::GetRifleReloadHandLocation() const
{
	const FVector Grip(0, -15.2f, 12);
	const FVector Magazine(-1.5f, 0.35f, 8.5f);
	const FVector Pouch(-16, 12, -18);
	const FVector Charge(3.0f, 12, 21);
	const float P = GetRifleReloadProgress();
	if (P < 0.16f)
		return FMath::Lerp(Grip, Magazine, FMath::SmoothStep(0.0f, 0.16f, P));
	if (P < 0.39f)
		return Magazine + GetRifleMagazineOffset();
	if (P < 0.52f)
		return FMath::Lerp(Magazine + FVector(-8, 5, -22), Pouch, FMath::SmoothStep(0.39f, 0.46f, P));
	if (P < 0.74f)
		return Magazine + GetRifleMagazineOffset();
	if (P < 0.84f)
		return FMath::Lerp(Magazine, Charge, FMath::SmoothStep(0.74f, 0.84f, P));
	if (P < 0.91f)
		return Charge + FVector(0, 4 * FMath::Sin((P - 0.84f) / 0.07f * PI), 0);
	return FMath::Lerp(Charge, Grip, FMath::SmoothStep(0.91f, 1.0f, P));
}

// 기능: 현재 보간된 소총 내림 각도를 애니메이션에 전달한다.
float ASynapseHumanEnemyCharacter::GetRifleLoweringAngle() const
{
	return RifleLowering;
}

// 기능: 재장전 진행도에 맞춰 왼손 손목 방향을 부드럽게 계산한다.
FRotator ASynapseHumanEnemyCharacter::GetRifleLeftWristRotation() const
{
	const float P = GetRifleReloadProgress();
	// 손목을 비틀지 않고 앞 손잡이→탄창→장전 손잡이 방향으로 부드럽게 전환한다.
	const float MagazineWeight =
	    bRifleReloading ? FMath::SmoothStep(0.0f, 0.16f, P) * (1 - FMath::SmoothStep(0.74f, 0.84f, P)) : 0;
	return FMath::Lerp(RifleLeftGripRotation, FRotator(0, 0, 15), MagazineWeight);
}

// 기능: 실제로 관측 중인 대상의 높이에서 조준 상하 각도를 계산한다.
float ASynapseHumanEnemyCharacter::GetRifleAimPitch() const
{
	// AI의 SetFocalPoint는 control pitch를 0으로 만들 수 있다. 실제로 보이는 대상의
	// 사격 지점으로 높이를 계산하여 계단/높낮이에서도 총구가 대상을 따라가게 한다.
	const auto* AI = Cast<ASynapseHumanEnemyAIController>(GetController());
	const AActor* Target = AI ? AI->GetObservedTarget() : nullptr;
	if (!bRifleAiming || !AI || !AI->HasVisualContact() || !IsValid(Target))
		return 0.0f;
	FVector Aim = Target->GetActorLocation();
	if (const auto* Character = Cast<ACharacter>(Target))
		Aim.Z += Character->BaseEyeHeight * 0.35f;
	return FMath::Clamp((Aim - GetPawnViewLocation()).Rotation().Pitch, -50.0f, 50.0f);
}

// 기능: 소총 왼손 소켓 또는 재장전 손 위치를 오른손 기준 좌표로 변환한다.
FVector ASynapseHumanEnemyCharacter::GetLeftGripInHandSpace() const
{
	if (!RifleMesh->DoesSocketExist(RifleLeftGripSocketName))
		return FVector(25, 0, 0);
	const FTransform Grip = RifleMesh->GetSocketTransform(RifleLeftGripSocketName, RTS_Component);
	return RifleMesh->GetRelativeTransform().TransformPosition(bRifleReloading ? GetRifleReloadHandLocation()
	                                                                           : Grip.GetLocation());
}