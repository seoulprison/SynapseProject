// 파일 역할: 인간 적의 이동/소총 상태에서 보행 포즈와 반동·조준·양손 위치 보정을 구성한다.
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "SynapseHumanRifleAnimInstance.generated.h"

// 소총 보행, 장착/재장전 슬롯, 조준과 반동, 왼손 그립을 한 포즈로 구성한다.
UCLASS(Transient)
class SYNAPSEPROJECT_API USynapseHumanRifleAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Human Enemy|Animation")
	FString GetLocomotionDiagnostics();

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
};