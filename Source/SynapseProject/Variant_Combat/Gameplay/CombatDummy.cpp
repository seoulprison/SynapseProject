// 파일 역할: 물리 제약으로 받침대에 연결된 훈련용 인형. 피해 요청을 받으면 흔들림과 효과를 재생하며 사망 처리는 비어 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 받침대와 물리 제약으로 연결된 훈련 인형이다.
// 연결해서 읽기: ICombatDamageable 호출을 받아 Dummy에 충격을 주고 BP_OnDummyDamaged로 효과 요청을 전달한다.
// 구분할 점: 현재 HandleDeath/ApplyHealing/NotifyDanger 본문은 비어 있다. 인터페이스 구현이 있다고 모든 처리가 생기지는 않는다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.


#include "CombatDummy.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"

// ==================================================
// 훈련 인형 구성과 물리 피격
// ICombatDamageable 호출을 받아 Dummy에 충격을 주고 BP_OnDummyDamaged로 효과 요청을 전달한다.
// ==================================================
// 기능: 생성자.
ACombatDummy::ACombatDummy()
{
	PrimaryActorTick.bCanEverTick = true;

	// 루트 컴포넌트를 만든다.
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 받침대를 만든다.
	BasePlate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base Plate"));
	BasePlate->SetupAttachment(RootComponent);

	// 훈련용 인형을 만든다.
	Dummy = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dummy"));
	Dummy->SetupAttachment(RootComponent);

	Dummy->SetSimulatePhysics(true);

	// 물리 제약을 만든다.
	PhysicsConstraint = CreateDefaultSubobject<UPhysicsConstraintComponent>(TEXT("Physics Constraint"));
	PhysicsConstraint->SetupAttachment(RootComponent);

	PhysicsConstraint->SetConstrainedComponents(BasePlate, NAME_None, Dummy, NAME_None);
}

// 기능: 피해와 밀려남 이벤트를 처리한다.
void ACombatDummy::ApplyDamage(
	float Damage, AActor* DamageCauser, const FVector& DamageLocation, const FVector& DamageImpulse)
{
	// 훈련용 인형에 충격량을 적용한다.
	Dummy->AddImpulseAtLocation(DamageImpulse, DamageLocation);

	// 블루프린트 처리 함수를 호출한다.
	BP_OnDummyDamaged(DamageLocation, DamageImpulse.GetSafeNormal());
}

// 기능: 사망 이벤트를 처리한다.
void ACombatDummy::HandleDeath()
{
	// 현재 사용하지 않는다.
}

// 기능: 회복 이벤트를 처리한다.
void ACombatDummy::ApplyHealing(float Healing, AActor* Healer)
{
	// 현재 사용하지 않는다.
}

// 기능: 다가오는 공격에 반응할 수 있도록 알린다.
void ACombatDummy::NotifyDanger(const FVector& DangerLocation, AActor* DangerSource)
{
	// 현재 사용하지 않는다.
}
