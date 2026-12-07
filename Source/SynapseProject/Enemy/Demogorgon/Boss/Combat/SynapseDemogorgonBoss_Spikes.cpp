// 파일 역할: 같은 ASynapseDemogorgonBoss의 시각 가시 준비·상승/유지/하강·반환 구현. 피해는 보스의 전투 함수가 계산한다.
// 학습 안내: 같은 ASynapseDemogorgonBoss의 시각 가시 준비·상승/유지/하강·반환 구현. 피해는 보스의 전투 함수가 계산한다.
// 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제).
// Responsibility: Spikes. Existing boss class and method signatures are preserved.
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
// 시각 가시의 활성 기록과 반환
// 가시 위치를 준비하고 상승/유지/하강 후 숨긴다. 피해 계산은 전투 함수가 맡는다.
// ==================================================
// 호출: 위치별 분출 피해 함수. 위치/크기/무작위 각도를 공통 시각 가시 함수에 전달한다.
void ASynapseDemogorgonBoss::SpawnGroundBurstSpike(const FVector& BurstLocation)
{
	SpawnGroundSpike(BurstLocation, FMath::Max(GroundBurstSpikeScale, 0.1f), FMath::FRandRange(0.f, 360.f));
}

// 호출: 강타 타격 시점. 이미 준비한 원형 위치 배열을 순회하며 시각 가시를 표시한다.
void ASynapseDemogorgonBoss::SpawnGroundSlamSpikeRing()
{
	if (!IsValid(GroundBurstSpikeMesh))
	{
		return;
	}

	const float SpikeScale = FMath::Max(GroundSlamSpikeScale, 0.1f);
	const FVector Center = GetActorLocation();
	for (const FVector& SpikeLocation : GroundSlamSpikeLocations)
	{
		const float YawDegrees = (SpikeLocation - Center).Rotation().Yaw;
		SpawnGroundSpike(SpikeLocation, SpikeScale, YawDegrees);
	}
}

// 호출: 강타 상태 진입. 원 둘레의 지면 위치들을 값 배열에 저장하고 해당 위치의 데칼 경고를 표시한다.
void ASynapseDemogorgonBoss::PrepareGroundSlamSpikeRing()
{
	GroundSlamSpikeLocations.Reset();
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const int32 SpikeCount = FMath::Clamp(GroundSlamSpikeCount, 3, 24);
	const float RingRadius = FMath::Max(GroundSlamSpikeRingRadius, 1.f);
	const FVector Center = GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GroundSlamSpikeRingTrace), false, this);

	for (int32 Index = 0; Index < SpikeCount; ++Index)
	{
		const float AngleDegrees = 360.f * static_cast<float>(Index) / static_cast<float>(SpikeCount);
		const float AngleRadians = FMath::DegreesToRadians(AngleDegrees);
		const FVector RingDirection(FMath::Cos(AngleRadians), FMath::Sin(AngleRadians), 0.f);
		const FVector ProbeLocation = Center + RingDirection * RingRadius;

		FHitResult GroundHit;
		if (World->LineTraceSingleByChannel(GroundHit, ProbeLocation + FVector(0.f, 0.f, 300.f),
		                                    ProbeLocation - FVector(0.f, 0.f, 1000.f), ECC_Visibility, Params))
		{
			GroundSlamSpikeLocations.Add(GroundHit.ImpactPoint + GroundHit.ImpactNormal * 2.f);
		}
	}

	const float WarningLifeSpan =
	    FMath::Max(GroundSlamImpactSeconds, 0.1f) + FMath::Max(GroundBurstSpikeRiseSeconds, 0.01f) +
	    FMath::Max(GroundBurstSpikeHoldSeconds, 0.f) + FMath::Max(GroundBurstSpikeSinkSeconds, 0.01f);
	for (const FVector& SpikeLocation : GroundSlamSpikeLocations)
	{
		ShowGroundSlamSpikeWarningAt(SpikeLocation, WarningLifeSpan);
	}
}

// 호출: 원형 가시 준비. FVector 위치와 수명 값을 데칼 풀 표시 함수에 전달한다.
void ASynapseDemogorgonBoss::ShowGroundSlamSpikeWarningAt(const FVector& GroundLocation, float LifeSpan)
{
	if (!IsValid(GroundBurstMaterial) || !GetWorld())
	{
		return;
	}

	const float Radius = FMath::Max(GroundSlamSpikeWarningRadius, 1.f);
	ShowPooledDecal(GetWorld(), GroundBurstMaterial, FVector(100.f, Radius, Radius), GroundLocation,
	                FRotator(-90.f, 0.f, 0.f), FMath::Max(LifeSpan, 0.1f));
}

