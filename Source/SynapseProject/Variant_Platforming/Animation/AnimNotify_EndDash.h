// 파일 역할: 대시 몽타주의 알림 시점에 캐릭터의 대시 상태를 끝내도록 요청한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 애니메이션 알림 시점에 플랫폼 캐릭터의 대시를 끝낸다.
// 연결해서 읽기: MeshComp의 Owner를 PlatformingCharacter로 Cast하고 EndDash를 호출한다.
// 구분할 점: EndDash는 몽타주 종료 delegate에서도 호출된다. 알림은 별도 대시 상태를 보관하지 않는다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_EndDash.generated.h"

// ==================================================
// 대시 종료 애니메이션 알림
// MeshComp의 Owner를 PlatformingCharacter로 Cast하고 EndDash를 호출한다.
// ==================================================
/** 대시 애니메이션을 끝내고 조작을 복원하는 애니메이션 알림. */
UCLASS()
class UAnimNotify_EndDash : public UAnimNotify
{
	GENERATED_BODY()

public:
	/** 애니메이션 알림을 실행한다. */
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	                    const FAnimNotifyEventReference& EventReference) override;

	/** 알림 이름을 반환한다. */
	virtual FString GetNotifyName_Implementation() const override;
};
