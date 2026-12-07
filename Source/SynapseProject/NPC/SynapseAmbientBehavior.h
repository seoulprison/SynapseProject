// 파일 역할: 주변 NPC의 대기·배회와 애니메이션 전환을 담당한다. 행동 컴포넌트는 선택을 하고 애니메이션 프록시는 블렌드
// 스택으로 포즈를 계산한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// 학습 안내: 주변 NPC의 대기·배회 컴포넌트, 애니메이션 인스턴스, NPC 액터를 함께 선언하는 계열이다.
// 연결해서 읽기: NPC가 행동 컴포넌트를 생성하고 일반 AIController로 이동한다. 애니메이션 프록시는 행동 결과를 읽어
// 포즈를 만든다. 구분할 점: 이 행동은 Tick와 시각 값으로 결정하며 StateTree나 FTimerManager로 예약하지 않는다. UE 타입
// 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다. UE 필드 선언: UPROPERTY가 붙은
// UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다. 포인터 읽기: TObjectPtr<T>는 객체
// 참조를 감싼 타입이다. UPROPERTY와 함께 추적되며 .Get()은 T* 접근을 제공한다. UE 함수 선언: UFUNCTION은 함수의
// 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다. C++ 상속 읽기: virtual은 실제 객체 타입의
// 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다. 전방 선언은 타입 이름만 알린다. 헤더의
// 포인터 선언만으로 대상 객체가 만들어지지는 않는다.

#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/Character.h"
#include "Interaction/SynapseInteractable.h"
#include "SynapseAmbientBehavior.generated.h"

class UAnimSequence;

// ==================================================
// 대기·배회 행동 설정과 실행
// NPC가 행동 컴포넌트를 생성하고 일반 AIController로 이동한다. 애니메이션 프록시는 행동 결과를 읽어 포즈를 만든다.
// ==================================================
UCLASS(ClassGroup = (Synapse), meta = (BlueprintSpawnableComponent))
// 학습 포인트: 책임 경계: UActorComponent인 행동은 소유 NPC의 결정을 담당한다. 캐릭터 이동과 애니메이션 포즈 자체는
// 다른 객체가 수행한다.
class SYNAPSEPROJECT_API USynapseAmbientBehavior : public UActorComponent
{
	GENERATED_BODY()

public:
	USynapseAmbientBehavior();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Animation")
	// 무작위로 선택할 대기 클립 목록. 비어 있으면 행동 갱신을 끈다.
	// 학습 포인트: 타입/소유: 배열 요소는 UAnimSequence 참조다. UPROPERTY가 GC에 참조를 알리며 컴포넌트가 클립 메모리를
	// delete하지 않는다.
	TArray<TObjectPtr<UAnimSequence>> IdleAnimations;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Animation")
	// 실제 속도가 있을 때 사용할 걷기 클립.
	TObjectPtr<UAnimSequence> WalkAnimation;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Animation")
	// 다음 행동 결정까지 기다릴 시간의 최소·최대 범위. 단위는 초다.
	FVector2D IdleSeconds = FVector2D(8, 18);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Animation")
	// 대기 클립 재생 속도의 무작위 범위. 1은 원래 속도다.
	FVector2D PlayRateRange = FVector2D(.94, 1.06);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Animation", meta = (ClampMin = "0.05"))
	// 대기·걷기 클립 사이를 섞는 전환 시간.
	float TransitionSeconds = .35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Behavior")
	// 배회 허용 여부. 거짓이면 현재 위치에서 대기한다.
	bool bEnableWandering = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Behavior", meta = (ClampMin = "0"))
	// 시작 위치를 중심으로 목적지를 고르는 반경. 단위는 cm다.
	float WanderRadius = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Behavior", meta = (ClampMin = "1"))
	// 배회 최대 이동 속도. 단위는 cm/s다.
	float WalkSpeed = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Behavior")
	// 난수 시작값. 0이면 소유 액터 경로의 해시를 사용해 NPC별 동작을 분산한다.
	int32 RandomSeed = 0;
	// ==================================================
	// 행동 결과와 실행 시각
	// 현재 클립·배회 상태·변경 번호와 초기화/Tick/일시 정지 및 내부 일정 데이터를 선언한다.
	// ==================================================
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Status")
	// 현재 선택된 대기 클립.
	// 학습 포인트: 값/주소: 현재 선택한 클립의 객체 참조를 보관한다. 클립 데이터를 복사한 새 UAnimSequence가 아니다.
	TObjectPtr<UAnimSequence> CurrentIdle;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Status")
	// 길찾기 이동 요청이 성공하여 배회 중인지 기록한다.
	bool bWandering = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Status")
	// 내비게이션 또는 도달 가능한 목적지를 찾지 못한 상태를 표시한다.
	bool bWaitingForNavMesh = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Status")
	// 선택한 대기 클립의 재생 속도.
	float CurrentPlayRate = 1.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Status")
	// 대기 클립 재생 시작 시각. 초기에는 NPC들이 동시에 같은 자세가 되지 않게 분산한다.
	float StartPosition = 0.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Status")
	// 대기 선택이 바뀔 때 증가하는 번호. 프록시가 새 전환을 감지하는 데 사용한다.
	int32 AnimationRevision = 0;
	UFUNCTION(BlueprintCallable, Category = "NPC|Behavior")
	// 대화 일시정지: 지정 시간까지 배회 판단을 멈추고 현재 길찾기 요청을 취소한다.
	void PauseForInteraction(float Seconds = 5.f);

protected:
	// 시작: 난수 시드와 배회 중심을 기록하고 스켈레톤이 맞는 메시들에 주변 행동 애니메이션 인스턴스를 연결한다.
	virtual void BeginPlay() override;
	// 행동 갱신: 대화 대기 → 이동 완료·시간 초과 확인 → 새 대기 선택 → 도달 가능한 무작위 지점으로 배회 요청 순으로
	// 처리한다.
	virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;

private:
	// 이 컴포넌트에서 사용하는 난수 흐름.
	FRandomStream Random;
	// 게임 시작 시 기록한 배회 중심 위치.
	FVector Home = FVector::ZeroVector;
	// 다음 행동 결정 시각, 이동 제한 시각, 대화 일시정지 종료 시각. 모두 게임 시간 기준이다.
	double NextDecision = 0, MoveDeadline = 0, PauseUntil = 0;
	// 대기 선택: 가능한 한 직전과 다른 클립을 고르고 속도·시작 위치·다음 결정 시각을 설정한다. 변경 번호로 애니메이션
	// 프록시에 새 선택을 알린다.
	void SelectIdle(bool bInitial = false);
};

