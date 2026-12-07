// 파일 역할: 물리 제약으로 받침대에 연결된 훈련용 인형. 피해 요청을 받으면 흔들림과 효과를 재생하며 사망 처리는 비어 있다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 받침대와 물리 제약으로 연결된 훈련 인형이다.
// 연결해서 읽기: ICombatDamageable 호출을 받아 Dummy에 충격을 주고 BP_OnDummyDamaged로 효과 요청을 전달한다.
// 구분할 점: 현재 HandleDeath/ApplyHealing/NotifyDanger 본문은 비어 있다. 인터페이스 구현이 있다고 모든 처리가 생기지는 않는다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// BP 구현 지점: BlueprintImplementableEvent의 호출부는 C++에 있지만 해당 함수의 실제 처리는 위젯/액터 BP가 구현한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CombatDamageable.h"
#include "CombatDummy.generated.h"

class UStaticMeshComponent;
class UPhysicsConstraintComponent;

// ==================================================
// 훈련 인형 구성과 물리 피격
// ICombatDamageable 호출을 받아 Dummy에 충격을 주고 BP_OnDummyDamaged로 효과 요청을 전달한다.
// ==================================================
/** 파괴되지 않는 전투 훈련용 인형. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ACombatDummy : public AActor, public ICombatDamageable
{
	GENERATED_BODY()

	/** 루트 컴포넌트. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USceneComponent* Root;

	/** 고정 받침대. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* BasePlate;

	/** 물리 시뮬레이션을 사용하는 인형 메시. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* Dummy;

	/** 인형과 받침대를 연결하는 물리 제약. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UPhysicsConstraintComponent* PhysicsConstraint;

public:
	/** 생성자. */
	ACombatDummy();

	// 피해 수신 인터페이스 구현 시작.

	/** 피해와 밀려남 이벤트를 처리한다. */
	virtual void ApplyDamage(float Damage, AActor* DamageCauser, const FVector& DamageLocation,
	                         const FVector& DamageImpulse) override;

	/** 사망 이벤트를 처리한다. */
	virtual void HandleDeath() override;

	/** 회복 이벤트를 처리한다. */
	virtual void ApplyHealing(float Healing, AActor* Healer) override;

	/** 다가오는 공격에 반응할 수 있도록 알린다. */
	virtual void NotifyDanger(const FVector& DangerLocation, AActor* DangerSource) override;

	// 피해 수신 인터페이스 구현 끝.

protected:
	/** 피격 효과를 적용하는 블루프린트 함수. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat", meta = (DisplayName = "On Dummy Damaged"))
	void BP_OnDummyDamaged(const FVector& Location, const FVector& Direction);
};
