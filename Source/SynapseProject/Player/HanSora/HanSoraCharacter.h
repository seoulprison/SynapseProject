// 파일 역할: 공통 플레이어에 한소라 외형·리타깃 몸·얼굴 표정·손 쥐기와 관찰 카메라를 추가한다. 외부 이동 예제를 쓰는
// 경우 자체 이동 입력 일부를 생략한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를
// 확인할 수 있다.
#pragma once
#include "CoreMinimal.h"
#include "Player/SynapseProjectCharacter.h"
#include "HanSoraCharacter.generated.h"

// 표정 선택용 enum 값이다. 실제 강도는 Appearance.cpp의 Tick이 보간하고 얼굴 프록시가 읽는다.
UENUM(BlueprintType)
enum class EHanSoraExpression : uint8
{
	Neutral,
	Tense,
	Resolve
};

// 부모의 권총·상호작용·체력 기능을 사용하고 외형/피격 연출을 덧붙인다.
// Blueprintable은 파생 BP를 만들 수 있다는 의미이며 BP 내부 로직을 여기서 확인했다는 뜻은 아니다.
UCLASS(Blueprintable)
class SYNAPSEPROJECT_API AHanSoraCharacter : public ASynapseProjectCharacter
{
	GENERATED_BODY()

public:
	// ── 생성과 사망/피격 연출 에셋 ──
	// UPROPERTY의 TObjectPtr는 UObject 에셋 참조를 추적한다. 배열의 각 원소도 반영된 에셋 참조다.
	AHanSoraCharacter();
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Han Sora|Audio")
	TObjectPtr<class USoundBase> HitImpactSound;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Han Sora|Audio", meta = (ClampMin = "0.0"))
	float HitImpactVolume = 1.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Han Sora|Audio")
	TArray<TObjectPtr<class USoundBase>> HurtVoices;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Han Sora|Audio", meta = (ClampMin = "0.0"))
	float HurtVoiceVolume = 1.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Han Sora|Audio")
	TObjectPtr<class USoundBase> DeathVoice;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Han Sora|Audio", meta = (ClampMin = "0.0"))
	float DeathVoiceVolume = 1.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Han Sora|Animation")
	TObjectPtr<class UAnimSequence> DeathAnimation;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Han Sora|Animation")
	// 외부 이동 예제 사용 여부. 참이면 기본 이동 키 중복 연결을 피하고 리타깃 몸을 포즈 기준으로 삼는다.
	bool bUseGameAnimationSample = false;
	// ── 숨겨진 포즈 공급 메시와 외형 자식 액터 ──
	// 컴포넌트는 생성자가 만든다. Appearance가 관리하는 자식 액터는 ConfigureAppearance에서 조회한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Han Sora|Animation")
	// 원본 이동 포즈를 한소라 체형으로 변환하는 숨겨진 몸 메시.
	TObjectPtr<class USkeletalMeshComponent> RetargetedBody;
	// 생성 또는 에디터 재구성: 현재 설정에 맞게 외형 부착과 포즈 연결을 갱신한다.
	virtual void OnConstruction(const FTransform& Transform) override;
	// 표정 갱신: 자동 눈 깜빡임을 예약하고 사인 곡선으로 깜빡임 값을 만든다. 손과 표정 값은 보간하여 갑자기 바뀌지 않게
	// 한다.
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Han Sora|Appearance")
	// 화면에 보일 한소라 외형 자식 액터를 담는 컴포넌트.
	TObjectPtr<class UChildActorComponent> Appearance;
	// ── 프록시가 읽는 표정 값과 입력이 설정하는 목표 ──
	// GetFaceControl은 얼굴 프록시가 호출한다. BlueprintCallable 함수의 실제 BP 호출 여부는 별도 그래프 확인이
	// 필요하다.
	UFUNCTION(BlueprintPure, Category = "Han Sora|Face")
	// 얼굴 제어 조회: 이름에 해당하는 현재 표정 값을 반환한다. 알 수 없는 이름은 0을 반환한다.
	float GetFaceControl(FName Control) const;
	UFUNCTION(BlueprintCallable, Category = "Han Sora|Face")
	// 표정 종류를 기록한다. 실제 눈썹·입꼬리 수치는 다음 Tick들에서 목표까지 보간된다.
	void SetExpression(EHanSoraExpression NewExpression);
	UFUNCTION(BlueprintCallable, Category = "Han Sora|Hands")
	// 손 쥐기 목표를 0~1로 제한한다. 실제 적용 값은 Tick에서 부드럽게 따라간다.
	void SetHandGrip(float Amount);
	UFUNCTION(BlueprintCallable, Category = "Han Sora|Face")
	// 눈 깜빡임 시계를 초기화하고 0.22초짜리 깜빡임을 시작한다.
	void Blink();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Han Sora|Face", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	// 입 벌림 강도. 0은 닫힘, 1은 최대이며 얼굴 커브로 전달한다.
	float MouthOpen = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Han Sora|Face")
	// 참이면 일정 간격으로 자동 눈 깜빡임을 시작한다.
	bool bAutomaticBlink = true;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Han Sora|Face")
	// 현재 목표 표정 종류. 실제 표정 수치는 매 프레임 보간된다.
	EHanSoraExpression Expression = EHanSoraExpression::Neutral;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Han Sora|Hands")
	// 현재 적용되는 손 쥐기 강도. 목표값과 별도로 저장하여 부드럽게 변하도록 한다.
	float HandGrip = 0.f;

protected:
	// ── 부모 생명주기 확장과 체력 델리게이트 수신 ──
	// 부모도 OnDied를 구독한다. 공통 이동 정리와 이 클래스의 음성/애니메이션 연출은 서로 다른 수신 함수다.
	// 시작: 외형의 포즈 연결을 설정하고 예제 이동 사용 시 기본 추적 카메라만 활성화한다.
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	UFUNCTION()
	void HandleHitImpact(float PreviousHealth, float CurrentHealth, float MaxHealth);
	UFUNCTION()
	void PlayDeathAnimation();

