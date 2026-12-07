// 파일 역할: 장애물 지형에서 파쿠르용 난간 변환을 읽고 캐릭터의 traversal 허용 조건을 제공한다.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SynapseTraversalLibrary.generated.h"

class UPrimitiveComponent;

/** 도시의 실제 충돌 표면을 샘플 파쿠르의 모서리 정보로 변환한다. 매 프레임 실행하지 않는다. */
UCLASS()
class SYNAPSEPROJECT_API USynapseTraversalLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// 맵 전체의 파쿠르 허용 여부. 일반 점프에는 영향을 주지 않는다.
	UFUNCTION(BlueprintPure, Category = "Synapse|Traversal", meta = (WorldContext = "WorldContextObject"))
	static bool IsTraversalAllowed(const UObject* WorldContextObject);

	// 샘플의 사용자 정의 구조체를 직접 C++ 에셋 타입으로 묶지 않도록 wildcard 참조를 사용한다.
	// BP는 이 결과 뒤에도 캡슐 여유 공간/착지/Chooser 검사를 그대로 실행한다.
	UFUNCTION(BlueprintCallable, CustomThunk, Category = "Synapse|Traversal",
	          meta = (CustomStructureParam = "TraversalTraceResultInOut"))
	static void GetGeometryLedgeTransforms(UPrimitiveComponent* HitComponent, FVector HitLocation,
	                                       FVector ActorLocation, UPARAM(ref) int32& TraversalTraceResultInOut);
	DECLARE_FUNCTION(execGetGeometryLedgeTransforms);
};