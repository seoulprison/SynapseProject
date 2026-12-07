// 파일 역할: 환경 쿼리에 적의 마지막 위험 위치를 제공한다. 회피 위치 탐색 등이 사용할 기준 정보다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: EQS에 CombatEnemy가 마지막으로 기록한 위험 위치를 제공한다.
// 연결해서 읽기: QueryInstance의 소유 액터를 CombatEnemy로 Cast하고 VectorPoint 컨텍스트로 위치를 전달한다.
// 구분할 점: QueryInstance/ContextData는 참조 매개변수다. 적을 새로 생성하거나 위험을 판정하는 함수가 아니다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "EnvironmentQuery/EnvQueryContext.h"
#include "EnvQueryContext_Danger.generated.h"

// ==================================================
// EQS 위험 위치 제공
// QueryInstance의 소유 액터를 CombatEnemy로 Cast하고 VectorPoint 컨텍스트로 위치를 전달한다.
// ==================================================
/** 환경 쿼리에 적이 마지막으로 확인한 위험 위치를 제공한다. */
UCLASS()
class SYNAPSEPROJECT_API UEnvQueryContext_Danger : public UEnvQueryContext
{
	GENERATED_BODY()

public:
	/** 환경 쿼리에서 사용할 기준 위치나 액터를 제공한다. */
	virtual void ProvideContext(
		FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const override;
};
