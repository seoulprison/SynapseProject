// 파일 역할: 같은 ASynapseDemogorgonBoss의 근접/지면 피해와 분출 위치·시간 순서 구현.
// 학습 안내: 같은 ASynapseDemogorgonBoss의 근접/지면 피해와 분출 위치·시간 순서 구현.
// 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제).
// Responsibility: GroundCombat. Existing boss class and method signatures are preserved.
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
// 근접·지면 피해와 분출 순서
// 현재 대상의 범위/가시선을 검사하고 준비한 위치에 순서대로 피해를 요청한다.
// ==================================================
// 근접 피해: 준비 시간이 끝났을 때 대상의 생존·거리·시야·전방 각도를 다시 확인한 뒤 피해를 준다.
// 호출: 근접 준비 단계의 시간이 끝날 때. 대상 생존·거리·가시선·정면 방향을 확인한 뒤 피해를 보낸다.
void ASynapseDemogorgonBoss::ApplyMeleeDamage()
{
	AActor* Target = CombatTarget.Get();
	if (!IsTargetAlive(Target) || GetDistanceTo(Target) > MeleeRange || !HasClearSight(Target))
	{
		return;
	}
	const FVector Direction = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	// 정규화한 두 방향의 내적은 각도의 코사인이다. 0.5 이상이면 정면 기준 약 60도 이내다.
	if (FVector::DotProduct(GetActorForwardVector(), Direction) < .5f)
	{
		return;
	}
	UGameplayStatics::ApplyDamage(Target, FMath::Max(MeleeDamage, 0.f), GetController(), this, nullptr);
}

// 지면 강타 피해: 타격 순간 범위 안에 있는 전투 대상에게 피해를 준다.
// 호출: 강타 타격 시점. 현재 상태/체력·대상·수평 반경·가시선을 확인하고 보스가 피해를 직접 보낸다.
void ASynapseDemogorgonBoss::ApplyGroundSlamDamage()
{
	// 강타 준비 상태이며 보스가 살아 있을 때만 처리한다.
	if (State != ESynapseDemogorgonState::GroundSlamWindUp || !IsValid(HealthComponent) ||
	    HealthComponent->GetCurrentHealth() <= 0.f)
	{
		return;
	}

	AActor* Target = CombatTarget.Get();

	// 대상이 사라졌거나 사망했다면 처리하지 않는다.
	if (!IsTargetAlive(Target))
	{
		return;
	}

	// 타격 순간의 위치를 기준으로 범위를 검사한다.
	const float Radius = FMath::Max(GroundSlamRadius, 1.f);

	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	if (ToTarget.SizeSquared2D() > FMath::Square(Radius))
	{
		return;
	}

	// 벽이나 장애물 너머의 대상은 맞히지 않는다.
	if (!HasClearSight(Target))
	{
		return;
	}

	UGameplayStatics::ApplyDamage(Target, FMath::Max(GroundSlamDamage, 0.f), GetController(), this, nullptr);
}

// 전방 균열 피해: 보스 앞쪽의 긴 직사각형 영역 안에 있는 대상을 검사한다.
// 호출: 균열 타격 시점. 전방/좌우 내적으로 직사각형 범위와 가시선을 확인한다. 데칼 자체가 피해를 주는 것은 아니다.
void ASynapseDemogorgonBoss::ApplyGroundCrackDamage()
{
	if (State != ESynapseDemogorgonState::GroundCrackWindUp || !IsValid(HealthComponent) ||
	    HealthComponent->GetCurrentHealth() <= 0.f)
	{
		return;
	}

	AActor* Target = CombatTarget.Get();

	if (!IsTargetAlive(Target))
	{
		return;
	}

	// 대상 위치를 보스 기준의 수평 로컬 좌표로 변환한다.
	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	const FVector FlatDirection = ToTarget.GetSafeNormal2D();

	if (FlatDirection.IsNearlyZero())
	{
		return;
	}

	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = GetActorRightVector().GetSafeNormal2D();

	// 보스 앞쪽으로 얼마나 떨어져 있는지 계산한다.
	const float ForwardDistance = FVector::DotProduct(ToTarget, Forward);

	// 보스 기준 좌우로 얼마나 떨어져 있는지 계산한다.
	const float SideDistance = FMath::Abs(FVector::DotProduct(ToTarget, Right));

	const float CrackLength = FMath::Max(GroundCrackLength, 1.f);
	const float CrackWidth = FMath::Max(GroundCrackWidth, 1.f);

	// 뒤쪽 대상, 균열 길이 밖의 대상, 좌우 폭 밖의 대상은 맞지 않는다.
	if (ForwardDistance < 0.f || ForwardDistance > CrackLength || SideDistance > CrackWidth * 0.5f)
	{
		return;
	}

	// 벽 너머에 있는 대상은 맞히지 않는다.
	if (!HasClearSight(Target))
	{
		return;
	}

	UGameplayStatics::ApplyDamage(Target, FMath::Max(GroundCrackDamage, 0.f), GetController(), this, nullptr);
}

