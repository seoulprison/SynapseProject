// 파일 역할: 환경 쿼리에 첫 로컬 플레이어를 제공한다. 쿼리가 위치를 평가할 때 사용할 기준 대상이다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: EQS에 인덱스 0의 플레이어 Pawn을 기준 대상으로 제공한다.
// 연결해서 읽기: UGameplayStatics의 조회 결과를 Actor 컨텍스트로 전달한다.
// 구분할 점: 조회한 APawn*은 기존 월드 액터를 가리킨다. 함수가 그 Pawn의 수명을 직접 소유하지 않는다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "EnvironmentQuery/EnvQueryContext.h"
#include "EnvQueryContext_Player.generated.h"

// ==================================================
// EQS 플레이어 대상 제공
// UGameplayStatics의 조회 결과를 Actor 컨텍스트로 전달한다.
// ==================================================
/** 환경 쿼리에 첫 로컬 플레이어를 기준 대상으로 제공한다. */
UCLASS()
class UEnvQueryContext_Player : public UEnvQueryContext
{
	GENERATED_BODY()

public:
	/** 환경 쿼리에서 사용할 기준 위치나 액터를 제공한다. */
	virtual void ProvideContext(
		FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const override;
};
