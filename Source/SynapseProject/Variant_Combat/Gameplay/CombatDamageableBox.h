// 파일 역할: 피해 수신 인터페이스로 반응하는 물리 상자. 체력 소진 후 충돌 설정을 바꾸고 지연 제거한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 피해를 받는 물리 상자의 체력·충격·지연 제거를 구현한다.
// 연결해서 읽기: ICombatDamageable 호출을 받아 Mesh에 충격을 적용하고 체력 소진 후 DeathTimer로 Destroy를 예약한다.
// 구분할 점: Mesh 포인터는 생성한 컴포넌트 참조다. 상자를 제거하는 Destroy와 UObject 포인터의 delete는 다르다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// BP 구현 지점: BlueprintImplementableEvent의 호출부는 C++에 있지만 해당 함수의 실제 처리는 위젯/액터 BP가 구현한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CombatDamageable.h"
#include "CombatDamageableBox.generated.h"

// ==================================================
// 물리 상자 구성과 피해 계약
// ICombatDamageable 호출을 받아 Mesh에 충격을 적용하고 체력 소진 후 DeathTimer로 Destroy를 예약한다.
// ==================================================
/** 피해 수신 인터페이스를 통해 피격에 반응하는 물리 상자. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ACombatDamageableBox : public AActor, public ICombatDamageable
{
	GENERATED_BODY()

	/** 피해를 받을 상자 메시. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* Mesh;

public:
	/** 생성자. */
	ACombatDamageableBox();

protected:
	/** 상자의 시작 체력. */
	UPROPERTY(EditAnywhere, Category = "Damage")
	float CurrentHP = 3.0f;

	/** 상자를 맵에서 제거하기까지 기다릴 시간. */
	UPROPERTY(EditAnywhere, Category = "Damage", meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float DeathDelayTime = 6.0f;

	/** 체력 소진 후 상자 제거를 예약하는 타이머. */
	FTimerHandle DeathTimer;

	/** 피격 효과를 재생하는 블루프린트 함수. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Damage")
	void OnBoxDamaged(const FVector& DamageLocation, const FVector& DamageImpulse);

	/** 파괴 효과를 재생하는 블루프린트 함수. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Damage")
	void OnBoxDestroyed();

	/** 상자의 체력이 소진된 뒤 맵에서 제거하는 타이머 콜백. */
	void RemoveFromLevel();

public:
	/** 플레이 종료 시 정리한다. */
	void EndPlay(EEndPlayReason::Type EndPlayReason) override;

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
};