// 공격 시작 순간의 전방을 기준으로 본출 위치를 미리 계산한다.
// 플레이어가 이후 이동해도 분출 방향은 바뀌지 않는다.
// 호출: 분출 상태 진입. 전방 지면 trace로 위치 값 배열을 만들고 전체 시각 효과 시간에 맞춰 데칼을 표시한다.
void ASynapseDemogorgonBoss::PrepareGroundBurst()
{
	GroundBurstLocations.Reset();
	GroundBurstNextIndex = 0;
	GroundBurstStepTimeRemaining = 0.f;
	bGroundBurstSequenceStarted = false;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();

	if (Forward.IsNearlyZero())
	{
		return;
	}

	const int32 BurstCount = FMath::Clamp(GroundBurstCount, 1, 10);

	const float StartDistance = FMath::Max(GroundBurstStartDistance, 0.f);

	const float Spacing = FMath::Max(GroundBurstSpacing, 1.f);

	const float Interval = FMath::Max(GroundBurstIntervalSeconds, 0.01f);

	const float ImpactDelay = FMath::Max(GroundBurstImpactSeconds, 0.1f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GroundBurstGroundTrace), false, this);

	for (int32 Index = 0; Index < BurstCount; ++Index)
	{
		const float Distance = StartDistance + Spacing * Index;

		const FVector ProbeLocation = GetActorLocation() + Forward * Distance;

		FHitResult GroundHit;

		const bool bFoundGround =
		    World->LineTraceSingleByChannel(GroundHit, ProbeLocation + FVector(0.f, 0.f, 300.f),
		                                    ProbeLocation - FVector(0.f, 0.f, 1000.f), ECC_Visibility, Params);

		if (!bFoundGround)
		{
			continue;
		}

		const FVector BurstLocation = GroundHit.ImpactPoint + GroundHit.ImpactNormal * 2.f;
		GroundBurstLocations.Add(BurstLocation);
	}

	// 모든 경고 장판을 마지막 가시가 다시 내려갈 때까지 함께 유지한다.
	const float SequenceSeconds = ImpactDelay + Interval * FMath::Max(GroundBurstLocations.Num() - 1, 0);
	const float SpikeLifeSeconds = FMath::Max(GroundBurstSpikeRiseSeconds, 0.01f) +
	                               FMath::Max(GroundBurstSpikeHoldSeconds, 0.f) +
	                               FMath::Max(GroundBurstSpikeSinkSeconds, 0.01f);
	const float DecalLifeSpan = SequenceSeconds + SpikeLifeSeconds;
	for (const FVector& BurstLocation : GroundBurstLocations)
	{
		ShowGroundBurstDecalAt(BurstLocation, DecalLifeSpan);
	}
}

