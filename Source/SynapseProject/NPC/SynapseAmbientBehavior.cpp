// 파일 역할: 주변 NPC의 대기 선택·배회·대화 중 정지 행동 컴포넌트.
// 학습 안내: 주변 NPC의 대기·배회 컴포넌트, 애니메이션 인스턴스, NPC 액터를 함께 선언하는 계열이다.
// 연결해서 읽기: NPC가 행동 컴포넌트를 생성하고 일반 AIController로 이동한다. 애니메이션 프록시는 행동 결과를 읽어
// 포즈를 만든다. 구분할 점: 이 행동은 Tick와 시각 값으로 결정하며 StateTree나 FTimerManager로 예약하지 않는다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를
// 만들지 않는다.

#include "SynapseAmbientBehavior.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"

// ==================================================
// 대기·배회 행동 설정과 실행
// NPC가 행동 컴포넌트를 생성하고 일반 AIController로 이동한다. 애니메이션 프록시는 행동 결과를 읽어 포즈를 만든다.
// ==================================================
// 기능: 생성자: 주변 NPC의 행동 판단은 0.2초 간격으로 실행한다.
USynapseAmbientBehavior::USynapseAmbientBehavior()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = .2f;
}

// 기능: 대기 선택: 가능한 한 직전과 다른 클립을 고르고 속도·시작 위치·다음 결정 시각을 설정한다. 변경 번호로 애니메이션
// 프록시에 새 선택을 알린다.
void USynapseAmbientBehavior::SelectIdle(bool bInitial)
{
	TArray<UAnimSequence*> Choices;

	for (UAnimSequence* Clip : IdleAnimations)
	{
		if (Clip && (Clip != CurrentIdle || IdleAnimations.Num() == 1))
		{
			Choices.Add(Clip);
		}
	}

	if (!Choices.Num())
	{
		return;
	}

	CurrentIdle = Choices[Random.RandRange(0, Choices.Num() - 1)];
	CurrentPlayRate = Random.FRandRange(FMath::Max(.1f, PlayRateRange.X), FMath::Max(.1f, PlayRateRange.Y));
	StartPosition = bInitial ? Random.FRandRange(0.f, CurrentIdle->GetPlayLength() * .8f) : 0.f;

	++AnimationRevision;

	NextDecision = GetWorld()->GetTimeSeconds() +
	               Random.FRandRange(FMath::Max(1.f, IdleSeconds.X), FMath::Max(1.f, IdleSeconds.Y));
}

// ==================================================
// 플레이 시작과 메시 애니메이션 연결
// 난수·배회 원점·첫 대기를 준비하고 스켈레톤이 맞는 메시와 이동 속도를 설정한다.
// ==================================================
// 기능: 시작: 난수 시드와 배회 중심을 기록하고 스켈레톤이 맞는 메시들에 주변 행동 애니메이션 인스턴스를 연결한다.
// 학습 포인트: 호출 주체: UE가 컴포넌트 플레이 시작 시 호출한다. 소유자·월드가 있는 이 시점에 난수·원점·클립을
// 준비한다.
void USynapseAmbientBehavior::BeginPlay()
{
	Super::BeginPlay();

	// 배회하지 않는 NPC는 현재 위치에서 대기한다.
	if (!bEnableWandering)
	{
		if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
		{
			UCharacterMovementComponent* Movement = Character->GetCharacterMovement();

			Movement->StopMovementImmediately();
			Movement->bUseRVOAvoidance = false;
			Movement->DisableMovement();
		}
	}

	Random.Initialize(RandomSeed ? RandomSeed : int32(GetTypeHash(GetOwner()->GetPathName())));
	Home = GetOwner()->GetActorLocation();
	SelectIdle(true);

	if (!CurrentIdle)
	{
		SetComponentTickEnabled(false);
		return;
	}

	TArray<USkeletalMeshComponent*> Parts;
	GetOwner()->GetComponents(Parts);

	for (USkeletalMeshComponent* Part : Parts)
	{
		if (!Part->GetSkeletalMeshAsset() || Part->GetSkeletalMeshAsset()->GetSkeleton() != CurrentIdle->GetSkeleton())
		{
			continue;
		}

		Part->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		Part->SetAnimInstanceClass(USynapseAmbientAnimInstance::StaticClass());
	}

	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	}
}

// ==================================================
// 대화 정지와 배회 판단
// 대화 대기 시각을 기록하고 Tick에서 이동 완료·다음 결정·내비 이동 요청을 처리한다.
// ==================================================
// 기능: 대화 일시정지: 지정 시간까지 배회 판단을 멈추고 현재 길찾기 요청을 취소한다.
void USynapseAmbientBehavior::PauseForInteraction(float Seconds)
{
	PauseUntil = GetWorld()->GetTimeSeconds() + FMath::Max(0.f, Seconds);

	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		if (AAIController* AI = Cast<AAIController>(Pawn->GetController()))
		{
			AI->StopMovement();
		}
	}

	bWandering = false;
}

// 기능: 행동 갱신: 대화 대기 → 이동 완료·시간 초과 확인 → 새 대기 선택 → 도달 가능한 무작위 지점으로 배회 요청 순으로
// 처리한다. 학습 포인트: 호출 주체: 엔진 컴포넌트 Tick. PauseUntil → 이동 종료 → NextDecision → 내비 목적지 순으로
// 조건을 읽는다.
void USynapseAmbientBehavior::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(Delta, Type, Tick);

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < PauseUntil)
	{
		return;
	}

	APawn* Pawn = Cast<APawn>(GetOwner());
	// 학습 포인트: null/접근: Pawn이 있을 때만 Controller를 조회하고 Cast한다. AI는 기존 컨트롤러의 지역 참조이며
	// nullptr를 허용한다.
	AAIController* AI = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;

	if (bWandering)
	{
		if (!AI || AI->GetMoveStatus() != EPathFollowingStatus::Moving || Now > MoveDeadline)
		{
			if (AI)
			{
				AI->StopMovement();
			}

			bWandering = false;
			SelectIdle();
		}

		return;
	}

	if (Now < NextDecision)
	{
		return;
	}

	SelectIdle();

	if (!bEnableWandering || !WalkAnimation || !AI || WanderRadius <= 0 || Random.FRand() > .55f)
	{
		return;
	}

	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Destination;
	bWaitingForNavMesh = !Nav || !Nav->GetRandomReachablePointInRadius(Home, WanderRadius, Destination);

	if (bWaitingForNavMesh)
	{
		return;
	}

	const EPathFollowingRequestResult::Type Result =
	    AI->MoveToLocation(Destination.Location, 45.f, true, true, false, true, nullptr, false);

	bWandering = Result == EPathFollowingRequestResult::RequestSuccessful;
	MoveDeadline = Now + FMath::Max(8.f, WanderRadius / FMath::Max(WalkSpeed, 1.f) * 3.f);
}