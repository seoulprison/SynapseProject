// 파일 역할: 환경 쿼리에 적의 마지막 위험 위치를 제공한다. 회피 위치 탐색 등이 사용할 기준 정보다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: EQS에 CombatEnemy가 마지막으로 기록한 위험 위치를 제공한다.
// 연결해서 읽기: QueryInstance의 소유 액터를 CombatEnemy로 Cast하고 VectorPoint 컨텍스트로 위치를 전달한다.
// 구분할 점: QueryInstance/ContextData는 참조 매개변수다. 적을 새로 생성하거나 위험을 판정하는 함수가 아니다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "Variant_Combat/AI/EnvQueryContext_Danger.h"
#include "Variant_Combat/AI/CombatEnemy.h"
#include "EnvironmentQuery/EnvQueryTypes.h"
#include "EnvironmentQuery/Items/EnvQueryItemType_Point.h"

// ==================================================
// EQS 위험 위치 제공
// QueryInstance의 소유 액터를 CombatEnemy로 Cast하고 VectorPoint 컨텍스트로 위치를 전달한다.
// ==================================================
// 기능: 환경 쿼리에서 사용할 기준 위치나 액터를 제공한다.
void UEnvQueryContext_Danger::ProvideContext(
	FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const
{
	// 쿼리를 요청한 적을 얻는다.
	if (ACombatEnemy* QuerierActor = Cast<ACombatEnemy>(QueryInstance.Owner.Get()))
	{
		// 마지막 위험 위치를 쿼리 문맥에 추가한다.
		UEnvQueryItemType_Point::SetContextHelper(ContextData, QuerierActor->GetLastDangerLocation());
	}
}
