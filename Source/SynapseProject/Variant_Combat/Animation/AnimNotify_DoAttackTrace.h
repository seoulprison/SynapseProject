// 파일 역할: 몽타주의 타격 시점에서 지정 뼈를 기준으로 충돌 검사를 요청한다. 피해 판정과 애니메이션 시점을 연결한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 몽타주의 타격 시점에 지정 뼈 기준 공격 검사를 요청한다.
// 연결해서 읽기: MeshComp의 Owner를 ICombatAttacker로 Cast하고 AttackBoneName을 전달한다.
// 구분할 점: Notify가 직접 피해를 계산하지 않는다. 실제 sweep와 ApplyDamage는 공격자 구현이 수행한다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_DoAttackTrace.generated.h"

// ==================================================
// 타격 검사 애니메이션 알림
// MeshComp의 Owner를 ICombatAttacker로 Cast하고 AttackBoneName을 전달한다.
// ==================================================
/** 피해 대상을 찾는 공격 충돌 검사를 요청하는 애니메이션 알림. */
UCLASS()
class UAnimNotify_DoAttackTrace : public UAnimNotify
{
	GENERATED_BODY()

protected:
	/** 공격 검사 시작점으로 사용할 뼈 이름. */
	UPROPERTY(EditAnywhere, Category = "Attack")
	FName AttackBoneName;

public:
	/** 애니메이션 알림을 실행한다. */
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	                    const FAnimNotifyEventReference& EventReference) override;

	/** 알림 이름을 반환한다. */
	virtual FString GetNotifyName_Implementation() const override;
};
