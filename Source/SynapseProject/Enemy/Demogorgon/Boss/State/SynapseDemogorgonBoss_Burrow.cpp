// 파일 역할: 같은 ASynapseDemogorgonBoss의 출현 위치 검사·상태 복원·포탈 풀 사용 구현.
// 학습 안내: 같은 ASynapseDemogorgonBoss의 출현 위치 검사·상태 복원·포탈 풀 사용 구현.
// 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제).
// Responsibility: Burrow. Existing boss class and method signatures are preserved.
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
// 땅굴 위치 검사·복원·포탈 사용
// 안전한 출현/복귀 지점을 찾고 저장 설정과 포탈 표현을 관리한다.
// ==================================================
// 바닥 후보를 검사한다. 예약 시에만 타깃을 제외하며, 출현 시에는 Pawn까지 포함한다.
// 호출: 목적지/복귀 위치 검사. 지면·보행 가능·선택적 NavMesh·캡슐/다른 Pawn 점유를 확인한다.
// OutGround는 호출자 FVector에 대한 출력 참조다. 새 위치 객체를 heap에 생성하는 코드가 아니다.
bool ASynapseDemogorgonBoss::FindBurrowGround(const FVector& Probe, FVector& OutGround, bool bRequireNavigation,
                                              bool bIgnoreTarget) const
{
	UWorld* World = GetWorld();
	const auto* Capsule = GetCapsuleComponent();
	const auto* Movement = GetCharacterMovement();
	if (!World || !Capsule || !Movement || Probe.ContainsNaN())
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurrowGround), false, this);
	// 목적지 예약 때는 플레이어가 아직 그 자리에 있어도 된다. 실제 출현 때는 제외하지 않는다.
	if (bIgnoreTarget && CombatTarget.IsValid())
	{
		Params.AddIgnoredActor(CombatTarget.Get());
	}
	FHitResult Ground;
	// 후보 위 50cm부터 아래 250cm까지 바닥을 찾고, 캐릭터가 설 수 있는 경사인지 검사한다.
	if (!World->LineTraceSingleByChannel(Ground, Probe + FVector(0, 0, 50), Probe - FVector(0, 0, 250), ECC_Visibility,
	                                     Params) ||
	    !Movement->IsWalkable(Ground))
	{
		return false;
	}
	if (bRequireNavigation)
	{
		// 바닥이 있어도 추격 가능한 NavMesh가 없으면 목적지로 사용하지 않는다.
		// 투영은 근처 이동 가능 영역을 찾는 검사이며, 현재 위치와의 경로 연결까지 보장하지 않는다.
		auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		FNavLocation Location;
		if (!Nav || !Nav->ProjectPointToNavigation(Ground.ImpactPoint, Location, FVector(80, 80, 100),
		                                           &Movement->GetNavAgentPropertiesRef()))
		{
			return false;
		}
		if (!World->LineTraceSingleByChannel(Ground, Location.Location + FVector(0, 0, 50),
		                                     Location.Location - FVector(0, 0, 100), ECC_Visibility, Params) ||
		    !Movement->IsWalkable(Ground) || FMath::Abs(Ground.ImpactPoint.Z - Location.Location.Z) > 30.f)
		{
			return false;
		}
	}
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	// 저장할 값은 발밑 지면이다. 겹침 검사는 캡슐 중심으로 올려서 해야 몸 전체를 검사한다.
	const auto Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), HalfHeight);
	const FVector Center = Ground.ImpactPoint + FVector(0, 0, HalfHeight + 2.f);
	if (World->OverlapBlockingTestByChannel(Center, FQuat::Identity, Capsule->GetCollisionObjectType(), Shape, Params,
	                                        FCollisionResponseParams(Capsule->GetCollisionResponseToChannels())))
	{
		return false;
	}
	// 한소라처럼 Pawn 응답이 Ignore여도 몸이 겹친 채 출현하지 않는다.
	FCollisionObjectQueryParams Pawns;
	Pawns.AddObjectTypesToQuery(ECC_Pawn);
	if (World->OverlapAnyTestByObjectType(Center, FQuat::Identity, Pawns, Shape, Params))
	{
		return false;
	}
	OutGround = Ground.ImpactPoint;
	return true;
}

// 플레이어 발밑부터 검사하고, 벽 옆이면 근처 후보를 순서대로 검사한다.
// 호출: 땅굴 시작. 대상 발밑부터 주변 후보를 검사하고 처음 안전한 위치를 출력 참조로 돌려준다.
bool ASynapseDemogorgonBoss::TryFindBurrowDestination(FVector& OutGroundLocation) const
{
	const AActor* Target = CombatTarget.Get();
	if (!IsTargetAlive(CombatTarget.Get()))
	{
		return false;
	}
	FVector Probe = Target->GetActorLocation();
	if (const ACharacter* Character = Cast<ACharacter>(Target))
	{
		Probe.Z -= Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	if (FindBurrowGround(Probe, OutGroundLocation, true, true))
	{
		return true;
	}
	// 발밑이 막히면 반지름 180cm, 350cm의 원 위를 각각 45도 간격으로 검사한다.
	for (float Radius : {180.f, 350.f})
	{
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const float Angle = Index * PI / 4.f;
			if (FindBurrowGround(Probe + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0),
			                     OutGroundLocation, true, true))
			{
				return true;
			}
		}
	}
	return false;
}

