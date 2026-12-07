// 파일 역할: 애니메이션 블루프린트의 스켈레톤 지정 도구. 그래프·리타깃·시험입력·내비는 기능별 cpp에 분리한다.
// 학습 안내: 애니메이션·블루프린트·내비·시험 입력 보조 함수들을 제공하는 정적 함수 모음이다.
// 연결해서 읽기: 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// 구분할 점: WITH_EDITOR 구간과 런타임 함수를 구분한다. MarkPackageDirty는 변경 표시이며 디스크 저장이 아니다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를
// 만들지 않는다.

#include "SynapseAnimationAssetTools.h"
#include "Animation/AnimBlueprint.h"

// ==================================================
// 애니메이션 보조 도구 선언과 스켈레톤 지정
// 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// ==================================================
// 기능: 에디터 도구: 애니메이션 블루프린트의 스켈레톤을 지정하고 변경 표시를 남긴다. 패키지 저장 자체는 별도 작업이다.
bool USynapseAnimationAssetTools::SetAnimationBlueprintSkeleton(UObject* Asset, USkeleton* Skeleton)
{
#if WITH_EDITOR
	if (UAnimBlueprint* Blueprint = Cast<UAnimBlueprint>(Asset))
	{
		Blueprint->Modify();
		Blueprint->bIsTemplate = false;
		Blueprint->TargetSkeleton = Skeleton;
		Blueprint->MarkPackageDirty();
		return Skeleton != nullptr;
	}
#endif
	return false;
}