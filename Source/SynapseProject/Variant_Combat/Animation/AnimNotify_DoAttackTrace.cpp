// 파일 역할: 몽타주의 타격 시점에서 지정 뼈를 기준으로 충돌 검사를 요청한다. 피해 판정과 애니메이션 시점을 연결한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 몽타주의 타격 시점에 지정 뼈 기준 공격 검사를 요청한다.
// 연결해서 읽기: MeshComp의 Owner를 ICombatAttacker로 Cast하고 AttackBoneName을 전달한다.
// 구분할 점: Notify가 직접 피해를 계산하지 않는다. 실제 sweep와 ApplyDamage는 공격자 구현이 수행한다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "AnimNotify_DoAttackTrace.h"
#include "CombatAttacker.h"
#include "Components/SkeletalMeshComponent.h"

// ==================================================
// 타격 검사 애니메이션 알림
// MeshComp의 Owner를 ICombatAttacker로 Cast하고 AttackBoneName을 전달한다.
// ==================================================
// 기능: 애니메이션 알림을 실행한다.
void UAnimNotify_DoAttackTrace::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                       const FAnimNotifyEventReference& EventReference)
{
	// 소유 액터가 공격자 인터페이스를 구현했는지 변환하여 확인한다.
	if (ICombatAttacker* AttackerInterface = Cast<ICombatAttacker>(MeshComp->GetOwner()))
	{
		AttackerInterface->DoAttackTrace(AttackBoneName);
	}
}

// 기능: 알림 이름을 반환한다.
FString UAnimNotify_DoAttackTrace::GetNotifyName_Implementation() const
{
	return FString("Do Attack Trace");
}