	virtual bool UsesExternalLocomotionInput() const override { return bUseGameAnimationSample; }

	// 입력 연결: 부모 조작에 표정·손 쥐기·관찰 카메라 키를 추가한다. 자체 달리기는 외부 예제 이동을 사용하지 않을 때만
	// 연결한다.
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	// ── 프레임 간 보관하는 연출 상태 ──
	bool bDeathAnimationStarted = false;
	// 재생 중인 오디오를 약하게 관찰한다. 수명을 연장하지 않고 IsValid/IsPlaying 검사 후 정리한다.
	TArray<TWeakObjectPtr<class UAudioComponent>> ActiveHurtVoices;
	// 손 쥐기 목표, 자동 깜빡임 누적 시간, 현재 깜빡임 남은 시간.
	float GripTarget = 0.f, BlinkClock = 0.f, BlinkRemaining = 0.f;
	// 눈썹 내림·올림, 찡그림·미소의 현재 보간 값.
	float BrowDown = 0.f, BrowRaise = 0.f, Frown = 0.f, Smile = 0.f;
	// 현재 눈 감김 강도. 사인 곡선으로 부드럽게 닫았다가 연다.
	float BlinkAmount = 0.f;
	// 외형 연결: 이동 방식에 따라 기준 메시를 선택하고 몸·얼굴·나머지 부위의 포즈 공급 방식을 설정한다. 갱신 선행
	// 조건으로 포즈 계산 순서를 맞춘다.
	void ConfigureAppearance();
	// 외형 관찰용 가까운 카메라를 사용 중인지 기록한다.
	bool bInspectCamera = false;
	// 자체 이동 모드의 달리기 입력: 최대 지상 속도를 420으로 바꾼다. 외부 이동 예제의 전력질주 설정을 바꾸는 함수는
	// 아니다.
	void SprintStart();
	// 자체 이동 모드의 달리기 해제: 최대 지상 속도를 180으로 복원한다.
	void SprintEnd();
	// 손 쥐기 목표를 1로 설정한다.
	void GripStart();
	// 손 쥐기 목표를 0으로 설정한다.
	void GripEnd();
	// 기본 표정 상태를 선택한다.
	void NeutralFace();
	// 긴장 표정 상태를 선택한다.
	void TenseFace();
	// 결의 표정 상태를 선택한다.
	void ResolveFace();
	// 입 벌림 값을 닫힘과 0.6 사이에서 전환한다.
	void ToggleMouth();
	// 외형 관찰 카메라 전환: 거리·오프셋·컨트롤러 회전을 바꾸어 얼굴 확인과 평소 시점 사이를 전환한다.
	void ToggleInspectCamera();
};