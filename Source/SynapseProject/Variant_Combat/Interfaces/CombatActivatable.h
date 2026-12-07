// 파일 역할: 액터를 활성화·비활성화·반전할 수 있다는 공통 인터페이스. 생성기나 게임 장치를 서로 느슨하게 연결한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 액터의 토글·활성화·비활성화 계약이다.
// 연결해서 읽기: UCombatActivatable은 UE 리플렉션 타입이고 ICombatActivatable은 C++ 호출 계약이다.
// 구분할 점: 인터페이스 포인터는 대상 구현의 해당 계약에 접근한다. 컴포넌트 소유권이나 생성 결과를 뜻하지 않는다.
// UE 인터페이스 선언: UINTERFACE의 U 타입은 반영 정보, I 타입은 실제 C++ 함수 계약을 제공한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CombatActivatable.generated.h"

// ==================================================
// 토글·활성화·비활성화 계약
// UCombatActivatable은 UE 리플렉션 타입이고 ICombatActivatable은 C++ 호출 계약이다.
// ==================================================
/** 활성화·비활성화·상태 반전을 공통으로 요청하기 위한 인터페이스. 호출자는 대상의 내부 구현을 몰라도 된다. */
UINTERFACE(MinimalAPI, NotBlueprintable)
class UCombatActivatable : public UInterface
{
	GENERATED_BODY()
};

class ICombatActivatable
{
	GENERATED_BODY()

public:
	/** 상호작용 액터의 활성 상태를 반전한다. */
	UFUNCTION(BlueprintCallable, Category = "Activatable")
	virtual void ToggleInteraction(AActor* ActivationInstigator) = 0;

	/** 상호작용 액터를 활성화한다. */
	UFUNCTION(BlueprintCallable, Category = "Activatable")
	virtual void ActivateInteraction(AActor* ActivationInstigator) = 0;

	/** 상호작용 액터를 비활성화한다. */
	UFUNCTION(BlueprintCallable, Category = "Activatable")
	virtual void DeactivateInteraction(AActor* ActivationInstigator) = 0;
};
