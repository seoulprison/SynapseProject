// 파일 역할: 접촉한 액터가 피해 수신 인터페이스를 구현한 경우 피해를 전달하는 바닥이다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 접촉한 액터의 피해 수신 인터페이스에 피해를 전달하는 바닥이다.
// 연결해서 읽기: Mesh의 hit 이벤트가 OtherActor를 ICombatDamageable로 Cast하고 ApplyDamage를 호출한다.
// 구분할 점: 충돌 결과의 OtherActor는 빌린 참조다. 이 함수는 피격 액터를 생성하거나 보관하지 않는다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "CombatLavaFloor.h"
#include "CombatDamageable.h"
#include "Components/StaticMeshComponent.h"

// ==================================================
// 바닥 접촉과 피해 전달
// Mesh의 hit 이벤트가 OtherActor를 ICombatDamageable로 Cast하고 ApplyDamage를 호출한다.
// ==================================================
// 기능: 생성자.
ACombatLavaFloor::ACombatLavaFloor()
{
	PrimaryActorTick.bCanEverTick = false;

	// 메시 컴포넌트를 만든다.
	RootComponent = Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));

	// 충돌 처리 함수를 연결한다.
	Mesh->OnComponentHit.AddDynamic(this, &ACombatLavaFloor::OnFloorHit);
}

// 기능: 막힘 충돌 처리 함수.
void ACombatLavaFloor::OnFloorHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
                                  UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// 피해 수신 인터페이스로 변환하여 피해를 줄 수 있는 액터인지 확인한다.
	if (ICombatDamageable* Damageable = Cast<ICombatDamageable>(OtherActor))
	{
		// 액터에 피해를 준다.
		Damageable->ApplyDamage(Damage, this, Hit.ImpactPoint, FVector::ZeroVector);
	}
}
