// 학습 안내: 같은 ASynapseEnemyAIController의 추적·상태 판단 구현. 일반 적 캐릭터에 포효/공격을 요청한다.
// 함께 읽기: Docs/Study/06_Enemy_AI_KO.md (실제 호출 흐름과 확인 문제).
// 파일 역할: 일반 적의 반복 판단과 발견 포효·추적·공격 요청, 상태별 이동 속도 변경을 처리한다.
#include "Enemy/Common/AI/SynapseEnemyAIController.h"
#include "Enemy/Common/Character/SynapseEnemyCharacter.h"
#include "Components/SynapseHealthComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"

// ==================================================
// 일반 적 발견·추적·공격 요청
// 반복 판단에서 생존/포효/거리를 확인하고 캐릭터 행동과 길찾기를 요청한다.
// ==================================================
// 기능: AI 판단: 생존 확인 → 플레이어 감지 → 발견 포효 → 추적 → 거리 안에서 공격 순으로 처리한다. 공격과 포효 중에는 새
// 이동 요청을 막는다. 호출: ChaseTimerHandle에 등록된 반복 타이머. Pawn/체력 확인 → 발견·포효 대기 → 거리별 공격/이동
// 요청. GetPawn/FindComponentByClass가 돌려주는 포인터는 기존 객체를 조회한 결과다. 실제 모션과 피해는 Enemy에
// 요청한다.
void ASynapseEnemyAIController::UpdateChase()
{
	APawn* ControlledPawn = GetPawn();

	if (!IsValid(ControlledPawn))
	{
		StopMovement();
		return;
	}

	if (!ControlledPawn->HasActorBegunPlay())
	{
		return;
	}

	ASynapseEnemyCharacter* Enemy = Cast<ASynapseEnemyCharacter>(ControlledPawn);

	if (!IsValid(Enemy))
	{
		StopMovement();
		return;
	}

	// 자신이 죽었다면 추적을 종료합니다
	const USynapseHealthComponent* Health = ControlledPawn->FindComponentByClass<USynapseHealthComponent>();

	if (IsValid(Health) && Health->GetCurrentHealth() <= 0.0f)
	{
		ChangeAIState(ESynapseEnemyAIState::Dead);

		StopMovement();
		ChaseTarget.Reset();

		GetWorldTimerManager().ClearTimer(ChaseTimerHandle);
		return;
	}

	if (!Enemy->IsGameplayActive() || Enemy->IsHitReacting())
	{
		StopMovement();
		ClearFocus(EAIFocusPriority::Gameplay);
		Enemy->GetCharacterMovement()->StopMovementImmediately();
		return;
	}
	// 공격 중 새로운 추적 이동 요청하지 않음
	if (Enemy->IsAttacking())
	{
		ChangeAIState(ESynapseEnemyAIState::Attack);

		StopMovement();
		Enemy->GetCharacterMovement()->StopMovementImmediately();
		return;
	}

	// 우선 싱글플레이의 첫 번째 플레이어를 대상으로 삼습니다.
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);

	if (!IsValid(PlayerPawn) || PlayerPawn == ControlledPawn)
	{
		ChangeAIState(ESynapseEnemyAIState::Idle);

		StopMovement();
		ChaseTarget.Reset();
		return;
	}

	const USynapseHealthComponent* PlayerHealth = PlayerPawn->FindComponentByClass<USynapseHealthComponent>();

	if (IsValid(PlayerHealth) && PlayerHealth->GetCurrentHealth() <= 0.0f)
	{
		ChangeAIState(ESynapseEnemyAIState::Idle);

		StopMovement();
		ChaseTarget.Reset();
		return;
	}

	// 아직 플레이어를 발견하지 못한 상태
	if (!ChaseTarget.IsValid())
	{
		// 거리, 시야각, 장애물 조건을 만족하지 않으면 대기
		if (!CanSeeTarget(PlayerPawn))
		{
			ChangeAIState(ESynapseEnemyAIState::Idle);

			StopMovement();
			return;
		}

		// 플레이어를 처음 발견
		StopMovement();
		Enemy->GetCharacterMovement()->StopMovementImmediately();

		ChaseTarget = PlayerPawn;

		// 포효 재생에 성공하면 Alert 상태에서 기다립니다.
		if (Enemy->TryPlayAlert())
		{
			ChangeAIState(ESynapseEnemyAIState::Alert);
			return;
		}

		// 포효 몽타주가 없다면 추적을 바로 시작.
		ChangeAIState(ESynapseEnemyAIState::Chase);
	}

	// 포효가 재생중이라면 이동과 공격을 멈춘다
	if (CurrentState == ESynapseEnemyAIState::Alert)
	{
		StopMovement();
		Enemy->GetCharacterMovement()->StopMovementImmediately();

		if (Enemy->IsAlerting())
		{
			return;
		}

		// 포효가 끝났으므로 추적 상태로 전환
		ChangeAIState(ESynapseEnemyAIState::Chase);
	}

	// 공격 범위 안이라면 멈추고 공격을 시도합니다.
	const float AttackRange = FMath::Max(Enemy->GetAttackRange(), 0.0f);

	if (Enemy->GetDistanceTo(PlayerPawn) <= AttackRange)
	{
		StopMovement();
		Enemy->GetCharacterMovement()->StopMovementImmediately();

		if (Enemy->TryAttack(PlayerPawn))
		{
			ChangeAIState(ESynapseEnemyAIState::Attack);
		}
		else
		{
			// 공격 대기 시간이나 피격 때문에 공격하지 못하면 대기
			ChangeAIState(ESynapseEnemyAIState::Idle);
		}

		return;
	}

	// 공격 범위 밖이라면 추적 상태
	ChangeAIState(ESynapseEnemyAIState::Chase);

	// 공격 범위 밖이고 이미 이동 중이면 기존 경로를 유지합니다.
	if (GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		return;
	}

	// 공격 거리 밖에서 이동을 완료하지 않도록
	// 이동의 도착 기준을 공격 거리보다 안쪽으로 설정합니다.
	const float MoveAcceptanceRadius = FMath::Min(FMath::Max(ChaseAcceptanceRadius, 0.0f), AttackRange * 0.5f);

	FAIMoveRequest MoveRequest;
	MoveRequest.SetGoalActor(PlayerPawn);
	MoveRequest.SetAcceptanceRadius(MoveAcceptanceRadius);
	MoveRequest.SetUsePathfinding(true);

	// 도착 판정에 캡슐 반지름을 더해 너무 일찍 멈추지 않게 합니다.
	MoveRequest.SetReachTestIncludesAgentRadius(false);
	MoveRequest.SetReachTestIncludesGoalRadius(false);

	MoveTo(MoveRequest);
}

