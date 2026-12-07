// 파일 역할: CombatCharacter의 체력·피해·사망·위험 감지와 피격 착지 처리.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 캐릭터의 입력·근접 공격·자체 체력·사망을 담당한다.
// 연결해서 읽기: 캐릭터가 카메라와 체력 위젯 컴포넌트를 만들고 AnimNotify/전투 인터페이스/플레이어 컨트롤러와 연결된다.
// 구분할 점: CurrentHP/MaxHP는 이 예제의 자체 체계다. SynapseHealthComponent의 체력과 같은 저장소로 읽지 않는다.
// 구현 읽기: 체력 전용 cpp: ApplyDamage → TakeDamage → 자체 HP 갱신/사망 → 타이머 → Destroy 순서로 이어진다.
// 구현 읽기: ApplyHealing/NotifyDanger 본문은 현재 비어 있다. 인터페이스 호출이 있다고 추가 체력 동작을 가정하지 않는다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 예약 읽기: SetTimer는 콜백을 나중에 실행하도록 등록한다. FTimerHandle은 예약 식별자이며 객체 주소나 소유 포인터가 아니다.


#include "CombatCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "CombatLifeBar.h"
#include "Engine/DamageEvents.h"
#include "TimerManager.h"
#include "Engine/LocalPlayer.h"
#include "CombatPlayerController.h"

// ==================================================
// 체력 초기화와 피해 요청
// 캐릭터가 카메라와 체력 위젯 컴포넌트를 만들고 AnimNotify/전투 인터페이스/플레이어 컨트롤러와 연결된다.
// ==================================================
// 기능: 캐릭터의 현재 체력을 최대값으로 초기화한다.
void ACombatCharacter::ResetHP()
{
	// 현재 체력을 초기화한다.
	CurrentHP = MaxHP;

	// 체력바를 갱신한다.
	LifeBarWidget->SetLifePercentage(1.0f);
}

// 기능: 피해와 밀려남 이벤트를 처리한다.
void ACombatCharacter::ApplyDamage(
	float Damage, AActor* DamageCauser, const FVector& DamageLocation, const FVector& DamageImpulse)
{
	// 액터에 피해 이벤트를 전달한다.
	FDamageEvent DamageEvent;
	const float ActualDamage = TakeDamage(Damage, DamageEvent, nullptr, DamageCauser);

	// 실제로 받은 피해가 0보다 클 때만 밀림과 효과를 처리한다.
	if (ActualDamage > 0.0f)
	{
		// 밀려나는 충격량을 적용한다.
		GetCharacterMovement()->AddImpulse(DamageImpulse, true);

		// 캐릭터가 래그돌 상태인지 확인한다.
		if (GetMesh()->IsSimulatingPhysics())
		{
			// 래그돌에 충격량을 가한다.
			GetMesh()->AddImpulseAtLocation(DamageImpulse * GetMesh()->GetMass(), DamageLocation);
		}

		// 효과 재생 등의 처리를 블루프린트로 넘긴다.
		ReceivedDamage(ActualDamage, DamageLocation, DamageImpulse.GetSafeNormal());
	}
}

// ==================================================
// 사망·제거 예약과 피해 계약
// 사망 상태를 설정해 Destroy를 예약하며 회복/위험 계약의 현재 빈 구현을 함께 둔다.
// ==================================================
// 기능: 사망 이벤트를 처리한다.
// 학습 포인트: 호출 흐름: TakeDamage가 자체 HP 소진을 확인한 뒤 호출한다. 이동/메시/UI를 바꾸고 재생성용 Destroy를 지연 예약한다.
void ACombatCharacter::HandleDeath()
{
	// 사망 중에는 이동을 끈다.
	GetCharacterMovement()->DisableMovement();

	// 전신 래그돌 물리를 활성화한다.
	GetMesh()->SetSimulatePhysics(true);

	// 체력바를 숨긴다.
	LifeBar->SetHiddenInGame(true);

	// 카메라를 뒤로 물린다.
	GetCameraBoom()->TargetArmLength = DeathCameraDistance;

	// 재생성을 예약한다.
	GetWorld()->GetTimerManager().SetTimer(
		RespawnTimer, this, &ACombatCharacter::RespawnCharacter, RespawnTime, false);
}

// 기능: 회복 이벤트를 처리한다.
void ACombatCharacter::ApplyHealing(float Healing, AActor* Healer)
{
	// 현재는 구현이 비어 있는 자리다.
}

// 기능: 다가오는 공격에 반응할 수 있도록 알린다.
void ACombatCharacter::NotifyDanger(const FVector& DangerLocation, AActor* DangerSource)
{
	// 현재는 구현이 비어 있는 자리다.
}

// 기능: 재생성 타이머가 호출하여 캐릭터 제거와 재생성 흐름을 시작한다.
// 학습 포인트: 책임 분리: 이 콜백은 현재 Pawn을 Destroy한다. 새 캐릭터 생성과 Possess는 컨트롤러의 제거 이벤트 처리에 있다.
void ACombatCharacter::RespawnCharacter()
{
	// 캐릭터를 제거하고 플레이어 컨트롤러가 다시 생성하도록 한다.
	Destroy();
}

// ==================================================
// 자체 체력 갱신과 피격 물리 복원
// HP 소진을 판단하고 피격 물리를 적용하며 착지 이벤트에서 블렌드 상태를 복원한다.
// ==================================================
// 기능: 기본 피해 수신 함수를 재정의한다.
float ACombatCharacter::TakeDamage(
	float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// 캐릭터가 살아 있을 때만 피해를 처리한다.
	if (CurrentHP <= 0.0f)
	{
		return 0.0f;
	}

	// 현재 체력을 감소시킨다.
	CurrentHP -= Damage;

	// 체력이 소진되었는지 확인한다.
	if (CurrentHP <= 0.0f)
	{
		// 사망 처리를 실행한다.
		HandleDeath();
	}
	else
	{
		// 체력바를 갱신한다.
		LifeBarWidget->SetLifePercentage(CurrentHP / MaxHP);

		// 골반은 수직으로 유지하면서 부분 래그돌 물리를 켠다.
		GetMesh()->SetPhysicsBlendWeight(0.5f);
		GetMesh()->SetBodySimulatePhysics(PelvisBoneName, false);
	}

	// 받은 피해량을 반환한다.
	return Damage;
}

// 기능: 착지 시 피격 래그돌 물리를 초기화한다.
void ACombatCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	// 캐릭터가 아직 살아 있는지 확인한다.
	if (CurrentHP >= 0.0f)
	{
		// 래그돌 물리를 끈다.
		GetMesh()->SetPhysicsBlendWeight(0.0f);
	}
}
