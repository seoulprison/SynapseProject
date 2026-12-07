// 파일 역할: 공용 체력 관리. 액터의 피해 이벤트를 받아 체력을 계산하고 체력 변경·사망 이벤트를 알린다. UI는 계산을 하지
// 않고 이벤트 결과를 표시한다. 프로젝트 설정의 설명 페이지에 저작권 고지를 입력한다.

#include "SynapseHealthComponent.h"
#include "GameFramework/Actor.h"

// ==================================================
// Initialization
// 피해·회복 이벤트로 동작하므로 매 프레임 체력을 다시 계산하지 않는다.
// ==================================================
// 역할: 컴포넌트의 기본 Tick 설정.
// 호출 시점: Unreal이 이 클래스의 객체/기본 객체를 구성할 때.
// 주의할 점: 캐릭터별 설정이 반영된 시작 체력은 BeginPlay에서 초기화한다.
USynapseHealthComponent::USynapseHealthComponent()
{
	// PrimaryComponentTick는 값 멤버다. 포인터가 아니므로 .으로 설정에 접근한다.
	PrimaryComponentTick.bCanEverTick = false;
}

void USynapseHealthComponent::ResetForReuse()
{
	const float Previous = CurrentHealth;
	MaxHealth = FMath::IsFinite(MaxHealth) ? FMath::Max(1.0f, MaxHealth) : 100.0f;
	CurrentHealth = MaxHealth;
	OnHealthChanged.Broadcast(Previous, CurrentHealth, MaxHealth);
}

// ==================================================
// Health Operations
// 잘못된 요청을 거절하고 체력 범위 안에서 실제 변화량을 계산한다.
// ==================================================
// 역할: 유효한 피해를 적용하고 결과를 구독자에게 알린다.
// 호출 주체: HandleOwnerDamage. BlueprintCallable이므로 Blueprint에서도 호출 가능하다.
// 입력: DamageAmount는 float 값 복사다. 포인터나 참조로 원본 변수를 받지 않는다.
// 출력: 실제 감소한 체력. 거절한 요청은 0이다.
// 주요 처리 흐름: 입력 검사 → 체력 감소 → 변화 알림 → 사망 전환 알림.
// 관련 클래스: 피해 이벤트를 보낸 Actor와 체력/사망 알림을 구독한 클래스.
float USynapseHealthComponent::ApplyDamage(float DamageAmount)
{
	// 직접 호출되는 피해도 엔진의 피해 허용 상태(컷씬 보호 등)를 따른다.
	if (const AActor* Owner = GetOwner(); Owner && !Owner->CanBeDamaged())
	{
		return 0.0f;
	}
	// NaN/무한대·0 이하 피해·이미 사망한 상태는 체력 계산에 넣지 않는다.
	if (!FMath::IsFinite(DamageAmount) || DamageAmount <= 0.0f || CurrentHealth <= 0.0f)
	{
		return 0.0f;
	}

	// 이전 값을 복사해 두어 실제 감소량과 생존→사망 전환을 계산한다.
	// 여기서 const는 지역 숫자 변수를 다시 대입하지 않게 한다.
	const float PreviousHealth = CurrentHealth;

	// 예: 체력 10에 피해 30을 요청해도 체력은 0, 실제 감소량은 10이다.
	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, MaxHealth);

	const float AppliedDamage = PreviousHealth - CurrentHealth;

	// 단순히 체력이 0인지만 보지 않고, 이번 피해로 사망했는지를 계산 시점에 기록한다.
	const bool bDiedFromThisDamage = PreviousHealth > 0.0f && CurrentHealth <= 0.0f;

	if (AppliedDamage > 0.0f)
	{
		// Broadcast는 연결된 수신 함수들을 호출한다. 이 컴포넌트가 HUD를 직접 그리지는 않는다.
		OnHealthChanged.Broadcast(PreviousHealth, CurrentHealth, MaxHealth);
	}

	if (bDiedFromThisDamage)
	{
		// 이후 피해는 위의 사망 상태 검사에서 거절되므로 같은 사망을 반복 통지하지 않는다.
		OnDied.Broadcast();
	}

	return AppliedDamage;
}

// 역할: 살아 있는 대상의 체력을 최대값까지 회복하고 실제 증가량을 반환한다.
// 호출 주체: 체력 아이템과 보스 땅굴의 정상 출현 완료 처리. Blueprint 호출도 가능하다.
// 입력: HealAmount는 요청한 회복량의 값 복사.
// 출력: 실제 회복량. 체력이 가득 찼거나 요청이 거절되면 0이다.
// 주요 처리 흐름: 입력/생존 검사 → 상한 적용 → 변화가 있을 때 알림.
// 주의할 점: 현재 코드에서는 사망한 대상을 부활시키지 않는다.
float USynapseHealthComponent::Heal(float HealAmount)
{
	if (!FMath::IsFinite(HealAmount) || HealAmount <= 0.0f || CurrentHealth <= 0.0f)
	{
		return 0.0f;
	}

	const float PreviousHealth = CurrentHealth;

	// 회복 아이템이 큰 수치를 주어도 MaxHealth를 넘지 않게 한다.
	CurrentHealth = FMath::Clamp(CurrentHealth + HealAmount, 0.0f, MaxHealth);

	const float ActualHealing = CurrentHealth - PreviousHealth;

	if (ActualHealing > 0.0f)
	{
		OnHealthChanged.Broadcast(PreviousHealth, CurrentHealth, MaxHealth);
	}

	return ActualHealing;
}

