// 파일 역할: 횡스크롤 액터들이 내부 타입을 몰라도 상호작용을 요청할 수 있도록 정한 인터페이스다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 액터가 공통으로 받는 Interaction 계약이다.
// 연결해서 읽기: U 타입은 리플렉션 등록용이며 I 타입을 NPC/이동 발판이 구현하고 캐릭터가 Cast하여 호출한다.
// 구분할 점: 계약은 요청 함수만 정한다. NPC의 발사와 발판의 BP 이동은 각각의 구현 책임이다.
// UE 인터페이스 선언: UINTERFACE의 U 타입은 반영 정보, I 타입은 실제 C++ 함수 계약을 제공한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SideScrollingInteractable.generated.h"

// ==================================================
// 횡스크롤 상호작용 계약
// U 타입은 리플렉션 등록용이며 I 타입을 NPC/이동 발판이 구현하고 캐릭터가 Cast하여 호출한다.
// ==================================================
/**
 *  
 */
UINTERFACE(MinimalAPI, NotBlueprintable)
class USideScrollingInteractable : public UInterface
{
	GENERATED_BODY()
};

/** 액터끼리 내부 구현을 몰라도 상호작용을 요청할 수 있게 하는 인터페이스. */
class ISideScrollingInteractable
{
	GENERATED_BODY()

public:
	/** 전달한 액터가 요청한 상호작용을 실행한다. */
	UFUNCTION(BlueprintCallable, Category = "Interactable")
	virtual void Interaction(AActor* Interactor) = 0;
};