// 호출: 강타/분출의 시각 가시. 메시 경계로 매립/노출 위치를 계산하고 AcquireSpike 결과를 활성 기록에 연결한다.
// FGroundBurstSpikeRuntime&는 배열 안의 기록에 대한 참조다. Actor/RiseAudio는 약한 참조로 따라간다.
void ASynapseDemogorgonBoss::SpawnGroundSpike(const FVector& GroundLocation, float UniformScale, float YawDegrees)
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(GroundBurstSpikeMesh))
	{
		return;
	}

	UniformScale = FMath::Max(UniformScale, 0.1f);
	const FBoxSphereBounds MeshBounds = GroundBurstSpikeMesh->GetBounds();
	const float LocalBottom = MeshBounds.Origin.Z - MeshBounds.BoxExtent.Z;
	const float MeshHeight = MeshBounds.BoxExtent.Z * 2.f * UniformScale;

	// 메시의 가장 낮은 지점이 바닥에 닿도록 최종 위치를 계산한다.
	const FVector ExposedLocation = GroundLocation - FVector(0.f, 0.f, LocalBottom * UniformScale);
	const FVector BuriedLocation = ExposedLocation - FVector(0.f, 0.f, MeshHeight + 10.f);

	const FTransform SpawnTransform(FRotator(0.f, YawDegrees, 0.f), BuriedLocation, FVector(UniformScale));
	AStaticMeshActor* SpikeActor = AcquireSpike();
	if (!IsValid(SpikeActor))
	{
		return;
	}

	SpikeActor->SetMobility(EComponentMobility::Movable);
	SpikeActor->SetActorTransform(SpawnTransform);
	SpikeActor->SetActorHiddenInGame(false);
	SpikeActor->SetReplicates(false);
	UStaticMeshComponent* MeshComponent = SpikeActor->GetStaticMeshComponent();
	MeshComponent->SetStaticMesh(GroundBurstSpikeMesh);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (IsValid(GroundBurstSpikeMaterial))
	{
		MeshComponent->SetMaterial(0, GroundBurstSpikeMaterial);
	}

	FGroundBurstSpikeRuntime& Runtime = ActiveGroundBurstSpikes.AddDefaulted_GetRef();
	// Runtime은 배열 안 기록의 별칭이다. Runtime.Actor는 weak 참조, Runtime.BuriedLocation은 FVector 값이다.
	// 배열이 재할당/제거되면 이런 참조를 계속 보관하면 안 된다. 여기서는 추가 직후 필요한 값만 채운다.
	Runtime.Actor = SpikeActor;
	Runtime.BuriedLocation = BuriedLocation;
	Runtime.ExposedLocation = ExposedLocation;
	if (GetGameInstance())
	{
		if (UAudioManagerSubsystem* Audio = GetGameInstance()->GetSubsystem<UAudioManagerSubsystem>())
		{
			Runtime.RiseAudio = Audio->PlayRandomSoundAttached(GroundBurstRiseSounds, SpikeActor->GetRootComponent(),
			                                                   GroundBurstRiseVolume);
			if (Runtime.RiseAudio.IsValid() && GroundSlamAttenuation)
				Runtime.RiseAudio->AdjustAttenuation(GroundSlamAttenuation->Attenuation);
		}
	}
}

// 호출: 보스 Actor Tick. 기록의 경과 시간을 늘려 상승/유지/하강을 갱신하고 끝난 액터를 숨긴 뒤 활성 기록을 제거한다.
void ASynapseDemogorgonBoss::TickGroundBurstSpikes(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.f)
	{
		return;
	}

	const float RiseSeconds = FMath::Max(GroundBurstSpikeRiseSeconds, 0.01f);
	const float HoldSeconds = FMath::Max(GroundBurstSpikeHoldSeconds, 0.f);
	const float SinkSeconds = FMath::Max(GroundBurstSpikeSinkSeconds, 0.01f);
	const float SinkStartSeconds = RiseSeconds + HoldSeconds;
	const float TotalSeconds = SinkStartSeconds + SinkSeconds;

	for (int32 Index = ActiveGroundBurstSpikes.Num() - 1; Index >= 0; --Index)
	{
		FGroundBurstSpikeRuntime& Runtime = ActiveGroundBurstSpikes[Index];
		AStaticMeshActor* SpikeActor = Runtime.Actor.Get();
		// weak 관찰 결과를 임시 주소로 꺼낸다. IsValid는 nullptr뿐 아니라 Unreal 객체의 사용 가능성도 확인한다.
		if (!IsValid(SpikeActor))
		{
			if (Runtime.RiseAudio.IsValid())
				Runtime.RiseAudio->Stop();
			ActiveGroundBurstSpikes.RemoveAtSwap(Index);
			continue;
		}

		Runtime.ElapsedSeconds += DeltaSeconds;
		if (Runtime.ElapsedSeconds < RiseSeconds)
		{
			const float Alpha = FMath::Clamp(Runtime.ElapsedSeconds / RiseSeconds, 0.f, 1.f);
			const float EasedAlpha = FMath::InterpEaseOut(0.f, 1.f, Alpha, 3.f);
			SpikeActor->SetActorLocation(FMath::Lerp(Runtime.BuriedLocation, Runtime.ExposedLocation, EasedAlpha));
		}
		else if (Runtime.ElapsedSeconds < SinkStartSeconds)
		{
			SpikeActor->SetActorLocation(Runtime.ExposedLocation);
		}
		else if (Runtime.ElapsedSeconds < TotalSeconds)
		{
			const float Alpha = FMath::Clamp((Runtime.ElapsedSeconds - SinkStartSeconds) / SinkSeconds, 0.f, 1.f);
			SpikeActor->SetActorLocation(FMath::Lerp(Runtime.ExposedLocation, Runtime.BuriedLocation, Alpha));
		}
		else
		{
			SpikeActor->SetActorHiddenInGame(true);
			if (Runtime.RiseAudio.IsValid())
				Runtime.RiseAudio->Stop();
			ActiveGroundBurstSpikes.RemoveAtSwap(Index);
		}
	}
}

// 호출: 보스 EndPlay. 활성 음향을 멈추고 가시를 숨긴다. 실제 풀 액터 Destroy는 EndPlay의 다음 정리에서 수행한다.
void ASynapseDemogorgonBoss::ClearGroundBurstSpikes()
{
	for (FGroundBurstSpikeRuntime& Runtime : ActiveGroundBurstSpikes)
	{
		if (Runtime.RiseAudio.IsValid())
			Runtime.RiseAudio->Stop();
		if (AStaticMeshActor* SpikeActor = Runtime.Actor.Get(); IsValid(SpikeActor))
		{
			SpikeActor->SetActorHiddenInGame(true);
		}
	}
	ActiveGroundBurstSpikes.Reset();
}