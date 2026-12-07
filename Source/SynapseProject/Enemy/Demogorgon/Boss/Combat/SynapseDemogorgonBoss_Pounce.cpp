// 파일 역할: 같은 ASynapseDemogorgonBoss의 도약 속도 계산·이동 구간 접촉 검사·착지 처리.
// 학습 안내: 같은 ASynapseDemogorgonBoss의 도약 속도 계산·이동 구간 접촉 검사·착지 처리.
// 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제).
// Responsibility: Pounce. Existing boss class and method signatures are preserved.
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
// 도약 발사·접촉 판정·착지
// 초기 속도와 실제 이동 구간을 계산하고 한 도약의 중복 피해를 막는다.
// ==================================================
// 도약 시작: 그 순간 대상의 위치를 고정하고 도착 시간과 중력으로 초기 속도를 계산한다. 이후 실제 이동은 캐릭터 이동
// 컴포넌트가 담당한다. 호출: Charging 단계 진입. 대상 위치/캡슐 높이/중력과 비행 시간으로 발사 속도를 계산해
// LaunchCharacter에 전달한다.
void ASynapseDemogorgonBoss::BeginCharge()
{
	ACharacter* Target = Cast<ACharacter>(CombatTarget.Get());

	if (!IsTargetAlive(Target))
	{
		StopEncounter();
		return;
	}

	UCharacterMovementComponent* Movement = GetCharacterMovement();

	// 준비 중 길찾기와 기존 이동을 중단한다.
	HaltMovement();

	bPounceDamageApplied = false;
	bChargeHitTarget = false;

	const FVector StartLocation = GetActorLocation();
	PreviousPounceLocation = StartLocation;

	// 두 캐릭터의 캡슐 높이가 다르므로 발 위치를 기준으로 맞춘다.
	const float BossHalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	const float TargetHalfHeight = Target->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	FVector TargetLocation = Target->GetActorLocation();
	TargetLocation.Z += BossHalfHeight - TargetHalfHeight;

	const FVector Offset = TargetLocation - StartLocation;

	// 도약 시작 순간의 방향을 고정한다.
	ChargeDirection = Offset.GetSafeNormal2D();

	if (!ChargeDirection.IsNearlyZero())
	{
		SetActorRotation(ChargeDirection.Rotation());
	}

	Movement->bOrientRotationToMovement = false;

	const float FlightTime = FMath::Max(PounceFlightSeconds, 0.1f);
	const float GravityZ = Movement->GetGravityZ();

	// 장애물이 없고 일정한 중력만 작용한다고 가정한 초기 속도다. 실제 충돌·이동 설정에 따라 궤적은 달라질 수 있다.
	// 수평: 거리 / 시간. 수직: 높이 차이 / 시간 - 중력 × 시간 / 2.
	// 일반적인 GravityZ는 음수이므로 뒤 항을 빼면 위로 솟는 속도가 더해진다.
	FVector LaunchVelocity;
	LaunchVelocity.X = Offset.X / FlightTime;
	LaunchVelocity.Y = Offset.Y / FlightTime;
	LaunchVelocity.Z = Offset.Z / FlightTime - 0.5f * GravityZ * FlightTime;

	SetState(ESynapseDemogorgonState::Charging);

	// 두 true는 수평·수직 기존 속도를 모두 덮어쓴다는 뜻이다.
	// LaunchCharacter가 다음 이동 업데이트에 초기 속도를 적용하고 낙하 모드로 전환한다.
	LaunchCharacter(LaunchVelocity, true, true);
}

