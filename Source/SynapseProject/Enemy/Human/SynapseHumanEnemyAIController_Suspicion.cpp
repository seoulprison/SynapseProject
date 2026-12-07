// 파일 역할: 관측 정보와 경과시간으로 의심도를 계산하고 발견/의심/조사 상태를 결정한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Human/SynapseHumanEnemyAIController.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"

// 기능: 거리·웅크림을 반영한 초당 의심 증가율을 계산하며 현재 상태는 변경하지 않는다.
float ASynapseHumanEnemyAIController::CalculateSuspicionGainRate(const AActor* Target) const
{
	// 1. 나와 대상이 유효해야 거리와 자세를 읽을 수 있다.
	// IsLivingPlayer는 대상의 유효성, 플레이어 여부, 생존 여부를 함께 검사한다.
	if (!HumanCharacter.IsValid() || !IsLivingPlayer(Target))
	{
		return 0.0f;
	}

	// 2. 기본 초당 증가량에서 출발한다. 기본값은 0.65다.
	// UPROPERTY의 ClampMin은 편집기 입력용이므로 C++에서도 허용 범위를 지킨다.
	float GainRate = FMath::Max(0.01f, SuspicionGainPerSecond);

	// 3. 가까운 대상은 더 빨리 알아본다.
	// 실제 거리를 표시할 필요가 없으므로 제곱 거리끼리 비교해 제곱근 계산을 생략한다.
	// 기준 거리도 제곱해야 같은 단위를 비교하게 된다.
	const float NearDistance = FMath::Max(1.0f, CloseSightDistance);
	const double DistanceSquared = FVector::DistSquared(HumanCharacter->GetActorLocation(), Target->GetActorLocation());
	if (DistanceSquared <= FMath::Square(NearDistance))
	{
		GainRate *= FMath::Max(1.0f, CloseSightGainMultiplier);
	}

	// 4. 웅크린 대상은 더 천천히 알아본다.
	// Actor에는 웅크림 정보가 없으므로 Character로 확인한 뒤 실제 자세를 읽는다.
	// C키 입력 자체가 아니라 자세를 읽어야 다른 입력 방식에서도 같은 규칙을 쓴다.
	const ACharacter* TargetCharacter = Cast<ACharacter>(Target);
	if (TargetCharacter && TargetCharacter->IsCrouched())
	{
		GainRate *= FMath::Clamp(CrouchedSuspicionMultiplier, 0.1f, 1.0f);
	}

	// 5. 계산한 '초당 증가량'을 반환한다. 여기서는 경과시간을 곱하지 않는다.
	// 의심도 자체는 0~1이지만 증가 속도는 1보다 클 수 있다. 서로 다른 값이다.
	// 기본값 예: 먼/선 대상=0.65, 가까운/선 대상=1.3,
	// 먼/웅크린 대상=0.325, 가까운/웅크린 대상=0.65.
	// UpdateSuspicion이 이 값 * DeltaSeconds를 현재 의심도에 누적한다.
	return GainRate;
}