// ==================================================
// Gameplay Lifecycle
// 소유 액터의 플레이 시작·종료에 맞춰 체력과 이벤트 연결을 관리한다.
// ==================================================
// 역할: 최대/현재 체력을 초기화하고 소유 액터의 피해 이벤트를 구독한다.
// 호출 시점/주체: Unreal의 컴포넌트 플레이 시작 생명주기.
// 주요 처리 흐름: 부모 처리 → 최대 체력 검증 → 체력 채우기 → 피해 연결 → 초기 알림.
// 주의할 점: 초기 Broadcast는 그 순간 이미 연결된 수신자에게만 전달된다.
void USynapseHealthComponent::BeginPlay()
{
	// 현재 Super는 부모 UActorComponent다. 부모의 시작 처리도 이어서 실행한다.
	Super::BeginPlay();

	if (!FMath::IsFinite(MaxHealth))
	{
		MaxHealth = 100.0f;
	}

	// 에디터의 ClampMin만 믿지 않고 실행 시에도 최소 최대체력을 보장한다.
	MaxHealth = FMath::Max(MaxHealth, 1.0f);

	const float PreviousHealth = CurrentHealth;
	CurrentHealth = MaxHealth;

	// Owner의 실제 타입은 AActor*. 지역 변수에는 기존 소유 액터의 주소가 저장된다.
	// GetOwner는 새 액터를 만들거나 액터 전체를 복사하지 않는다.
	// 실제 액터와 이 컴포넌트는 Unreal이 관리하는 별도 객체이며, 체력 숫자는 이 컴포넌트 안에 있다.
	// Owner는 빌린 포인터다. 이 지역 변수 자체가 액터의 소유권/GC 생존을 확보하지 않는다.
	// if는 nullptr 여부를 확인한다. IsValid처럼 UObject의 추가 유효 상태까지 검사하는 것은 아니다.
	// Owner가 없을 때 ->로 접근하지 않도록 하며, 변수의 사용 범위는 이 if 문이다.
	if (AActor* Owner = GetOwner())
	{
		// Owner-> : 포인터가 가리키는 액터의 멤버에 접근.
		// OnTakeAnyDamage.AddDynamic : 액터 안의 Delegate 값 객체에는 .으로 접근.
		// this : 현재 USynapseHealthComponent 인스턴스를 가리키는 포인터.
		// &클래스::함수 : 연결할 멤버 함수를 지정한다. 객체 주소 연산이나 참조 변수 선언이 아니다.
		// AddDynamic은 즉시 피해를 처리하지 않고, this와 반영된 함수 이름을 수신자로 등록한다.
		// 동적 Delegate의 수신 객체 참조는 약한 참조다. 등록이 컴포넌트의 강한 GC 소유권은 아니다.
		Owner->OnTakeAnyDamage.AddDynamic(this, &USynapseHealthComponent::HandleOwnerDamage);
	}

	OnHealthChanged.Broadcast(PreviousHealth, CurrentHealth, MaxHealth);
}

// 역할: BeginPlay에서 등록한 피해 이벤트 수신을 해제한다.
// 호출 시점/주체: 액터 제거·월드 종료 등으로 이 컴포넌트의 플레이가 끝날 때 Unreal이 호출.
// 입력: EndPlayReason은 종료 이유 enum의 값 복사. const는 이 함수에서 다시 대입하지 않게 한다.
// 주의할 점: EndPlay는 즉시 메모리를 삭제하는 함수가 아니다. 여기서 Owner나 this를 delete하지 않는다.
void USynapseHealthComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AActor* Owner = GetOwner())
	{
		// 같은 수신 객체(this)와 같은 멤버 함수의 연결을 제거해 등록/해제 범위를 맞춘다.
		Owner->OnTakeAnyDamage.RemoveDynamic(this, &USynapseHealthComponent::HandleOwnerDamage);
	}

	Super::EndPlay(EndPlayReason);
}

// ==================================================
// Actor Damage Receiver
// Actor의 엔진 피해 알림을 이 컴포넌트의 공통 계산으로 전달한다.
// ==================================================
// 역할: 엔진 이벤트의 여러 인자 중 Damage를 ApplyDamage에 전달한다.
// 호출 주체: 소유 Actor의 OnTakeAnyDamage에 연결된 동적 Delegate.
// 입력: DamagedActor는 피해 대상, InstigatedBy는 가해 측 컨트롤러, DamageCauser는 피해 원인 액터.
// DamageType은 const UDamageType*: 이 포인터를 통한 피해 타입 객체 변경을 금지하며,
// 포인터 변수 자체가 고정됐다는 의미는 아니다. UObject 타입도 이 함수가 생성/소유하지 않는다.
// 포인터 인자들은 여기서 역참조하지 않는다. 실제 계산은 숫자 Damage만 사용한다.
// 출력: void. 호출한 ApplyDamage의 반환값은 여기서 사용하지 않고, 결과 알림은 그 함수가 방송한다.
void USynapseHealthComponent::HandleOwnerDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
                                                AController* InstigatedBy, AActor* DamageCauser)
{
	ApplyDamage(Damage);
}