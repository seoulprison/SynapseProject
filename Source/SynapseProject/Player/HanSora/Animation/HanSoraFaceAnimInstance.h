// 파일 역할: 얼굴 애니메이션 프록시. 몸 포즈를 복사하고 눈·턱·눈썹·입꼬리 커브를 출력하여 메타휴먼 얼굴 후처리에
// 전달한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "HanSoraFaceAnimInstance.generated.h"

/** 메타휴먼의 후처리 RigLogic에 몸 동작과 얼굴 제어 값을 전달한다. */
// ConfigureAppearance가 Face 메시의 AnimInstance 클래스로 지정한다. cpp 프록시는 부모 몸 포즈와 표정 값을 결합한다.
// UAnimInstance는 UObject지만 FAnimInstanceProxy는 일반 C++ 객체라 수명 관리 방식이 다르다.
UCLASS()
class SYNAPSEPROJECT_API UHanSoraFaceAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	// ==================================================
	// 얼굴 평가 프록시 진입점
	// 몸 포즈 복사와 얼굴 커브 출력을 위한 프록시의 생성·제거를 재정의한다.
	// ==================================================
	// 엔진이 프록시 수명에 맞춰 두 override를 호출한다. 생성한 프록시는 반드시 짝 함수에서 제거한다.
	// 몸 포즈 복사와 얼굴 커브 출력을 담당하는 프록시를 생성한다.
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	// 생성한 얼굴 애니메이션 프록시를 삭제한다.
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};