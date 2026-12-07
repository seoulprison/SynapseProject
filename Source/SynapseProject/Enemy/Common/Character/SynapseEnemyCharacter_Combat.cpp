// 학습 안내: 같은 ASynapseEnemyCharacter의 포효·공격·타격·몽타주 종료와 취소 구현.
// 함께 읽기: Docs/Study/06_Enemy_AI_KO.md (실제 호출 흐름과 확인 문제).
// 파일 역할: 일반 적의 발견 포효·공격 몽타주·타격 판정·공격 취소와 쿨다운을 관리한다.
#include "Enemy/Common/Character/SynapseEnemyCharacter.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "AIController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "CollisionQueryParams.h"

// ==================================================
// 일반 적 포효·타격·몽타주 종료
// 모션 시작/종료와 타격 순간 검사를 처리하고 취소된 공격의 상태를 정리한다.
// ==================================================
// 기능: 발견 포효: 사망·공격·다른 몽타주 재생 중에는 시작하지 않는다. 재생 성공 후에만 포효 상태와 종료 콜백을
// 설정한다. 호출: 컨트롤러의 첫 발견 처리. 사망/다른 행동/몽타주 조건을 검사하고 포효 몽타주 종료 수신자를 연결한다.
bool ASynapseEnemyCharacter::TryPlayAlert()
{
	// 죽었거나 이미 포효·공격 중이라면 시작하지 않습니다.
	if (bIsDead || bIsHitReacting || bIsAlerting || bIsAttacking)
	{
		return false;
	}

	if (!IsValid(GetMesh()) || !IsValid(AlertAnimation))
	{
		return false;
	}

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (!IsValid(AnimInstance))
	{
		return false;
	}

	// 피격이나 다른 몽타주가 재생 중이면 기다립니다.
	if (AnimInstance->IsAnyMontagePlaying())
	{
		return false;
	}

	const float PlayResult = AnimInstance->Montage_Play(AlertAnimation);

	if (PlayResult <= 0.0f)
	{
		return false;
	}

	bIsAlerting = true;
	ActiveAlertMontage = AlertAnimation;

	FOnMontageEnded EndDelegate;

	EndDelegate.BindUObject(this, &ASynapseEnemyCharacter::HandleAlertMontageEnded);

	AnimInstance->Montage_SetEndDelegate(EndDelegate, AlertAnimation);

	return true;
}

// 기능: 공격 시작: 대상·거리·재사용 대기·몽타주 상태를 확인하고 공격을 무작위 선택한다. 이동을 멈추고 대상을 바라보며
// 종료 이벤트를 연결한다. 호출: 컨트롤러가 공격 거리 안에서 요청. 유효성·쿨다운·거리·몽타주 검사 → 대상 기록 → 이동
// 정지 → 종료 연결. AttackTarget은 대상에 대한 약한 참조, ActiveAttackMontage는 UPROPERTY의 에셋 참조다.
bool ASynapseEnemyCharacter::TryAttack(AActor* Target)
{
	// 죽었거나 이미 공격 중이라면 시작하지 않음
	if (bIsDead || bIsHitReacting || bIsAttacking || bIsAlerting)
	{
		return false;
	}

	if (!IsValid(Target) || Target == this)
	{
		return false;
	}

	UWorld* World = GetWorld();

	if (!IsValid(World))
	{
		return false;
	}

	// 이전 공격의 대기 시간이 끝났는 지 확인
	if (World->GetTimeSeconds() < NextAttackAllowedTime)
	{
		return false;
	}

	// 우선 두 액터의 중심 사이 거리로 확인
	if (GetDistanceTo(Target) > AttackRange)
	{
		return false;
	}

	if (!IsValid(GetMesh()) || AttackAnimations.IsEmpty())
	{
		return false;
	}

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (!IsValid(AnimInstance))
	{
		return false;
	}

	// 피격 등 다른 몽타주가 재생 중이면 기다린다.
	if (AnimInstance->IsAnyMontagePlaying())
	{
		return false;
	}

	const int32 Index = FMath::RandRange(0, AttackAnimations.Num() - 1);

	UAnimMontage* AttackMontage = AttackAnimations[Index].Get();

	if (!IsValid(AttackMontage))
	{
		return false;
	}

	// 재생에 실패했다면 공격 상태로 바꾸지 않음
	const float PlayResult = AnimInstance->Montage_Play(AttackMontage);

	if (PlayResult <= 0.0f)
	{
		return false;
	}

	bIsAttacking = true;
	bAttackDamageApplied = false;

	AttackTarget = Target;
	ActiveAttackMontage = AttackMontage;

	// 추적 경로와 남아 있는 이동속도를 정리
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}

	// 공격 시작 시 대상 쪽으로 몸을 돌림
	FVector Direction = Target->GetActorLocation() - GetActorLocation();

	Direction.Z = 0.0f;

	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}

	// 공격이 끝나거나 중단됐을 때 호출할 함수
	FOnMontageEnded EndDelegate;

	EndDelegate.BindUObject(this, &ASynapseEnemyCharacter::HandleAttackMontageEnded);
	// EndDelegate는 지역 delegate 값이고 this는 수신 객체다. AnimInstance에 등록한 종료 콜백은 이후 재생 종료 때
	// 호출된다.

	AnimInstance->Montage_SetEndDelegate(EndDelegate, AttackMontage);

	return true;
}