// 기능: 실제 경과시간으로 의심을 누적/감소시킨 뒤 의심·추적·조사 상태를 결정한다.
void ASynapseHumanEnemyAIController::UpdateSuspicion(float DeltaSeconds)
{
	// 1. 판단이 중단됐거나, 조종하는 몸이 없거나, 죽었거나, 흐른 시간이 없다면 계산하지 않는다.
	if (!bRunning || !HumanCharacter.IsValid() || CurrentState == ESynapseHumanAIState::Dead || DeltaSeconds <= 0.0f)
	{
		return;
	}

	// 2. 약한 참조에서 현재 대상을 꺼낸다. 대상이 사라졌다면 nullptr일 수 있다.
	const AActor* Target = ObservedTarget.Get();

	// 3. 실제로 보이는 살아 있는 플레이어라면 의심을 올린다.
	// IsLivingPlayer는 nullptr도 검사하므로 안전하게 확인할 수 있다.
	if (bHasVisualContact && IsLivingPlayer(Target))
	{
		// 이미 발견해서 추적하던 적을 다시 봤다면 처음부터 의심을 쌓지 않는다.
		if (bHasConfirmedTargetMemory)
			SuspicionLevel = 1.0f;
		// 앞서 만든 함수가 거리와 웅크림을 반영한 '초당 증가량'을 계산해준다.
		const float GainRate = CalculateSuspicionGainRate(Target);

		// 초당 증가량에 실제 흐른 시간을 곱한다.
		SuspicionLevel += GainRate * DeltaSeconds;
	}
	else if (!bPersistentSuspicion)
	{
		// 4. 보이지 않으면 의심을 서서히 줄인다. 감소량이 음수가 되어 오히려 증가하지 않도록 제한한다.
		// 감소량이 음수가 되어 오히려 증가하지 않도록 제한한다.
		const float DecayRate = FMath::Max(0.01f, SuspicionDecayPerSecond);

		SuspicionLevel -= DecayRate * DeltaSeconds;
		// 보이지 않는 것과 안전하다고 판단하는 것은 다르다. 발견 기억이 있으면 경계를 유지한다.
		if (bHasConfirmedTargetMemory)
		{
			const float Progress =
			    CurrentState == ESynapseHumanAIState::Search
			        ? FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds() - SearchStartedAt) /
			                                          FMath::Max(5.0f, AlertSearchDuration)),
			                       0.0f, 1.0f)
			        : 0.0f;
			SuspicionLevel = FMath::Max(SuspicionLevel, FMath::Lerp(0.65f, 0.25f, Progress));
		}
	}

	// 5. 계산 결과가 음수이거나 1을 넘지 않도록 제한한다.
	// UPROPERTY의 ClampMin/Max와 별도로 실제 값에 적용한다.
	SuspicionLevel = FMath::Clamp(SuspicionLevel, 0.0f, 1.0f);

	// 의심 판단이 공격 준비/회복을 매번 Chase로 되돌리지 않도록 한다.
	// 관측 정보는 계속 갱신하고, 공격 종료는 UpdateMeleeAttack에 맡긴다.
	if (CurrentState == ESynapseHumanAIState::MeleeWindup || CurrentState == ESynapseHumanAIState::MeleeRecovery)
	{
		return;
	}

	// 의심도 계산을 마쳤으므로 이제 행동을 결정한다.
	if (bHasVisualContact && IsLivingPlayer(Target))
	{
		if (SuspicionLevel >= 1.0f)
		{
			// 충분히 확인했다면 추적한다.
			bHasConfirmedTargetMemory = true;
			SetHumanState(ESynapseHumanAIState::Chase);
		}
		else
		{
			// 아직 확신하지 못했다면 멈춰서 살핀다.
			SetHumanState(ESynapseHumanAIState::Suspicious);
		}

		// SetHumanState는 상태가 바뀔때 기존 초점을 지운다.
		// 따라서 상태 전환 뒤에 바라볼 위치를 설정한다.
		SetFocalPoint(LastKnownLocation, EAIFocusPriority::Gameplay);
	}
	else if (bPersistentSuspicion && CurrentState == ESynapseHumanAIState::Suspicious && bHasKnownLocation &&
	         SuspicionLevel > 0.0f)
	{
		BeginInvestigation(LastKnownLocation);
	}
	else if (CurrentState == ESynapseHumanAIState::Suspicious && SuspicionLevel <= 0.0f)
	{
		// 보이지 않는 동안 의심이 모두 사라졌다.
		// 의심으로 기억한 위치를 정리하고 순찰로 돌아간다.
		bHasKnownLocation = false;
		SetHumanState(ESynapseHumanAIState::Patrol);

		// 바로 출발하지 않고 잠깐 기다린다.
		NextPatrolTime = GetWorld()->GetTimeSeconds() + 0.5;
	}
}
