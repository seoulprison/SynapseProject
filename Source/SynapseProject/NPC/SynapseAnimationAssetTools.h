// 파일 역할: 블루프린트·스켈레톤·리타깃 트랙·내비게이션·시험 입력을 다루는 보조 도구 모음. WITH_EDITOR 구간은 에디터
// 전용이며 변경 표시는 파일 저장과 다르다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를
// 확인할 수 있다. 학습 안내: 애니메이션·블루프린트·내비·시험 입력 보조 함수들을 제공하는 정적 함수 모음이다. 연결해서
// 읽기: 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다. 구분할 점:
// WITH_EDITOR 구간과 런타임 함수를 구분한다. MarkPackageDirty는 변경 표시이며 디스크 저장이 아니다. UE 타입 선언:
// UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다. UE 함수 선언: UFUNCTION은 함수의
// 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.

#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SynapseAnimationAssetTools.generated.h"

// ==================================================
// 애니메이션 보조 도구 선언과 스켈레톤 지정
// 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// ==================================================
UCLASS()
// 학습 포인트: 정적 함수 타입: UBlueprintFunctionLibrary를 상속하여 에디터/시험 보조 함수를 BP에 노출한다. NPC
// 인스턴스를 뜻하지 않는다.
class SYNAPSEPROJECT_API USynapseAnimationAssetTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor", meta = (DevelopmentOnly))
	// 에디터 도구: 애니메이션 블루프린트의 스켈레톤을 지정하고 변경 표시를 남긴다. 패키지 저장 자체는 별도 작업이다.
	static bool SetAnimationBlueprintSkeleton(UObject* Asset, class USkeleton* Skeleton);
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor", meta = (DevelopmentOnly))
	// 에디터 도구: 배치 액터를 블루프린트로 교체하되 외형의 월드 변환·이름·폴더·태그를 보존한다. 부모와 메시의 상대
	// 변환 차이도 보정한다.
	static class AActor* ReplacePlacedActor(class AActor* Previous, UObject* BlueprintAsset);
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor", meta = (DevelopmentOnly))
	// 읽기 도구: 블루프린트의 그래프·노드·핀 기본값과 연결을 문자열로 모은다. 그래프를 수정하지 않는다.
	static FString InspectBlueprintGraph(UObject* BlueprintAsset);
	// Gate the Han Sora sample sprint predicate during reload; preserves walk/run input.
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor", meta = (DevelopmentOnly))
	static bool ConfigureReloadSprintGate(UObject* BlueprintAsset);
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor", meta = (DevelopmentOnly))
	// 에디터 보정: 지정된 이동 모드 블루프린트 경로만 대상으로 함수 입력과 부모 호출의 미연결 핀을 연결한다. 성공한
	// 연결 수를 반환한다.
	static int32 RepairSampleMoverInputs(UObject* BlueprintAsset);
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor", meta = (DevelopmentOnly))
	// 에디터 보정: 기준 뼈 포즈의 크기를 애니메이션 트랙에 복원하고 골반 이동을 부모 크기로 보정한다. 원본 트랙
	// 데이터를 바꾸므로 별도 검증·저장이 필요하다.
	static bool RestoreRetargetBindScales(class UAnimSequence* Sequence, class USkeletalMesh* Mesh, FName PelvisBone);
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor", meta = (DevelopmentOnly))
	// 로컬 플레이어의 향상된 입력 서브시스템을 반환한다. 컨트롤러나 로컬 플레이어가 없으면 nullptr이다.
	static UObject* GetPlayerInputSubsystem(class APlayerController* PlayerController);
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor", meta = (DevelopmentOnly))
	// 에디터 시험 도구: 게임 실행 월드가 아닌 곳에 고정 크기의 내비게이션 범위를 생성하고 빌드를 요청한다.
	static AActor* AddReviewNavBounds(UObject* WorldContext);
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor", meta = (DevelopmentOnly))
	// 에디터 도구: 지정한 그래프·노드의 미연결 입력 핀 기본값만 변경한다. 이미 연결된 핀은 거절하고 저장 여부와 별개로
	// 변경 표시를 남긴다.
	static bool SetBlueprintInputDefault(UObject* BlueprintAsset, FName GraphName, FName NodeName, FName PinName,
	                                     const FString& Value);
	UFUNCTION(BlueprintCallable, Category = "Synapse|Editor", meta = (DevelopmentOnly))
	// 에디터 실행 시험: 유효한 게임 월드의 컨트롤러에 키 누름·해제 또는 축 입력을 모의 전달한다.
	static bool SendReviewKey(class APlayerController* PlayerController, FName KeyName, float Amount, bool bPressed);
};