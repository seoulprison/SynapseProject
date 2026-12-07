// 파일 역할: 실제 지상 이동 거리를 누적해 보행/달리기/웅크림/착지 소리를 AI 청각 자극으로 전달한다.
#include "SynapseMovementNoiseComponent.h"

#include "Components/SynapseHealthComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Perception/AISense_Hearing.h"

USynapseMovementNoiseComponent::USynapseMovementNoiseComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void USynapseMovementNoiseComponent::BeginPlay()
{
	Super::BeginPlay();
	CharacterOwner = Cast<ACharacter>(GetOwner());
	if (!CharacterOwner)
	{
		SetComponentTickEnabled(false);
		return;
	}

	HealthComponent = CharacterOwner->FindComponentByClass<USynapseHealthComponent>();
	PreviousLocation = CharacterOwner->GetActorLocation();
	if (UCharacterMovementComponent* Movement = CharacterOwner->GetCharacterMovement())
	{
		AddTickPrerequisiteComponent(Movement);
		bPreviousSampleGrounded = Movement->IsMovingOnGround();
	}
}

void USynapseMovementNoiseComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                                   FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!IsValid(CharacterOwner))
	{
		ResetNoiseSample();
		return;
	}

	const FVector Location = CharacterOwner->GetActorLocation();
	const float TravelDistance = FVector::Dist2D(Location, PreviousLocation);
	PreviousLocation = Location;
	const UCharacterMovementComponent* Movement = CharacterOwner->GetCharacterMovement();

	const bool bGrounded = Movement && Movement->IsMovingOnGround();

	// 지난 샘플과 지금을 비교해야 착지한 순간을 찾을 수 있다.
	const bool bWasGrounded = bPreviousSampleGrounded;
	bPreviousSampleGrounded = bGrounded;

	const float Speed = CharacterOwner->GetVelocity().Size2D();

	// 발소리와 착지 소음에 공통으로 적용하는 조건이다.
	const bool bCanReportNoise = bNoiseEnabled && CharacterOwner->HasAuthority() &&
	                             CharacterOwner->IsPlayerControlled() && Movement && DeltaTime > 0.0f &&
	                             (!HealthComponent || HealthComponent->GetCurrentHealth() > 0.0f);

	if (!bCanReportNoise)
	{
		// 소음을 낼 수 없는 동안의 낙하 기록은 남기지 않는다.
		PreviousFallingSpeed = 0.0f;
	}
	else if (Movement->IsFalling())
	{
		// 아래로 떨어질 때 Z 속도는 음수다.
		// 부호를 뒤집어 양수인 하강 속도로 저장한다.
		// 위로 올라가는 중이면 0을 저장한다.
		PreviousFallingSpeed = FMath::Max(0.0f, -CharacterOwner->GetVelocity().Z);
	}
	else
	{
		// 지난번에는 공중이었고 지금은 지상이면 착지 후보다.
		// 최소 하강 속도 검사는 ReportLandingNoise 안에서 수행한다.
		if (!bWasGrounded && bGrounded)
		{
			ReportLandingNoise(Location);
		}

		// 착지 처리 뒤 또는 낙하가 아닌 이동 상태에서는 기록을 비운다.
		PreviousFallingSpeed = 0.0f;
	}

	// 여기부터는 기존의 '걸어서 내는 발소리' 조건이다.
	// 착지 소음은 위에서 처리하므로 제자리 착지도 검사할 수 있다.
	if (!bCanReportNoise || !bGrounded || !bWasGrounded || Speed < FMath::Max(1.0f, MinimumMoveSpeed) ||
	    TravelDistance <= KINDA_SMALL_NUMBER)
	{
		ResetNoiseSample();
		return;
	}

	// 순간이동은 걸음으로 세지 않는다.
	// 긴 프레임의 정상 이동은 속도에 맞춰 허용한다.
	if (TravelDistance > FMath::Max(100.0f, Speed * DeltaTime * 3.0f))
	{
		ResetNoiseSample();
		return;
	}

	const ESynapseMovementNoiseGait Gait = ResolveGait(Speed);
	if (Gait != CurrentNoiseGait)
	{
		DistanceSinceStep = 0.0f;
	}
	CurrentNoiseGait = Gait;
	const FSynapseMovementNoiseProfile& Profile = GetProfile(Gait);
	CurrentNoiseRange = FMath::Max(0.0f, Profile.HearingRange);
	if (CurrentNoiseRange <= 0.0f)
	{
		DistanceSinceStep = 0.0f;
		return;
	}

	DistanceSinceStep += TravelDistance;
	const float StepDistance = FMath::Max(1.0f, Profile.StepDistance);
	if (DistanceSinceStep < StepDistance)
	{
		return;
	}

	DistanceSinceStep = FMath::Fmod(DistanceSinceStep, StepDistance);
	// 소리 위치만 알린다. 벽 뒤에서도 들을 수 있지만 적의 시야 확인을 대신하지 않는다.
	UAISense_Hearing::ReportNoiseEvent(this, Location, 1.0f, CharacterOwner, CurrentNoiseRange,
	                                   TEXT("MovementFootstep"));
	++ReportedNoiseCount;