// 기능: 타격 시점 처리: 실제 공격 몽타주 재생 중 한 번만 판정한다. 현재 거리·정면 각도·벽 가림을 다시 확인하므로 준비
// 중 회피할 수 있다. 호출 가능 경로: BlueprintCallable 타격 진입점. 실제 BP/몽타주 에셋의 호출 연결은 이 cpp만으로
// 확정하지 않는다. 공격 중복 차단 → 유효한 현재 몽타주/대상 확인 → 거리·방향·가시선 검사 → 엔진 ApplyDamage.
void ASynapseEnemyCharacter::ApplyAttackDamage()
{
	// 죽었거나, 공격 중이 아니거나, 이미 판정했다면 중단
	if (bIsDead || !bIsAttacking || bAttackDamageApplied)
	{
		return;
	}

	// 취소되거나 종료된 공격의 알림은 무시
	if (!IsValid(GetMesh()) || !IsValid(ActiveAttackMontage.Get()))
	{
		return;
	}

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (!IsValid(AnimInstance) || !AnimInstance->Montage_IsPlaying(ActiveAttackMontage.Get()))
	{
		return;
	}

	// 한 번의 공격에서는 한 번만 판정.
	// 빗나가더라도 이번 공격의 판정 기회는 사용한 것으로 처리
	bAttackDamageApplied = true;

	AActor* Target = AttackTarget.Get();
	// raw 포인터 지역 변수에는 기존 Actor 주소만 담긴다. weak 대상이 소멸했을 수 있어 아래 IsValid가 필요하다.
	UWorld* World = GetWorld();

	if (!IsValid(Target) || !IsValid(World) || Target == this)
	{
		return;
	}

	if (!Target->CanBeDamaged() || AttackDamage <= 0.0f)
	{
		return;
	}

	// 이미 죽은 대상에게는 피해를 주지 않습니다.
	const USynapseHealthComponent* TargetHealth = Target->FindComponentByClass<USynapseHealthComponent>();

	if (IsValid(TargetHealth) && TargetHealth->GetCurrentHealth() <= 0.0f)
	{
		return;
	}

	// 공격 시작 시점이 아니라 지금의 거리로 다시 확인
	if (GetDistanceTo(Target) > AttackRange)
	{
		return;
	}

	// 대상이 정면에 있는지 확인
	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();

	const FVector DirectionToTarget = ToTarget.GetSafeNormal2D();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();

	if (!DirectionToTarget.IsNearlyZero())
	{
		const float FacingDot = FVector::DotProduct(Forward, DirectionToTarget);

		// 정면 기준 좌우 60도 안에 있어야 맞는다.
		const float MinimumFacingDot = FMath::Cos(FMath::DegreesToRadians(60.0f));

		if (FacingDot < MinimumFacingDot)
		{
			return;
		}
	}

	// 자신과 대상 사이에 벽 등 장애물이 있는지 확인
	FHitResult Hit;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	const bool bBlocked = World->LineTraceSingleByChannel(Hit, GetActorLocation(), Target->GetActorLocation(),
	                                                      ECC_Visibility, QueryParams);

	// 첫 번째로 막힌 대상이 공격 대상이 아니라면 타격하지 않습니다.
	if (bBlocked && Hit.GetActor() != Target)
	{
		return;
	}

	UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, UDamageType::StaticClass());
}

