// 파일 역할: UBlueprintFunctionLibrary의 에디터 도구. 없는 기본 StateTree를 생성하며 기존 에셋은 덮어쓰지 않는다.
// 학습 안내: UBlueprintFunctionLibrary의 에디터 도구. 없는 기본 StateTree를 생성하며 기존 에셋은 덮어쓰지 않는다.
// 함께 읽기: Docs/Study/07_Boss_StateTree_KO.md (실제 호출 흐름과 확인 문제).
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SynapseBossStateTreeTools.generated.h"

/** Editor bootstrap only. Existing trees are never overwritten. */
// ==================================================
// 에디터 트리 생성 진입점
// Blueprint 함수 라이브러리의 static 생성 도구를 공개한다.
// ==================================================
// [도구 클래스] Blueprint 함수 라이브러리의 static 함수다. 런타임 보스 판단을 수행하는 컨트롤러가 아니다.
// 구현의 WITH_EDITOR 분기와 기존 에셋 반환 조건을 읽어야 생성기가 무엇을 보장하는지 알 수 있다.
UCLASS()
class SYNAPSEPROJECT_API USynapseBossStateTreeTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor")
	static bool CreateDefaultBossStateTree();
};