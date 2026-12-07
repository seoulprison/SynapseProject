// 파일 역할: 같은 ASynapseDemogorgonBoss의 지면 표현과 가시/데칼 재사용 구현. 별도 풀 관리 클래스는 없다.
// 학습 안내: 같은 ASynapseDemogorgonBoss의 지면 표현과 가시/데칼 재사용 구현. 별도 풀 관리 클래스는 없다.
// 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제).
// Responsibility: Effects. Existing boss class and method signatures are preserved.
// 학습 순서: Tick → SetState → BeginCharge → TickCharge → TryChargeHit → Landed.
// 기본 흐름: 대기 → 추적 → 준비 → 도약 → 회복 → 추적. 가까운 대상은 근접 공격으로 분기한다.
// 전투 상태와 물리 이동 모드는 별개다. 명중 후 Recovering 상태여도 Falling 이동 모드로 착지까지 내려온다.
// 헤더(.h)는 사용할 변수·함수의 선언, 이 파일(.cpp)은 그 함수가 실제로 하는 일을 담는다.
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"

#include "AIController.h"
#include "Audio/AudioManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Enemy/Demogorgon/Portal/SynapseBurrowPortal.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Components/DecalComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/StateTreeComponent.h"
#include "StateTree.h"

// ==================================================
// 지면 표현과 가시·데칼 획득
// 피해와 별도로 지면 효과를 표시하고 풀의 기존 객체를 재사용한다.
// ==================================================
// 개별 분출 위치에 원형 경고 데칼을 표시한다.
// 분출/가시 경고가 호출한다. 반경과 수명을 계산해 같은 보스의 데칼 풀 함수로 표시를 요청한다.
void ASynapseDemogorgonBoss::ShowGroundBurstDecalAt(const FVector& BurstLocation, float LifeSpan)
{
	if (!IsValid(GroundBurstMaterial) || !GetWorld())
	{
		return;
	}

	const float Radius = FMath::Max(GroundBurstRadius, 1.f);

	ShowPooledDecal(GetWorld(), GroundBurstMaterial, FVector(100.f, Radius, Radius), BurstLocation,
	                FRotator(-90.f, 0.f, 0.f), FMath::Max(LifeSpan, 0.1f));
}

// 호출: 강타 타격 시점. 지면을 찾아 데칼 풀을 표시하고 강타 효과음을 해당 위치에서 재생한다.
void ASynapseDemogorgonBoss::ShowGroundSlamDecal()
{
	if (!IsValid(GroundSlamMaterial) || !GetWorld())
	{
		return;
	}

	const FVector Center = GetActorLocation();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GroundSlamDecal), false, this);

	FHitResult GroundHit;

	if (!GetWorld()->LineTraceSingleByChannel(GroundHit, Center + FVector(0.f, 0.f, 300.f),
	                                          Center - FVector(0.f, 0.f, 1000.f), ECC_Visibility, Params))
	{
		return;
	}

	// DecalSize는 중심에서 가장자리까지의 크기이므로 피해 반경을 Y와 Z에 그대로 넣는다.
	const float Radius = FMath::Max(GroundSlamRadius, 1.f);

	ShowPooledDecal(GetWorld(), GroundSlamMaterial, FVector(100.f, Radius, Radius),
	                GroundHit.ImpactPoint + GroundHit.ImpactNormal * 2.f, FRotator(-90.f, 0.f, 0.f), 1.5f);
	// 99번은 강타 이펙트 중심에 남고, 보스가 이동해도 따라가지 않는다.
	if (GroundSlamEffectSound)
	{
		UGameplayStatics::SpawnSoundAtLocation(
		    this, GroundSlamEffectSound, GroundHit.ImpactPoint + GroundHit.ImpactNormal * 2.f, FRotator::ZeroRotator,
		    FMath::Max(GroundSlamEffectVolume, 0.f), 1.f, 0.f, GroundSlamAttenuation);
	}
}