// 원래 진입 위치는 NavMesh 경계일 수도 있으므로 복귀에는 바닥·공간 검사만 사용한다.
// 호출: 중단/출현 목적지 실패. 땅굴 진입 원점과 주변 후보에서 안전한 복귀 지면을 찾는다.
bool ASynapseDemogorgonBoss::FindBurrowReturnLocation(FVector& OutGround) const
{
	const FVector OriginGround = BurrowOrigin - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (FindBurrowGround(OriginGround, OutGround, false, false))
	{
		return true;
	}
	for (float Radius : {180.f, 350.f, 600.f, 1000.f})
	{
		for (int32 Index = 0; Index < 16; ++Index)
		{
			const float Angle = Index * PI / 8.f;
			if (FindBurrowGround(OriginGround + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0),
			                     OutGround, false, false))
			{
				return true;
			}
		}
	}
	return false;
}

// 시작 조건을 모두 통과한 경우에만 기존 설정과 목적지를 저장하고 진입 상태로 바꾼다.
// 실패 시 false를 반환하며, Tick이 재시도 대기 시간을 적용한다.
// 호출: 트리 BurrowEntering 진입. 조건/위치를 검사하고 기존 숨김·피해·충돌·회전 설정과 목적지를 값으로 저장한다.
bool ASynapseDemogorgonBoss::TryBeginBurrow()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	AActor* Target = CombatTarget.Get();

	// 추적 중인 살아 있는 보스만 땅굴을 시작할 수 있다.
	if (State != ESynapseDemogorgonState::Stalking || !IsValid(HealthComponent) ||
	    HealthComponent->GetCurrentHealth() <= 0.f || !IsTargetAlive(Target) || !Movement)
	{
		return false;
	}

	// 공중에 있거나 재사용 대기 중이면 시작하지 않는다.
	if (!Movement->IsMovingOnGround() || BurrowCooldownRemaining > 0.f)
	{
		return false;
	}

	// 진입과 출현 애니메이션이 모두 지정되어 있어야 한다.
	if (!IsValid(BurrowEnterAnimation) || !IsValid(BurrowExitAnimation))
	{
		return false;
	}

	// 아직 멤버 변수를 변경하지 않고 임시 변수에 후보를 받는다
	FVector GroundLocation = FVector::ZeroVector;
	if (!TryFindBurrowDestination(GroundLocation))
	{
		return false;
	}

	// 진입 시작부터 원래 설정을 저장해야 중간 피격·중단도 정확히 복구된다.
	bHiddenBeforeBurrow = IsHidden();
	bDamageableBeforeBurrow = CanBeDamaged();
	CollisionBeforeBurrow = GetCapsuleComponent()->GetCollisionEnabled();
	bOrientBeforeBurrow = Movement->bOrientRotationToMovement;
	BurrowOrigin = GetActorLocation();
	bBurrowSettingsSaved = true;
	// 검사에 성공한 위치를 저장한다. 이후 플레이어를 따라 갱신하지 않는다.
	SavedBurrowGroundLocation = GroundLocation;
	bHasBurrowDestination = true;
	BurrowFarTime = 0.f;

	// 이동을 멈추고 현재 타깃 방향으로 진입 동작을 준비한다.
	HaltMovement();
	FaceTarget();
	Movement->bOrientRotationToMovement = false;

	// 진입 애니메이션 길이를 상태 유지 시간으로 사용한다.
	const float EnterDuration = FMath::Max(BurrowEnterAnimation->GetPlayLength(), 0.1f);

	SetState(ESynapseDemogorgonState::BurrowEntering, EnterDuration);
	return true;
}

// 땅굴 세 단계에 공통으로 사용할 상태 검사.
// 현재 상태 enum이 진입/지하/출현 중 하나인지 조회한다. const 함수이며 새 상태를 만들지 않는다.
bool ASynapseDemogorgonBoss::IsBurrowing() const
{
	return State == ESynapseDemogorgonState::BurrowEntering || State == ESynapseDemogorgonState::BurrowUnderground ||
	       State == ESynapseDemogorgonState::BurrowEmerging;
}