// 기능: 상태 변경: 추적 여부에 따라 이동 속도를 설정하고 상태 변화를 기록한다. 사망 상태에서는 다른 상태로 돌아가지
// 않는다. 호출: UpdateChase의 판단 분기. enum 값을 기록하고 일반 적 이동 컴포넌트의 속도를 설정한다. NewState는 값
// 복사이며 상태 이름을 바꾼다고 새 StateTree나 Actor가 만들어지는 것은 아니다.
void ASynapseEnemyAIController::ChangeAIState(ESynapseEnemyAIState NewState)
{
	// 사망한 AI는 다른 행동으로 전환하지 않음
	if (CurrentState == ESynapseEnemyAIState::Dead)
	{
		return;
	}

	ASynapseEnemyCharacter* Enemy = Cast<ASynapseEnemyCharacter>(GetPawn());

	if (IsValid(Enemy))
	{
		UCharacterMovementComponent* Movement = Enemy->GetCharacterMovement();

		if (IsValid(Movement))
		{
			const float DesiredSpeed =
			    NewState == ESynapseEnemyAIState::Chase ? Enemy->GetChaseSpeed() : Enemy->GetPatrolSpeed();

			Movement->MaxWalkSpeed = FMath::Max(DesiredSpeed, 0.0f);
		}
	}

	// 이미 같은 상태라면 다시 처리하지 않음
	if (CurrentState == NewState)
	{
		return;
	}

	const ESynapseEnemyAIState PreviousState = CurrentState;

	CurrentState = NewState;

	UE_LOG(LogTemp, Log, TEXT("[%s] AI State: %s -> %s"), *GetName(),
	       *StaticEnum<ESynapseEnemyAIState>()->GetNameStringByValue(static_cast<int64>(PreviousState)),
	       *StaticEnum<ESynapseEnemyAIState>()->GetNameStringByValue(static_cast<int64>(CurrentState)));
}