// 호출: 균열 타격 시점. 전방 중앙 지면과 크기/방향을 계산해 기존 데칼 슬롯을 사용한다.
void ASynapseDemogorgonBoss::ShowGroundCrackDecal()
{
	if (!IsValid(GroundCrackMaterial) || !GetWorld())
	{
		return;
	}

	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		return;
	}

	const FVector CrackCenter = GetActorLocation() + Forward * (FMath::Max(GroundCrackLength, 1.f) * 0.5f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GroundCrackDecal), false, this);
	FHitResult GroundHit;
	if (!GetWorld()->LineTraceSingleByChannel(GroundHit, CrackCenter + FVector(0.f, 0.f, 300.f),
	                                          CrackCenter - FVector(0.f, 0.f, 1000.f), ECC_Visibility, Params))
	{
		return;
	}

	const FVector DecalSize(100.f, FMath::Max(GroundCrackWidth, 1.f), FMath::Max(GroundCrackLength, 1.f));
	const FRotator DecalRotation(-90.f, GetActorRotation().Yaw, 0.f);
	ShowPooledDecal(GetWorld(), GroundCrackMaterial, DecalSize, GroundHit.ImpactPoint + GroundHit.ImpactNormal * 2.f,
	                DecalRotation, 3.0f);
}

// 호출: 균열 타격 지면을 찾았을 때. Niagara의 AutoRelease 옵션은 엔진 풀 사용이며 보스의 세 시각 풀과 구분한다.
void ASynapseDemogorgonBoss::ShowGroundCrackDust(const FVector& ImpactLocation, const FRotator& FacingRotation)
{
	if (!IsValid(GroundCrackDustEffect) || !GetWorld())
	{
		return;
	}

	UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), GroundCrackDustEffect, ImpactLocation, FacingRotation,
	                                               FVector::OneVector, true, true, ENCPoolMethod::AutoRelease);
}

// 호출: BeginPlay 사전 준비·시각 가시 생성. 숨겨진 풀 액터 재사용 → 없으면 월드에 생성하고 reflected 배열에 보관.
AStaticMeshActor* ASynapseDemogorgonBoss::AcquireSpike()
{
	for (AStaticMeshActor* Spike : SpikePool)
		if (IsValid(Spike) && Spike->IsHidden())
			return Spike;
	if (!GetWorld() || !IsValid(GroundBurstSpikeMesh))
		return nullptr;
	auto* Spike = GetWorld()->SpawnActor<AStaticMeshActor>();
	// 새 월드 Actor를 생성하는 지점이다. 반환 raw 포인터는 주소이며 아래 반영 배열에 강한 참조로 보관한다.
	if (Spike)
	{
		Spike->SetMobility(EComponentMobility::Movable);
		Spike->SetActorTickEnabled(false);
		auto* SpikeMeshComponent = Spike->GetStaticMeshComponent();
		SpikeMeshComponent->SetStaticMesh(GroundBurstSpikeMesh);
		SpikeMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SpikeMeshComponent->SetCanEverAffectNavigation(false);
		if (GroundBurstSpikeMaterial)
			SpikeMeshComponent->SetMaterial(0, GroundBurstSpikeMaterial);
		SpikePool.Add(Spike);
	}
	return Spike;
}

// 호출: 지면 경고/타격 표현. 만료 값이 0인 슬롯을 찾고 부족하면 소유 액터 아래 컴포넌트를 추가한다.
// Context 인자는 현재 본문에서 사용하지 않는다. 데칼 만료는 Actor Tick의 시간 값 비교로 처리한다.
void ASynapseDemogorgonBoss::ShowPooledDecal(UObject* Context, UMaterialInterface* Material, FVector Size,
                                             FVector Location, FRotator Rotation, float LifeSpan)
{
	if (!GetWorld() || !IsValid(Material))
		return;
	if (!IsValid(DecalPoolOwner))
		DecalPoolOwner = GetWorld()->SpawnActor<AActor>();
	if (!IsValid(DecalPoolOwner))
		return;
	int32 Index = DecalExpiry.IndexOfByKey(0.0);
	if (Index == INDEX_NONE)
	{
		auto* Decal = NewObject<UDecalComponent>(DecalPoolOwner);
		// NewObject는 UObject 컴포넌트 생성이다. Outer 지정에 더해 인스턴스 등록/반영 배열 연결로 사용과 참조를
		// 관리한다.
		DecalPoolOwner->AddInstanceComponent(Decal);
		Decal->RegisterComponent();
		Index = DecalPool.Add(Decal);
		DecalExpiry.Add(0.0);
	}
	auto* Decal = DecalPool[Index].Get();
	Decal->SetDecalMaterial(Material);
	Decal->DecalSize = Size;
	Decal->SetWorldLocationAndRotation(Location, Rotation);
	Decal->SetVisibility(true);
	Decal->MarkRenderStateDirty();
	DecalExpiry[Index] = GetWorld()->GetTimeSeconds() + FMath::Max(LifeSpan, 0.1f);
}