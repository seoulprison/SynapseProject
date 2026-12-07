// 파일 역할: 애니메이션 알림에서 공격 충돌·연속 공격·차지 검사를 요청하기 위한 인터페이스다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 공격자의 타격 검사·콤보·차지 검사 계약이다.
// 연결해서 읽기: UCombatAttacker는 UE 리플렉션 타입이고 ICombatAttacker를 캐릭터/적/AnimNotify가 연결 고리로 사용한다.
// 구분할 점: 순수 가상 함수 = 0은 구현을 요구하는 C++ 문법이다. 인터페이스 자체에 공격 규칙 구현은 없다.
// UE 인터페이스 선언: UINTERFACE의 U 타입은 반영 정보, I 타입은 실제 C++ 함수 계약을 제공한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CombatAttacker.generated.h"

// ==================================================
// 타격·콤보·차지 요청 계약
// UCombatAttacker는 UE 리플렉션 타입이고 ICombatAttacker를 캐릭터/적/AnimNotify가 연결 고리로 사용한다.
// ==================================================
/** 공격 애니메이션 이벤트를 공통으로 전달하는 공격자 인터페이스. */
UINTERFACE(MinimalAPI, NotBlueprintable)
class UCombatAttacker : public UInterface
{
	GENERATED_BODY()
};

class ICombatAttacker
{
	GENERATED_BODY()

public:
	/** 공격 충돌 검사를 수행한다. 보통 몽타주의 애니메이션 알림에서 호출한다. */
	UFUNCTION(BlueprintCallable, Category = "Attacker")
	// 학습 포인트: C++ 계약: = 0인 순수 가상 함수다. 실제 클래스가 구현하며 AnimNotify는 구체 클래스 이름 없이 이 함수로 요청한다.
	virtual void DoAttackTrace(FName DamageSourceBone) = 0;

	/** 연속 공격의 다음 단계 연결을 검사한다. 보통 몽타주의 애니메이션 알림에서 호출한다. */
	UFUNCTION(BlueprintCallable, Category = "Attacker")
	virtual void CheckCombo() = 0;

	/** 차지 동작 반복 여부를 검사한다. 보통 몽타주의 애니메이션 알림에서 호출한다. */
	UFUNCTION(BlueprintCallable, Category = "Attacker")
	virtual void CheckChargedAttack() = 0;
};
