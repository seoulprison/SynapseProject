// 파일 역할: 피해 수신 인터페이스로 반응하는 물리 상자. 체력 소진 후 충돌 설정을 바꾸고 지연 제거한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 피해를 받는 물리 상자의 체력·충격·지연 제거를 구현한다.
// 연결해서 읽기: ICombatDamageable 호출을 받아 Mesh에 충격을 적용하고 체력 소진 후 DeathTimer로 Destroy를 예약한다.
// 구분할 점: Mesh 포인터는 생성한 컴포넌트 참조다. 상자를 제거하는 Destroy와 UObject 포인터의 delete는 다르다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.
// 예약 읽기: SetTimer는 콜백을 나중에 실행하도록 등록한다. FTimerHandle은 예약 식별자이며 객체 주소나 소유 포인터가 아니다.


#include "CombatDamageableBox.h"
#include "Components/StaticMeshComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

// ==================================================
// 물리 상자 구성과 피해 계약
// ICombatDamageable 호출을 받아 Mesh에 충격을 적용하고 체력 소진 후 DeathTimer로 Destroy를 예약한다.
// ==================================================
// 기능: 생성자.
ACombatDamageableBox::ACombatDamageableBox()
{
	PrimaryActorTick.bCanEverTick = false;

	// 메시 컴포넌트를 만든다.
	RootComponent = Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));

	// 충돌 속성을 설정한다.
	Mesh->SetCollisionProfileName(FName("BlockAllDynamic"));

	// 물리 시뮬레이션을 활성화한다.
	Mesh->SetSimulatePhysics(true);

	// 상자가 내비게이션 메시 생성에 영향을 주지 않도록 한다.
	Mesh->bNavigationRelevant = false;
}

// 기능: 상자의 체력이 소진된 뒤 맵에서 제거하는 타이머 콜백.
// 학습 포인트: 타이머 콜백: 체력 소진 후 지연 시간이 끝나면 월드 액터 제거를 요청한다. 메시 포인터를 delete하는 처리가 아니다.
void ACombatDamageableBox::RemoveFromLevel()
{
	// 이 액터를 제거한다.
	Destroy();
}

// 기능: 플레이 종료 시 정리한다.
void ACombatDamageableBox::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// 사망 타이머를 해제한다.
	GetWorld()->GetTimerManager().ClearTimer(DeathTimer);
}

// 기능: 피해와 밀려남 이벤트를 처리한다.
void ACombatDamageableBox::ApplyDamage(
	float Damage, AActor* DamageCauser, const FVector& DamageLocation, const FVector& DamageImpulse)
{
	// 체력이 남아 있을 때만 피해를 처리한다.
	if (CurrentHP > 0.0f)
	{
		// 피해를 적용한다.
		CurrentHP -= Damage;

		// 사망했는지 확인한다.
		if (CurrentHP <= 0.0f)
		{
			HandleDeath();
		}

		// 질량에 관계없이 상자에 물리 충격량을 적용한다.
		Mesh->AddImpulseAtLocation(DamageImpulse * Mesh->GetMass(), DamageLocation);

		// 효과 재생 등을 위해 블루프린트 처리 함수를 호출한다.
		OnBoxDamaged(DamageLocation, DamageImpulse);
	}
}

// 기능: 사망 이벤트를 처리한다.
void ACombatDamageableBox::HandleDeath()
{
	// 객체 타입을 Visibility로 바꾸어 대부분의 상호작용에서 제외하되 물리 충돌은 유지한다.
	Mesh->SetCollisionObjectType(ECC_Visibility);

	// 효과 재생 등을 위해 블루프린트 처리 함수를 호출한다.
	OnBoxDestroyed();

	// 체력 소진 후 정리 타이머를 설정한다.
	GetWorld()->GetTimerManager().SetTimer(
		DeathTimer, this, &ACombatDamageableBox::RemoveFromLevel, DeathDelayTime);
}

// 기능: 회복 이벤트를 처리한다.
void ACombatDamageableBox::ApplyHealing(float Healing, AActor* Healer)
{
	// 현재는 구현이 비어 있는 자리다.
}

// 기능: 다가오는 공격에 반응할 수 있도록 알린다.
void ACombatDamageableBox::NotifyDanger(const FVector& DangerLocation, AActor* DangerSource)
{
	// 현재는 구현이 비어 있는 자리다.
}
