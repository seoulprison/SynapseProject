// 파일 역할: 공용 체력 관리. 액터의 피해 이벤트를 받아 체력을 계산하고 체력 변경·사망 이벤트를 알린다. UI는 계산을 하지
// 않고 이벤트 결과를 표시한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수
// 있다. 프로젝트 설정의 설명 페이지에 저작권 고지를 입력한다.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
// UHT가 만드는 반영 코드다. 이 헤더의 마지막 #include로 두어야 한다.
#include "SynapseHealthComponent.generated.h"

// 아래 타입은 함수 인자의 포인터로만 사용한다. 여기서는 이름만 알리고,
// 실제 AActor의 멤버를 사용하는 .cpp에서 Actor.h를 포함한다.
class AActor;
class AController;
class UDamageType;

// ==================================================
// Health Event Types
// 체력 계산 결과를 다른 클래스에 알릴 이벤트 타입.
// ==================================================
// Dynamic: Blueprint에서도 연결 가능한 이벤트다.
// Multicast: HUD·피격 반응 등 여러 수신자가 같은 알림을 받을 수 있다.
// 여기서는 타입을 정의하며, 실제 이벤트 멤버는 클래스 안의 OnHealthChanged/OnDied다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSynapseOnHealthChanged, float, PreviousHealth, float, CurrentHealth,
                                               float, MaxHealth);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSynapseOnDied);

// 책임: 체력 계산과 알림. 피격 모션·사망 연출·HUD 그리기는 수신 클래스가 맡는다.
// 상속: UObject 계열의 UActorComponent. 월드에 독립 배치하는 AActor가 아니라 액터에 붙는 기능이다.
// 생성/소유: 플레이어·일반 적·보스가 CreateDefaultSubobject로 만들고 반영된 멤버로 참조한다.
// 수명: 소유 액터의 플레이 생명주기와 Unreal 객체 관리에 따른다. 여기서 new/delete하지 않는다.
// 관계: Actor의 OnTakeAnyDamage를 받고, OnHealthChanged/OnDied로 캐릭터·컨트롤러에 결과를 전달한다.
// UCLASS는 Unreal에 클래스를 등록하고, BlueprintSpawnableComponent는 에디터에서 추가할 수 있게 한다.
UCLASS(ClassGroup = (Synapse), meta = (BlueprintSpawnableComponent))
class SYNAPSEPROJECT_API USynapseHealthComponent : public UActorComponent
{
	// Unreal의 타입 정보·반영 기능과 Super 별칭 등을 위한 생성 코드를 연결한다.
	GENERATED_BODY()

public:
	// ==================================================
	// Initialization
	// 기본 Tick 설정. 시작 체력 초기화는 BeginPlay에서 수행한다.
	// ==================================================
	USynapseHealthComponent();

	// ==================================================
	// Health Operations
	// 피해·회복의 유효성 확인과 실제 변화량 계산.
	// ==================================================
	// UFUNCTION(BlueprintCallable): 현재 C++ 구현을 Blueprint에서도 호출할 수 있게 한다.
	// 요청한 피해량이 아니라 실제 줄어든 체력을 float 값으로 반환한다.
	UFUNCTION(BlueprintCallable, Category = "Health")
	float ApplyDamage(float DamageAmount);

	// 살아 있는 대상만 회복한다. 실제 증가한 체력을 반환하며 부활 기능은 없다.
	UFUNCTION(BlueprintCallable, Category = "Health")
	float Heal(float HealAmount);

	// 풀에서 재사용할 때만 호출한다. 일반 회복과 달리 사망한 객체도 초기 체력으로 되돌린다.
	void ResetForReuse();

	// ==================================================
	// Health Queries
	// 외부 클래스가 체력을 계산하지 않고 현재 결과를 조회하도록 한다.
	// ==================================================
	// BlueprintPure는 Blueprint에서 조회 노드로 사용하게 한다.
	// 함수 뒤 const는 이 함수에서 컴포넌트의 일반 멤버를 변경하지 않는다는 약속이다.
	// 반환되는 float는 값의 복사이므로 호출자가 원본 CurrentHealth를 직접 소유하지 않는다.
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	// 이 함수에는 UFUNCTION이 없다. 현재는 C++에서 사용하는 조회 함수다.
	float GetMaxHealth() const { return MaxHealth; }

	// ==================================================
	// Health Events
	// 결과만 전달한다. 어떤 화면·모션을 실행할지는 구독자가 결정한다.
	// ==================================================
	// UPROPERTY(BlueprintAssignable)는 Blueprint에서도 이 이벤트에 수신 함수를 연결하게 한다.
	// Delegate 자체는 이 컴포넌트에 들어 있는 값 멤버이며 별도 Actor가 아니다.
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FSynapseOnHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FSynapseOnDied OnDied;

	// HUD 등에 전달할 0~1 비율이다. 최대 체력으로 나누기 전에 0 이하를 방어한다.
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthRatio() const
	{
		if (MaxHealth <= 0.0f)
		{
			return 0.0f;
		}

		return FMath::Clamp(CurrentHealth / MaxHealth, 0.0f, 1.0f);
	}

protected:
	// ==================================================
	// Gameplay Lifecycle
	// 엔진의 플레이 시작·종료에 맞춰 피해 이벤트를 연결하고 해제한다.
	// ==================================================
	// virtual은 가상 함수임을 나타낸다. 여기서는 부모의 BeginPlay/EndPlay를 재정의한다.
	// override는 올바른 재정의인지 컴파일러가 확인하게 한다.
	// BeginPlay는 이 컴포넌트의 플레이 시작 훅이다. 생성자와 같은 시점이 아니다.
	virtual void BeginPlay() override;

	// EndPlay는 플레이 종료 훅이다. C++ 소멸자나 즉시 메모리 삭제를 뜻하지 않는다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// ==================================================
	// Health State
	// 각 컴포넌트 인스턴스에 저장되는 체력 숫자.
	// ==================================================
	// EditDefaultsOnly: 캐릭터별 컴포넌트 기본값으로 최대 체력을 설정한다.
	// ClampMin은 편집기 입력 제한이다. 실행 중 검증은 BeginPlay에서도 수행한다.
	// float는 UObject 포인터가 아니다. 이 UPROPERTY는 숫자의 반영·편집 정보이며 GC 객체 참조가 아니다.
	UPROPERTY(EditDefaultsOnly, Category = "Health", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	// VisibleInstanceOnly: 클래스 기본값이 아닌 인스턴스에서 현재 값을 읽기 전용으로 확인한다.
	// 실제 시작 체력은 BeginPlay에서 MaxHealth로 채운다.
	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	float CurrentHealth = 0.0f;

	// ==================================================
	// Actor Damage Receiver
	// 엔진 피해 이벤트의 인자 형식을 공통 체력 계산 함수에 연결한다.
	// ==================================================
	// 동적 Delegate가 함수 이름으로 호출할 수 있도록 UFUNCTION으로 반영한다.
	// UObject/Actor 포인터 인자들은 이벤트에서 빌려 받는다. 여기서 생성·삭제하지 않는다.
	UFUNCTION()
	void HandleOwnerDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy,
	                       AActor* DamageCauser);
};