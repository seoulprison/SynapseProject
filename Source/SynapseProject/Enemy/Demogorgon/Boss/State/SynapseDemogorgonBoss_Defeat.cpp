// 파일 역할: 같은 ASynapseDemogorgonBoss의 즉시 사망 안전 처리와 퇴장 포탈 도우미. 도우미 존재가 트리 연결의 증거는
// 아니다. 학습 안내: 같은 ASynapseDemogorgonBoss의 즉시 사망 안전 처리와 퇴장 포탈 도우미. 도우미 존재가 트리 연결의
// 증거는 아니다. 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제). Responsibility:
// Defeat. Existing boss class and method signatures are preserved. 학습 순서: Tick → SetState → BeginCharge →
// TickCharge → TryChargeHit → Landed. 기본 흐름: 대기 → 추적 → 준비 → 도약 → 회복 → 추적. 가까운 대상은 근접 공격으로
// 분기한다. 전투 상태와 물리 이동 모드는 별개다. 명중 후 Recovering 상태여도 Falling 이동 모드로 착지까지 내려온다.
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
// 즉시 사망 정리와 퇴장 도우미
// 사망 시 전투를 정리하며, 퇴장 도우미 존재만으로 트리 연결을 뜻하지 않는다.
// ==================================================
// 사망 안전 처리는 즉시 수행한다. StateTree의 Dead 진입 작업이 모션과 처치 이벤트를 한 번 실행한다.
// 호출: 공용 체력의 OnDied. 사망 요청을 기록하고 대상·땅굴·이동·충돌·음향을 즉시 정리한다.
// 현재 Dead 진입과 OnDefeated 방송은 StateTree 작업의 EnterTreePhase 경로에 있다.
void ASynapseDemogorgonBoss::HandleDeath()
{
	if (bDeathRequested || State == ESynapseDemogorgonState::Dead)
	{
		return;
	}
	bDeathRequested = true;
	HaltMovement();
	CombatTarget.Reset();
	RestoreBurrowSettings(true);
	GetCharacterMovement()->DisableMovement();
	SetCanBeDamaged(false);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	bTreePhaseComplete = false;
	StopStalkingVoice();
	if (IsValid(AttackSuccessRoarComponent))
		AttackSuccessRoarComponent->Stop();
}

// 현재 상태 값이 Defeated/Escaping/Dead인지 조회하는 도우미다. enum/함수 존재만으로 퇴장 연결을 확정하지 않는다.
bool ASynapseDemogorgonBoss::IsDefeatSequence() const
{
	return State == ESynapseDemogorgonState::Defeated || State == ESynapseDemogorgonState::Escaping ||
	       State == ESynapseDemogorgonState::Dead;
}

// 퇴장 포탈 도우미: 기존 포탈 참조 확인 → 발밑 지면 trace → SpawnBurrowPortal로 풀 액터 확보.
// 현재 SetState/TickTreePhase에는 이 도우미로 이어지는 Defeated/Escaping 처리 분기가 없다.
bool ASynapseDemogorgonBoss::OpenEscapePortal()
{
	// 동일한 포탈을 중복으로 열지 않는다.
	if (IsValid(EscapePortal))
	{
		return true;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (!IsValid(Capsule))
	{
		return false;
	}

	// 액터 중심에서 캡슐 반높이를 빼면 발밑 기준 위치가 된다.
	const FVector FeetLocation = GetActorLocation() - FVector(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight());

	const FVector TraceStart = FeetLocation + FVector(0.f, 0.f, 100.f);
	const FVector TraceEnd = FeetLocation - FVector(0.f, 0.f, 1000.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BossEscapeGround), false, this);

	// 플레이어를 바닥으로 인식하지 않도록 제외한다.
	if (AActor* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		Params.AddIgnoredActor(Player);
	}

	FHitResult GroundHit;
	if (!World->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility, Params))
	{
		return false;
	}

	// 기존 포탈 풀과 외형 설정을 재사용한다.
	// 전투용 Burrow 상태 전환이나 회복은 호출하지 않는다.
	EscapePortal = SpawnBurrowPortal(GroundHit.ImpactPoint);
	return IsValid(EscapePortal);
}

// 퇴장 포탈 도우미: 포탈의 닫힘을 요청하고 현재 보스의 EscapePortal 참조를 비운다. 풀 액터를 여기서 delete하지 않는다.
void ASynapseDemogorgonBoss::CloseEscapePortal()
{
	if (IsValid(EscapePortal))
	{
		// 포탈은 닫힘 재생이 끝나면 슷로 풀에 반환된다.
		EscapePortal->ClosePortal();
	}

	EscapePortal = nullptr;
}

// 퇴장 설정 조회 도우미: 유효한 EscapeAnimation 길이를 우선하고 없으면 설정된 대체 시간을 반환한다.
float ASynapseDemogorgonBoss::GetEscapeDuration() const
{
	if (IsValid(EscapeAnimation))
	{
		return FMath::Max(EscapeAnimation->GetPlayLength(), 0.1f);
	}

	return FMath::Max(EscapeFallbackSeconds, 0.1f);
}