// ==================================================
// 애니메이션 프록시 수명 계약
// UAnimInstance의 프록시 생성·해제 콜백을 제공한다.
// ==================================================
UCLASS(Transient, Blueprintable)
// 학습 포인트: 책임 경계: UAnimInstance 생명주기에 맞춰 별도 C++ 프록시를 만들어 애니메이션 평가를 제공한다.
class SYNAPSEPROJECT_API USynapseAmbientAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	// 애니메이션 계산용 프록시를 생성한다. 실제 포즈 평가와 전환은 프록시의 블렌드 스택에서 수행한다.
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	// 생성한 애니메이션 프록시를 삭제하여 수명을 마무리한다.
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};

// ==================================================
// 주변 NPC 구성과 상호작용 계약
// 캐릭터가 행동 컴포넌트를 참조하고 공통 상호작용 함수를 구현한다.
// ==================================================
UCLASS(Blueprintable)
// 학습 포인트: 상속/구성: ACharacter의 이동·메시·캡슐을 쓰고 ISynapseInteractable 계약을 구현한다. 행동은 컴포넌트로
// 구성한다.
class SYNAPSEPROJECT_API ASynapseAmbientNPC : public ACharacter, public ISynapseInteractable
{
	GENERATED_BODY()

public:
	ASynapseAmbientNPC();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	// 대기와 배회를 결정하는 행동 컴포넌트.
	// 학습 포인트: 참조/생성: 생성자의 CreateDefaultSubobject로 만든 소유 컴포넌트 참조다. 선언만으로 생성되지 않으므로
	// cpp 생성자를 함께 읽는다.
	TObjectPtr<USynapseAmbientBehavior> AmbientBehavior;
	// 유효한 다른 액터가 요청한 경우 상호작용을 허용한다.
	virtual bool CanInteract(AActor* InInteractor) const override;
	// 상호작용 시 배회를 5초간 멈추고 확인용 화면 메시지와 로그를 출력한다. 대사 순서 처리는 자식 대화 NPC가 확장한다.
	virtual bool Interact(AActor* InInteractor) override;
};