#if !UE_BUILD_SHIPPING
	// 실제 발소리 이벤트를 보낸 순간에만 표시한다.
	// 매 Tick 출력하면 정지 상태에서도 소리가 난 것처럼 보일 수 있다.
	if (bDrawNoiseDebug)
	{
		// 엔진은 cm 단위를 사용한다. 로그에서는 읽기 편하게 m로 바꾼다.
		UE_LOG(LogTemp, Log, TEXT("[MovementNoise] %s | Gait=%s | Range=%.1fm | Speed=%.0fcm/s"),
		       *CharacterOwner->GetName(), *UEnum::GetValueAsString(CurrentNoiseGait), CurrentNoiseRange / 100.0f,
		       Speed);

		// 이벤트 발생 위치와 최대 전달 범위를 잠깐 보여준다.
		// 적이 실제로 들었는지는 청각 수신 로그에서 확인한다.
		DrawDebugSphere(GetWorld(), Location, CurrentNoiseRange, 24, FColor::Cyan, false, 0.4f);
	}
#endif
}

void USynapseMovementNoiseComponent::ResetNoiseSample()
{
	DistanceSinceStep = 0.0f;
	CurrentNoiseGait = ESynapseMovementNoiseGait::Silent;
	CurrentNoiseRange = 0.0f;
}

ESynapseMovementNoiseGait USynapseMovementNoiseComponent::ResolveGait(float Speed) const
{
	if (CharacterOwner->IsCrouched())
	{
		return ESynapseMovementNoiseGait::Crouch;
	}
	if (Speed >= FMath::Max(RunSpeedThreshold, SprintSpeedThreshold))
	{
		return ESynapseMovementNoiseGait::Sprint;
	}
	return Speed >= RunSpeedThreshold ? ESynapseMovementNoiseGait::Run : ESynapseMovementNoiseGait::Walk;
}

const FSynapseMovementNoiseProfile& USynapseMovementNoiseComponent::GetProfile(ESynapseMovementNoiseGait Gait) const
{
	switch (Gait)
	{
	case ESynapseMovementNoiseGait::Crouch:
		return CrouchNoise;
	case ESynapseMovementNoiseGait::Run:
		return RunNoise;
	case ESynapseMovementNoiseGait::Sprint:
		return SprintNoise;
	default:
		return WalkNoise;
	}
}

void USynapseMovementNoiseComponent::ReportLandingNoise(const FVector& Location)
{
	// 소음을 낼 수 없는 상태라면 바로 종료한다.
	if (!IsValid(CharacterOwner) || !GetWorld() || !bNoiseEnabled || !CharacterOwner->HasAuthority() ||
	    !CharacterOwner->IsPlayerControlled())
	{
		return;
	}

	// 죽은 캐릭터의 착지는 Ai 감지용 소음으로 보내지 않는다.
	if (HealthComponent && HealthComponent->GetCurrentHealth() <= 0.0f)
	{
		return;
	}

	// 착지 순간에는 수직 속도가 이미 0일 수 있으므로, 직전 공중 샘플에서 기억한 하강 속도로 판단한다.
	const float RequiredFallSpeed = FMath::Max(1.0f, MinimumLandingFallSpeed);

	if (PreviousFallingSpeed < RequiredFallSpeed)
	{
		return;
	}

	// 범위를 0으로 설정하면 착지 소음을 끌 수 있다.
	const float Range = FMath::Max(0.0f, LandingNoiseRange);
	if (Range <= 0.0f)
	{
		return;
	}

	// 적에게 착지 당시의 위치를 전달한다.
	// 이 이벤트는 청각 단서이며 시야 발견을 대신하지 않는다.
	UAISense_Hearing::ReportNoiseEvent(this, Location, 1.0f, CharacterOwner, Range, TEXT("MovementLanding"));

	// 실제 보고된 소음 횟수에 착지 소음도 포함된다.
	++ReportedNoiseCount;

#if !UE_BUILD_SHIPPING
	// 전처리 조건: 배포용 Shipping 빌드에서는 이 표시 코드를 제외한다.
	// 개발 빌드에서도 디버그 옵션을 켰을 때만 로그와 범위를 표시한다.
	if (bDrawNoiseDebug)
	{
		UE_LOG(LogTemp, Log, TEXT("[LandingNoise] %s | FallSpeed=%.0fcm/s | Range=%.1fm"), *CharacterOwner->GetName(),
		       PreviousFallingSpeed, Range / 100.0f);

		// 착지 위치를 중심으로 소음 범위를 주황색 구로 0.4초 표시한다.
		DrawDebugSphere(GetWorld(), Location, Range, 24, FColor::Orange, false, 0.4f);
	}
#endif // 위 전처리 조건이 적용되는 구간의 끝.
}