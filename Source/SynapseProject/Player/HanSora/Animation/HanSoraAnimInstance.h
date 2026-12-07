// 파일 역할: 몸 애니메이션 프록시. 기존 그래프 또는 런타임 리타깃 결과에 손가락 쥐기 회전을 더한다. 평가 전에 게임
// 스레드에서 필요한 값을 복사한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할
// 수 있다.
#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "HanSoraAnimInstance.generated.h"

// SkeletalMeshComponent에 SetAnimInstanceClass로 지정되는 몸 AnimInstance다.
// 실제 포즈 계산 상태는 cpp 내부의 비 UObject 프록시에 두고, 에셋 참조는 반영된 멤버에 보관한다.
UCLASS(Blueprintable)
class SYNAPSEPROJECT_API UHanSoraAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	// ==================================================
	// 몸 애니메이션 설정과 조회
	// 반영된 리타게터 에셋과 현재 평가 상태 진단 함수를 공개한다.
	// ==================================================
	// 런타임 리타게터가 있으면 프록시가 리타깃 노드를 루트로 사용하며, 없으면 제작된 그래프를 평가한다.
	UPROPERTY(EditDefaultsOnly, Category = "Han Sora|Animation")
	TObjectPtr<class UIKRetargeter> RuntimeRetargeter;
	UFUNCTION(BlueprintPure, Category = "Han Sora|Verification")
	// 진단: 속도·손 쥐기·평가 횟수·뼈 데이터 상태를 문자열로 반환한다. 게임 스레드의 프록시를 조회한다.
	FString GetPlaybackDiagnostics();

protected:
	// ==================================================
	// 몸 프록시 생명주기
	// 엔진 생성·제거 진입점을 재정의해 cpp의 계산 프록시를 제공한다.
	// ==================================================
	// 엔진이 생성/제거할 때 호출하는 짝이다. FAnimInstanceProxy는 UObject가 아니어서 직접 new/delete한다.
	// 몸 포즈를 계산하는 사용자 정의 프록시를 생성한다.
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	// 생성한 몸 애니메이션 프록시를 삭제한다.
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};

UCLASS(Blueprintable)
class SYNAPSEPROJECT_API UHanSoraRetargetAnimInstance : public UHanSoraAnimInstance
{
	GENERATED_BODY()

public:
	// ==================================================
	// 파생 리타게터 기본 설정
	// 부모 계산을 상속하고 생성자가 기본 포즈 변환 에셋을 지정한다.
	// ==================================================
	// 부모 계산을 상속하고 생성자에서 RuntimeRetargeter의 기본 에셋만 지정한다.
	UHanSoraRetargetAnimInstance();
};