// 호출: 분출 단계 Tick. 남은 간격 시간을 감소시키고 도달한 위치들을 순서대로 타격한 뒤 완료/회복 결과를 기록한다.
void ASynapseDemogorgonBoss::TickGroundBurst(float DeltaSeconds)
{
	if (State != ESynapseDemogorgonState::GroundBurstWindUp)
	{
		return;
	}

	const float Interval = FMath::Max(GroundBurstIntervalSeconds, 0.01f);

	// 바닥 위치를 하나도 찾지 못한 경우 바로 회복한다.
	if (GroundBurstLocations.IsEmpty())
	{
		PendingRecoveryDuration = FMath::Max(GroundBurstRecoverySeconds, 0.1f);
		bTreePhaseComplete = true;

		return;
	}

	GroundBurstStepTimeRemaining -= DeltaSeconds;

	// 프레임이 크게 끊겨도 지나간 분출을 빠뜨리지 않는다.
	while (GroundBurstStepTimeRemaining <= 0.f && GroundBurstNextIndex < GroundBurstLocations.Num())
	{
		ApplyGroundBurstDamageAt(GroundBurstLocations[GroundBurstNextIndex]);

		++GroundBurstNextIndex;

		if (GroundBurstNextIndex >= GroundBurstLocations.Num())
		{
			const float SequenceSeconds =
			    FMath::Max(GroundBurstImpactSeconds, 0.1f) + Interval * (GroundBurstLocations.Num() - 1);

			const float AnimationLength = GroundBurstAnimation ? GroundBurstAnimation->GetPlayLength() : 0.f;

			const float RemainingAnimationSeconds = FMath::Max(AnimationLength - SequenceSeconds, 0.f);

			const float RecoveryDuration =
			    FMath::Max(FMath::Max(GroundBurstRecoverySeconds, 0.1f), RemainingAnimationSeconds);

			PendingRecoveryDuration = RecoveryDuration;
			bTreePhaseComplete = true;

			return;
		}

		GroundBurstStepTimeRemaining += Interval;
	}
}

// 호출: 분출 위치별 타격. 시각 가시를 요청한 뒤 대상의 반경/가시선을 검사해 보스가 피해를 보낸다.
// BurstLocation은 FVector 값을 복사하지 않는 const 참조다. UObject 포인터나 GC 참조가 아니다.
void ASynapseDemogorgonBoss::ApplyGroundBurstDamageAt(const FVector& BurstLocation)
{
	if (State != ESynapseDemogorgonState::GroundBurstWindUp || !IsValid(HealthComponent) ||
	    HealthComponent->GetCurrentHealth() <= 0.f)
	{
		return;
	}

	// 플레이어가 피했더라도 예고된 위치의 가시는 항상 솟아오른다.
	SpawnGroundBurstSpike(BurstLocation);

	AActor* Target = CombatTarget.Get();

	if (!IsTargetAlive(Target))
	{
		return;
	}

	const float Radius = FMath::Max(GroundBurstRadius, 1.f);

	const FVector ToTarget = Target->GetActorLocation() - BurstLocation;

	if (ToTarget.SizeSquared2D() > FMath::Square(Radius))
	{
		return;
	}

	if (!HasClearSight(Target))
	{
		return;
	}

	UGameplayStatics::ApplyDamage(Target, FMath::Max(GroundBurstDamage, 0.f), GetController(), this, nullptr);
}

// 호출: 균열 표현의 지면 위치 확인. 성공하면 FVector& 출력 참조에 호출자의 위치 값을 써 준다.
bool ASynapseDemogorgonBoss::TraceGroundCrackImpact(FVector& OutImpactLocation) const
{
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		return false;
	}

	const FVector CrackCenter = GetActorLocation() + Forward * (FMath::Max(GroundCrackLength, 1.f) * 0.5f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GroundCrackDecal), false, this);
	FHitResult GroundHit;
	if (!GetWorld()->LineTraceSingleByChannel(GroundHit, CrackCenter + FVector(0.f, 0.f, 300.f),
	                                          CrackCenter - FVector(0.f, 0.f, 1000.f), ECC_Visibility, Params))
	{
		return false;
	}

	OutImpactLocation = GroundHit.ImpactPoint + GroundHit.ImpactNormal * 2.f;
	return true;
}