// 표시·피해·충돌을 원래대로 복구한다. 사망 시에는 충돌과 피해 허용을 켜지 않는다.
// 호출: 정상 출현 완료·중단·사망. 포탈 경고를 닫고 저장한 상태를 복원하며 사망 경로의 피해/충돌 복원은 건너뛴다.
void ASynapseDemogorgonBoss::RestoreBurrowSettings(bool bForDeath)
{
	ClearBurrowWarning();
	if (IsValid(BurrowEntryPortal))
		BurrowEntryPortal->ClosePortal();
	BurrowEntryPortal = nullptr;
	if (bBurrowSettingsSaved)
	{
		bBurrowSettingsSaved = false;
		SetActorHiddenInGame(bHiddenBeforeBurrow);
		GetCharacterMovement()->bOrientRotationToMovement = bOrientBeforeBurrow;
		if (!bForDeath)
		{
			SetCanBeDamaged(bDamageableBeforeBurrow);
			GetCapsuleComponent()->SetCollisionEnabled(CollisionBeforeBurrow);
		}
	}
	bHasBurrowDestination = false;
	SavedBurrowGroundLocation = FVector::ZeroVector;
	BurrowFarTime = 0.f;
}

// 저장 위치만 다시 검사한다. 플레이어의 새 위치로 목적지를 따라갱신하지 않는다.
// 호출: 출현 단계 진입. 저장 목적지를 다시 검사하고 막혔으면 복귀 후보를 사용한다. 모두 실패하면 전투를 중단한다.
void ASynapseDemogorgonBoss::BeginBurrowEmergence()
{
	FVector Ground;
	bool bFound = bHasBurrowDestination && FindBurrowGround(SavedBurrowGroundLocation, Ground, true, false);
	// 포탈과 출현 위치가 어긋나지 않게 막힌 목적지는 원래 진입 장소로 복귀한다.
	if (!bFound)
	{
		bFound = FindBurrowReturnLocation(Ground);
	}
	if (!bFound)
	{
		// 양쪽 모두 막힌 극단적 상황에서는 보이지 않는 무적 상태로 남지 않고 중단한다.
		UE_LOG(LogTemp, Warning, TEXT("Burrow cancelled: destination and return area obstructed"));
		StopEncounter();
		return;
	}
	SetActorLocation(Ground + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f), false, nullptr,
	                 ETeleportType::TeleportPhysics);
	SetState(ESynapseDemogorgonState::BurrowEmerging,
	         FMath::Max(BurrowExitAnimation ? BurrowExitAnimation->GetPlayLength() : 0.f, 0.1f) +
	             FMath::Max(BurrowRecoverySeconds, 0.f));
}

// 포탈은 별도 액터이므로 보스가 숨겨져도 열린 상태를 유지한다.
// 호출: 풀 사전 준비·진입/출현 경고·퇴장 도우미. 사용 가능한 기존 포탈을 우선 찾고 부족할 때만 SpawnActor한다.
// 반환 raw 포인터는 풀에 들어 있는 같은 액터의 주소다. 포탈 설정/에셋을 Initialize에 전달한다.
ASynapseBurrowPortal* ASynapseDemogorgonBoss::SpawnBurrowPortal(const FVector& Ground)
{
	if (PortalMeshes.IsEmpty())
		return nullptr;
	ASynapseBurrowPortal* Portal = nullptr;
	for (ASynapseBurrowPortal* Candidate : PortalPool)
	{
		if (IsValid(Candidate) && Candidate->IsAvailable())
		{
			Portal = Candidate;
			break;
		}
	}
	if (!Portal)
	{
		Portal = GetWorld()->SpawnActor<ASynapseBurrowPortal>();
		if (Portal)
			PortalPool.Add(Portal);
	}
	if (Portal)
		Portal->SetActorLocation(Ground + FVector(0, 0, 2));
	if (Portal)
		Portal->Initialize(PortalMeshes, PortalOpenAnimation, PortalIdleAnimation, PortalExitAnimation,
		                   PortalCloseAnimation, PortalScale, PortalRotation);
	return Portal;
}

// 호출: 지하 상태 진입. 저장해 둔 목적지 값에 포탈을 표시하고 현재 경고 액터를 참조한다.
void ASynapseDemogorgonBoss::ShowBurrowWarning()
{
	// 이전 전조는 닫고, 예약한 위치에 새 포탈을 연다. 이후 플레이어를 따라 움직이지 않는다.
	ClearBurrowWarning();
	if (bHasBurrowDestination)
		BurrowWarningActor = SpawnBurrowPortal(SavedBurrowGroundLocation);
}

// 호출: 복원·새 경고 표시·출현 재배치. 닫힘을 요청하고 보스의 현재 경고 참조를 해제한다.
void ASynapseDemogorgonBoss::ClearBurrowWarning()
{
	// 참조는 즉시 비우고, 포탈은 닫힘 애니메이션을 마친 뒤 풀로 반환한다.
	if (IsValid(BurrowWarningActor))
	{
		BurrowWarningActor->ClosePortal();
	}
	BurrowWarningActor = nullptr;
}