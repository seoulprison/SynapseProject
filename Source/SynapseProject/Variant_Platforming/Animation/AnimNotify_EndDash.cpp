// 파일 역할: 대시 몽타주의 알림 시점에 캐릭터의 대시 상태를 끝내도록 요청한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 애니메이션 알림 시점에 플랫폼 캐릭터의 대시를 끝낸다.
// 연결해서 읽기: MeshComp의 Owner를 PlatformingCharacter로 Cast하고 EndDash를 호출한다.
// 구분할 점: EndDash는 몽타주 종료 delegate에서도 호출된다. 알림은 별도 대시 상태를 보관하지 않는다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "AnimNotify_EndDash.h"
#include "PlatformingCharacter.h"
#include "Components/SkeletalMeshComponent.h"

// ==================================================
// 대시 종료 애니메이션 알림
// MeshComp의 Owner를 PlatformingCharacter로 Cast하고 EndDash를 호출한다.
// ==================================================
// 기능: 애니메이션 알림을 실행한다.
// 학습 포인트: 알림 흐름: MeshComp는 재생 중인 메시 참조이며 Owner를 Cast하여 해당 캐릭터의 EndDash를 호출한다.
void UAnimNotify_EndDash::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                 const FAnimNotifyEventReference& EventReference)
{
	// 소유 액터가 공격자 인터페이스를 구현했는지 변환하여 확인한다.
	if (APlatformingCharacter* PlatformingCharacter = Cast<APlatformingCharacter>(MeshComp->GetOwner()))
	{
		// 액터에 대시 종료를 요청한다.
		PlatformingCharacter->EndDash();
	}
}

// 기능: 알림 이름을 반환한다.
FString UAnimNotify_EndDash::GetNotifyName_Implementation() const
{
	return FString("End Dash");
}
