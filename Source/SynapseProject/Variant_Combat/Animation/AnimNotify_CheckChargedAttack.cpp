// 파일 역할: 몽타주의 특정 프레임에서 공격자 인터페이스에 차지 유지 여부 검사를 요청한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 몽타주의 알림 시점에 공격자의 차지 판정을 요청한다.
// 연결해서 읽기: MeshComp의 Owner를 ICombatAttacker로 Cast한 뒤 CheckChargedAttack을 호출한다.
// 구분할 점: 알림은 요청 시점을 연결한다. 플레이어/적의 차지 규칙은 각각의 공격자 구현에 있다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "AnimNotify_CheckChargedAttack.h"
#include "CombatAttacker.h"
#include "Components/SkeletalMeshComponent.h"

// ==================================================
// 차지 검사 애니메이션 알림
// MeshComp의 Owner를 ICombatAttacker로 Cast한 뒤 CheckChargedAttack을 호출한다.
// ==================================================
// 기능: 애니메이션 알림을 실행한다.
void UAnimNotify_CheckChargedAttack::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                            const FAnimNotifyEventReference& EventReference)
{
	// 소유 액터가 공격자 인터페이스를 구현했는지 변환하여 확인한다.
	if (ICombatAttacker* AttackerInterface = Cast<ICombatAttacker>(MeshComp->GetOwner()))
	{
		// 액터에 차지 공격 반복 여부 검사를 요청한다.
		AttackerInterface->CheckChargedAttack();
	}
}

// 기능: 알림 이름을 반환한다.
FString UAnimNotify_CheckChargedAttack::GetNotifyName_Implementation() const
{
	return FString("Check Charged Attack");
}
