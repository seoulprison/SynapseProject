// 파일 역할: 몽타주의 특정 프레임에서 공격자 인터페이스에 다음 연속 공격 연결을 요청한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 몽타주의 알림 시점에 공격자의 다음 콤보 판정을 요청한다.
// 연결해서 읽기: MeshComp의 Owner를 ICombatAttacker로 Cast한 뒤 CheckCombo를 호출한다.
// 구분할 점: 같은 인터페이스 호출도 플레이어 입력 캐시와 적의 AI 콤보 구현에서 처리 방식이 다르다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "AnimNotify_CheckCombo.h"
#include "CombatAttacker.h"
#include "Components/SkeletalMeshComponent.h"

// ==================================================
// 콤보 연결 애니메이션 알림
// MeshComp의 Owner를 ICombatAttacker로 Cast한 뒤 CheckCombo를 호출한다.
// ==================================================
// 기능: 애니메이션 알림을 실행한다.
void UAnimNotify_CheckCombo::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                    const FAnimNotifyEventReference& EventReference)
{
	// 소유 액터가 공격자 인터페이스를 구현했는지 변환하여 확인한다.
	if (ICombatAttacker* AttackerInterface = Cast<ICombatAttacker>(MeshComp->GetOwner()))
	{
		// 액터에 연속 공격 연결 여부 검사를 요청한다.
		AttackerInterface->CheckCombo();
	}
}

// 기능: 알림 이름을 반환한다.
FString UAnimNotify_CheckCombo::GetNotifyName_Implementation() const
{
	return FString("Check Combo String");
}
