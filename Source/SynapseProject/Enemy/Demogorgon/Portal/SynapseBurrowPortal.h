// 파일 역할: AActor를 상속하는 포탈 표현 액터. 보스가 생성/재사용하며 포탈 자체가 닫힘 완료 후 사용 가능 상태로
// 돌아간다. 학습 안내: AActor를 상속하는 포탈 표현 액터. 보스가 생성/재사용하며 포탈 자체가 닫힘 완료 후 사용 가능
// 상태로 돌아간다. 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SynapseBurrowPortal.generated.h"

class USkeletalMesh;
class USkeletalMeshComponent;
class UAnimSequence;

// ==================================================
// 포탈 표현 액터의 공개 동작과 상태
// 보스가 재사용할 포탈의 모션 요청과 파트/시간 값을 보관한다.
// ==================================================
// 보스와 독립된 포탈 외형. 보스가 숨겨져도 재생되며 충돌·길찾기에 영향을 주지 않는다.
// [생성과 반환] 보스 SpawnBurrowPortal이 SpawnActor로 만들거나 PortalPool에서 다시 꺼낸다.
// ReturnToPool은 Destroy 대신 숨김/가용 플래그를 바꾼다. 최종 Destroy는 보스 EndPlay가 요청한다.
UCLASS()
class SYNAPSEPROJECT_API ASynapseBurrowPortal : public AActor
{
	GENERATED_BODY()

public:
	ASynapseBurrowPortal();
	// 열림 동작의 종료 시점을 검사하는 매 프레임 함수.
	virtual void Tick(float DeltaSeconds) override;
	// 보스가 메시·클립·크기·방향을 전달하면 포탈 외형을 구성하고 열기 시작한다.
	void Initialize(const TArray<TObjectPtr<USkeletalMesh>>& Meshes, UAnimSequence* Open, UAnimSequence* Idle,
	                UAnimSequence* Exit, UAnimSequence* Close, float Scale, FRotator Rotation);
	// Meshes의 const &는 기존 에셋 배열을 복사 없이 읽는 참조다. Open 등은 기존 에셋의 주소다.
	// 여기서 만드는 것은 Parts의 메시 컴포넌트이며 에셋 자체를 new로 복제하지 않는다.
	// Duration초 동안 보스의 출현 동작과 맞춰 재생한다.
	void PlayExit(float Duration);
	// 닫힘 애니메이션을 재생한 뒤 풀로 반환한다.
	void ClosePortal();
	void ReturnToPool();
	bool IsAvailable() const { return bAvailable; }

private:
	void Play(UAnimSequence* Clip, bool bLoop, float Rate = 1.f);
	// UPROPERTY는 엔진이 객체 참조를 추적하도록 한다. Transient는 에셋 저장에서 제외한다.
	// 실제 표시 컴포넌트 목록이며 첫 항목이 나머지 메시의 뼈 포즈를 이끈다.
	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> Parts;
	// 열림 완료 후 반복할 대기 클립.
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> IdleClip;
	// 보스가 밖으로 나오는 동안 재생할 클립.
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> ExitClip;
	// 포탈 제거 전에 재생할 닫힘 클립.
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> CloseClip;
	// 열림 동작의 남은 시간(초). Tick에서 차감한다.
	float OpenRemaining = 0.f;
	// 열림 종료를 기다리는 중인지, 이미 닫기 요청을 받았는지 기록한다.
	bool bOpening = false;
	bool bClosing = false;
	bool bAvailable = false;
	float CloseRemaining = 0.f;
};