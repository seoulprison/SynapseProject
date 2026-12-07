// 파일 역할: 환경 쿼리에 첫 로컬 플레이어를 제공한다. 쿼리가 위치를 평가할 때 사용할 기준 대상이다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: EQS에 인덱스 0의 플레이어 Pawn을 기준 대상으로 제공한다.
// 연결해서 읽기: UGameplayStatics의 조회 결과를 Actor 컨텍스트로 전달한다.
// 구분할 점: 조회한 APawn*은 기존 월드 액터를 가리킨다. 함수가 그 Pawn의 수명을 직접 소유하지 않는다.


#include "EnvQueryContext_Player.h"
#include "Kismet/GameplayStatics.h"
#include "EnvironmentQuery/EnvQueryTypes.h"
#include "EnvironmentQuery/Items/EnvQueryItemType_Actor.h"
#include "GameFramework/Pawn.h"

// ==================================================
// EQS 플레이어 대상 제공
// UGameplayStatics의 조회 결과를 Actor 컨텍스트로 전달한다.
// ==================================================
// 기능: 환경 쿼리에서 사용할 기준 위치나 액터를 제공한다.
void UEnvQueryContext_Player::ProvideContext(
	FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const
{
	// 첫 로컬 플레이어의 폰을 얻는다.
	AActor* PlayerPawn = UGameplayStatics::GetPlayerPawn(QueryInstance.Owner.Get(), 0);
	check(PlayerPawn);

	// 액터 데이터를 쿼리 문맥에 추가한다.
	UEnvQueryItemType_Actor::SetContextHelper(ContextData, PlayerPawn);
}
