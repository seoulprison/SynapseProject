// 파일 역할: 몽타주의 특정 프레임에서 공격자 인터페이스에 다음 연속 공격 연결을 요청한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 몽타주의 알림 시점에 공격자의 다음 콤보 판정을 요청한다.
// 연결해서 읽기: MeshComp의 Owner를 ICombatAttacker로 Cast한 뒤 CheckCombo를 호출한다.
// 구분할 점: 같은 인터페이스 호출도 플레이어 입력 캐시와 적의 AI 콤보 구현에서 처리 방식이 다르다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_CheckCombo.generated.h"

// ==================================================
// 콤보 연결 애니메이션 알림
// MeshComp의 Owner를 ICombatAttacker로 Cast한 뒤 CheckCombo를 호출한다.
// ==================================================
/** 연속 공격 연결 여부를 검사하는 애니메이션 알림. */
UCLASS()
class UAnimNotify_CheckCombo : public UAnimNotify
{
	GENERATED_BODY()

public:
	/** 애니메이션 알림을 실행한다. */
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	                    const FAnimNotifyEventReference& EventReference) override;

	/** 알림 이름을 반환한다. */
	virtual FString GetNotifyName_Implementation() const override;
};
