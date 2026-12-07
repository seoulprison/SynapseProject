// 파일 역할: 전투 예제의 피해·회복·위험 예고·사망 처리 약속. 프로젝트 공용 체력 컴포넌트와는 별도의 예제 전투 방식이다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 피해·사망·회복·위험 통지의 전투 예제 계약이다.
// 연결해서 읽기: 캐릭터·적·상자·인형이 구현하고 공격자/용암 바닥은 ICombatDamageable로 호출한다.
// 구분할 점: UCombatDamageable과 ICombatDamageable은 서로 다른 선언이다. 이 계약은 SynapseHealthComponent와 별개다.
// UE 인터페이스 선언: UINTERFACE의 U 타입은 반영 정보, I 타입은 실제 C++ 함수 계약을 제공한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CombatDamageable.generated.h"

// ==================================================
// 피해·사망·회복·위험 통지 계약
// 캐릭터·적·상자·인형이 구현하고 공격자/용암 바닥은 ICombatDamageable로 호출한다.
// ==================================================
/** 피해·회복·밀려남·사망을 처리하는 인터페이스. 다가오는 공격 위험도 캐릭터에 알릴 수 있다. */
UINTERFACE(MinimalAPI, NotBlueprintable)
class UCombatDamageable : public UInterface
{
	GENERATED_BODY()
};

class ICombatDamageable
{
	GENERATED_BODY()

public:
	/** 피해와 밀려남 이벤트를 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Damageable")
	virtual void ApplyDamage(
		float Damage, AActor* DamageCauser, const FVector& DamageLocation, const FVector& DamageImpulse) = 0;

	/** 사망 이벤트를 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Damageable")
	virtual void HandleDeath() = 0;

	/** 회복 이벤트를 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Damageable")
	virtual void ApplyHealing(float Healing, AActor* Healer) = 0;

	/** 다가오는 피격 등 위험을 액터에 알려 반응할 기회를 준다. */
	UFUNCTION(BlueprintCallable, Category = "Damageable")
	virtual void NotifyDanger(const FVector& DangerLocation, AActor* DangerSource) = 0;
};
