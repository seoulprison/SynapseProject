// 파일 역할: MetaHuman 전투 외형의 얼굴 뼈가 몸 애니메이션을 따라가도록 포즈 프록시를 제공한다.
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "SynapseMetaHumanFaceAnimInstance.generated.h"

/** Copy the combat body's neck/head pose while preserving unmapped facial bones. */
UCLASS(Transient)
class SYNAPSEPROJECT_API USynapseMetaHumanFaceAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};