// 기능: 포효 종료: 현재 관리 중인 몽타주가 끝난 경우에만 포효 상태와 참조를 비운다.
// 호출: AnimInstance에 등록한 몽타주 종료 delegate. 현재 포효 몽타주인지 확인하고 포효 진행 상태를 해제한다.
void ASynapseEnemyCharacter::HandleAlertMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// 현재 관리 중인 포효 몽타주의 종료만 처리합니다.
	if (Montage != ActiveAlertMontage.Get())
	{
		return;
	}

	bIsAlerting = false;
	ActiveAlertMontage = nullptr;

	UE_LOG(LogTemp, Log, TEXT("%s alert montage ended. Interrupted: %s"), *GetName(),
	       bInterrupted ? TEXT("true") : TEXT("false"));
}

// 기능: 공격 종료: 대상과 몽타주 참조를 비우고 정상 종료·중단 모두 다음 공격 대기를 설정한다.
// 호출: 현재 공격 몽타주의 종료 delegate. 공격/대상 참조를 정리하고 다음 공격 허용 시각을 기록한다.
void ASynapseEnemyCharacter::HandleAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// 현재 관리 중인 공격의 종료 알림만 처리
	if (Montage != ActiveAttackMontage.Get())
	{
		return;
	}

	bIsAttacking = false;
	bAttackDamageApplied = true;

	AttackTarget.Reset();
	ActiveAttackMontage = nullptr;

	// 정상 종료와 중단 모두 다음 공격까지 기다린다.
	if (UWorld* World = GetWorld())
	{
		NextAttackAllowedTime = World->GetTimeSeconds() + FMath::Max(AttackCooldown, 0.0f);
	}
}

// 기능: 공격 취소: 먼저 피해 가능 상태를 해제한 뒤 몽타주를 멈춘다. 정지 과정에서 알림이 와도 취소된 공격이 피해를 주지
// 않게 한다. 호출: 피격·사망·EndPlay. 진행 상태와 참조를 먼저 지운 뒤 기존 몽타주를 중단해 종료 콜백과의 재진입을
// 방어한다.
void ASynapseEnemyCharacter::CancelAttack()
{
	if (!bIsAttacking && !IsValid(ActiveAttackMontage.Get()))
	{
		return;
	}

	// 상태를 비우기 전에 중단할 몽타주를 기억
	UAnimMontage* MontageToStop = ActiveAttackMontage.Get();

	// 애니메이션이 완전히 멈추기 전부터 타격을 차단
	bIsAttacking = false;
	bAttackDamageApplied = true;

	AttackTarget.Reset();
	ActiveAttackMontage = nullptr;

	if (UWorld* World = GetWorld())
	{
		NextAttackAllowedTime = World->GetTimeSeconds() + FMath::Max(AttackCooldown, 0.0f);
	}

	if (!IsValid(GetMesh()) || !IsValid(MontageToStop))
	{
		return;
	}

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		// 공격 몽타주만 0.1초에 걸쳐 중단합니다.
		AnimInstance->Montage_Stop(0.1f, MontageToStop);
	}
}