// 공중 피격 검사: 이전 검사 위치부터 현재 위치까지 캡슐을 훑는다. 위치를 직접 이동시키지 않으며 DeltaSeconds는 현재
// 구현에서 사용하지 않는다. 호출: Charging 트리 Tick과 착지 검사. 이전~현재 위치를 sweep해 대상 캡슐과 장애물 순서를
// 확인한다.
void ASynapseDemogorgonBoss::TickCharge(float DeltaSeconds)
{
	const FVector Start = PreviousPounceLocation;
	const FVector End = GetActorLocation();

	// 이번 검사 끝을 다음 검사의 시작점으로 저장한다.
	PreviousPounceLocation = End;

	if (State != ESynapseDemogorgonState::Charging || bTreePhaseComplete || bDeathRequested ||
	    bEncounterStopRequested || bPounceDamageApplied)
	{
		return;
	}

	ACharacter* Target = Cast<ACharacter>(CombatTarget.Get());

	if (!IsTargetAlive(Target))
	{
		return;
	}

	UCapsuleComponent* BossCapsule = GetCapsuleComponent();
	UCapsuleComponent* TargetCapsule = Target->GetCapsuleComponent();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BossPounceContact), false, this);

	// 캡슐 모양을 구간 전체에 훑는 검사를 스윕이라고 한다.
	// 먼저 실제 이동을 막는 충돌을 찾고, 그보다 뒤에 있는 대상은 제외한다.
	FHitResult Obstacle;

	GetWorld()->SweepSingleByChannel(Obstacle, Start, End, BossCapsule->GetComponentQuat(),
	                                 BossCapsule->GetCollisionObjectType(), BossCapsule->GetCollisionShape(), Params,
	                                 FCollisionResponseParams(BossCapsule->GetCollisionResponseToChannels()));

	// 한소라가 Pawn 충돌을 Ignore해도 캡슐을 검출한다.
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(TargetCapsule->GetCollisionObjectType());

	TArray<FHitResult> Contacts;

	GetWorld()->SweepMultiByObjectType(Contacts, Start, End, BossCapsule->GetComponentQuat(), Objects,
	                                   BossCapsule->GetCollisionShape(), Params);

	for (const FHitResult& Contact : Contacts)
	{
		if (Contact.GetActor() != Target || Contact.GetComponent() != TargetCapsule)
		{
			continue;
		}

		if (Obstacle.bBlockingHit && Contact.Time > Obstacle.Time + KINDA_SMALL_NUMBER)
		{
			continue;
		}

		if (TryChargeHit(Target, TargetCapsule))
		{
			return;
		}
	}
}

// 공통 명중 처리: 현재 공격 대상의 캡슐에 닿은 경우만 피해를 한 번 적용한다. 명중 처리를 수행하면 true를 반환한다.
// 호출: sweep/캡슐 hit/overlap. 현재 대상 캡슐만 허용하고 피해 플래그를 먼저 기록해 한 도약의 중복 타격을 막는다.
// 상대 Actor/Component는 이벤트에서 빌린 포인터다. 피해는 엔진 ApplyDamage로 전달한다.
bool ASynapseDemogorgonBoss::TryChargeHit(AActor* OtherActor, UPrimitiveComponent* OtherComponent)
{
	ACharacter* Target = Cast<ACharacter>(CombatTarget.Get());

	if (State != ESynapseDemogorgonState::Charging || bTreePhaseComplete || bDeathRequested ||
	    bEncounterStopRequested || bPounceDamageApplied || !IsTargetAlive(Target))
	{
		return false;
	}

	if (OtherActor != Target || OtherComponent != Target->GetCapsuleComponent())
	{
		return false;
	}

	// 피해 이벤트가 다른 코드를 호출하기 전에 중복 피격을 막는다.
	bPounceDamageApplied = true;
	bChargeHitTarget = true;

	ChargeCooldownRemaining = FMath::Max(ChargeCooldown, 0.f);

	const float HitDuration = ChargeHitAnimation ? ChargeHitAnimation->GetPlayLength() : 0.f;

	const float RecoveryDuration = FMath::Max(FMath::Max(RecoverySeconds, 0.1f), HitDuration);

	// 회복 시간은 기본 설정과 명중 클립 길이 중 큰 값을 사용해 모션이 일찍 끊기지 않도록 한다.
	// 완료 플래그로 중복 명중을 막고, StateTree가 회복 상태에 진입할 때 명중 클립을 재생한다.
	// 이동 모드는 변경하지 않으므로 공중에서는 계속 낙하한다.
	PendingRecoveryDuration = RecoveryDuration;
	bTreePhaseComplete = true;

	UGameplayStatics::ApplyDamage(OtherActor, FMath::Max(ChargeDamage, 0.f), GetController(), this, nullptr);

	return true;
}

// 막힘 충돌 이벤트: 다른 액터가 보스에 부딪히는 경우도 공통 도약 명중 검사로 전달한다. 벽은 대상 캡슐이 아니므로 피해
// 처리되지 않는다. 호출: BeginPlay에서 연결한 캡슐 hit delegate. 이벤트의 기존 Actor/Component 포인터를 공통
// TryChargeHit 검사로 전달한다.
void ASynapseDemogorgonBoss::HandleCapsuleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
                                              UPrimitiveComponent* OtherComponent, FVector NormalImpulse,
                                              const FHitResult& Hit)
{
	TryChargeHit(OtherActor, OtherComponent);
}

// 겹침 이벤트: 겹침 알림이 발생하는 충돌 설정에서도 같은 명중 처리를 사용한다. 직접 검사와 중복되어도 한 번만 피해를
// 준다. 호출: BeginPlay에서 연결한 캡슐 overlap delegate. 다른 접촉 경로도 같은 TryChargeHit 중복 차단을 사용한다.
void ASynapseDemogorgonBoss::HandleCapsuleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                                  UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex,
                                                  bool bFromSweep, const FHitResult& SweepResult)
{
	TryChargeHit(OtherActor, OtherComponent);
}

// 지상 도약 종료: 이동을 멈추고 재사용 대기와 회복 모션을 시작한다. 현재는 빗나간 뒤 착지할 때 호출하며 공중 명중에는
// 사용하지 않는다. 호출: 명중 없이 착지한 도약의 마무리. 이동·쿨다운·회복 시간·단계 완료 결과를 기록한다.
void ASynapseDemogorgonBoss::FinishCharge(bool bHitTarget)
{
	bChargeHitTarget = bHitTarget;
	HaltMovement();
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	ChargeCooldownRemaining = FMath::Max(ChargeCooldown, 0.f);
	const UAnimSequence* RecoveryClip = bHitTarget ? ChargeHitAnimation.Get() : ChargeMissAnimation.Get();
	// 근접 공격도 Recovering을 사용하므로 도약 종료 경로에서만 재생한다.
	if (!bHitTarget && State == ESynapseDemogorgonState::Charging && ChargeMissSound)
	{
		UGameplayStatics::SpawnSoundAttached(ChargeMissSound, GetRootComponent(), NAME_None, FVector::ZeroVector,
		                                     FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true,
		                                     FMath::Max(ChargeMissSoundVolume, 0.f));
	}
	PendingRecoveryDuration =
	    FMath::Max(FMath::Max(RecoverySeconds, .1f), RecoveryClip ? RecoveryClip->GetPlayLength() : 0.f);
	bTreePhaseComplete = true;
}

// 착지 알림: 마지막 이동 구간도 피격 검사한다. 빗나갔으면 실패 모션을 시작하고, 이미 명중했다면 명중 모션을 재시작하지
// 않는다. 호출: 엔진의 캐릭터 착지 훅. 마지막 접촉을 검사하고 실패/명중 후 이동과 쿨다운을 정리한다. Hit는 const 참조로
// 빌려 읽는다. 부모의 착지 처리도 먼저 실행한다.
void ASynapseDemogorgonBoss::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	if (State == ESynapseDemogorgonState::Dead)
	{
		return;
	}

	// 마지막 Tick 이후 착지 지점까지 이동한 구간도 검사한다.
	if (State == ESynapseDemogorgonState::Charging)
	{
		TickCharge(0.f);
	}

	if (State == ESynapseDemogorgonState::Charging && !bTreePhaseComplete)
	{
		// 착지할 때까지 맞히지 못했다면 Miss로 마무리한다.
		FinishCharge(false);
	}
	else if (bPounceDamageApplied &&
	         (State == ESynapseDemogorgonState::Recovering || State == ESynapseDemogorgonState::Charging))
	{
		// 이미 Hit 모션을 재생 중이다.
		// 착지 후 미끄러짐만 멈추고 모션은 다시 시작하지 않는다.
		HaltMovement();

		// 착지 이후부터 재사용 대기 시간을 보장한다.
		ChargeCooldownRemaining = FMath::Max(ChargeCooldown, 0.f);
	}
}