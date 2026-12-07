// 파일 역할: 적을 한 명씩 생성하고 사망 후 다음 생성을 예약한다. 모든 횟수를 소진하면 지정한 액터들에 활성화를 요청한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 적을 한 번에 생성하고 사망 후 다음 생성 또는 소진 활성화를 예약한다.
// 연결해서 읽기: EnemyClass로 SpawnActor한 적의 OnEnemyDied를 구독하고 ActorsToActivateWhenDepleted에 활성화를 전달한다.
// 구분할 점: SpawnTimer는 예약 식별자다. 새 액터를 생성하는 흐름이며 ObjectPool의 획득·반납 구조가 아니다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.
// 생성 읽기: SpawnActor는 월드에 새 액터 인스턴스를 만든다. 반환 포인터를 받은 함수가 delete로 제거하는 구조가 아니다.
// 예약 읽기: SetTimer는 콜백을 나중에 실행하도록 등록한다. FTimerHandle은 예약 식별자이며 객체 주소나 소유 포인터가 아니다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "CombatEnemySpawner.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ArrowComponent.h"
#include "TimerManager.h"
#include "CombatEnemy.h"

// ==================================================
// 적 생성 지점 구성과 시작 예약
// EnemyClass로 SpawnActor한 적의 OnEnemyDied를 구독하고 ActorsToActivateWhenDepleted에 활성화를 전달한다.
// ==================================================
// 기능: 생성자.
ACombatEnemySpawner::ACombatEnemySpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	// 루트 컴포넌트를 만든다.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// 생성 위치 기준이 되는 캡슐을 만든다.
	SpawnCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Spawn Capsule"));
	SpawnCapsule->SetupAttachment(RootComponent);

	SpawnCapsule->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	SpawnCapsule->SetCapsuleSize(35.0f, 90.0f);
	SpawnCapsule->SetCollisionProfileName(FName("NoCollision"));

	SpawnDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("Spawn Direction"));
	SpawnDirection->SetupAttachment(RootComponent);
}

// 기능: 초기화.
void ACombatEnemySpawner::BeginPlay()
{
	Super::BeginPlay();

	// 적을 즉시 생성할지 확인한다.
	if (bShouldSpawnEnemiesImmediately)
	{
		// 첫 적 생성을 예약한다.
		GetWorld()->GetTimerManager().SetTimer(
			SpawnTimer, this, &ACombatEnemySpawner::SpawnEnemy, InitialSpawnDelay);
	}
}

// 기능: 종료 시 정리.
void ACombatEnemySpawner::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// 생성 타이머를 해제한다.
	GetWorld()->GetTimerManager().ClearTimer(SpawnTimer);
}

// ==================================================
// 적 생성·사망 구독과 다음 예약
// 새 적에 사망 이벤트를 연결하고 남은 횟수에 따라 다음 생성 또는 소진 활성화를 예약한다.
// ==================================================
// 기능: 적을 생성하고 해당 적의 사망 이벤트를 구독한다.
// 학습 포인트: 호출 주체: 첫 생성/재생성 타이머 또는 활성화 흐름이 호출한다. 새 적 생성 성공 후 사망 이벤트를 구독한다.
void ACombatEnemySpawner::SpawnEnemy()
{
	// 적 클래스가 유효한지 확인한다.
	if (IsValid(EnemyClass))
	{
		// 기준 캡슐의 위치·회전·크기로 적을 생성한다.
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		ACombatEnemy* SpawnedEnemy = GetWorld()->SpawnActor<ACombatEnemy>(
			EnemyClass, SpawnCapsule->GetComponentTransform(), SpawnParams);

		// 적이 성공적으로 생성되었는지 확인한다.
		if (SpawnedEnemy)
		{
			// 사망 이벤트를 구독한다.
			SpawnedEnemy->OnEnemyDied.AddDynamic(this, &ACombatEnemySpawner::OnEnemyDied);
		}
	}
}

// 기능: 생성한 적이 죽으면 호출된다.
// 학습 포인트: 통지 흐름: 생성 횟수를 감소시키고 남은 횟수에 따라 다음 SpawnEnemy 또는 SpawnerDepleted를 예약한다.
void ACombatEnemySpawner::OnEnemyDied()
{
	// 남은 생성 횟수를 줄인다.
	--SpawnCount;

	// 이번이 마지막으로 생성할 적인지 확인한다.
	if (SpawnCount <= 0)
	{
		// 모든 적 소진 후 활성화 알림을 예약한다.
		GetWorld()->GetTimerManager().SetTimer(
			SpawnTimer, this, &ACombatEnemySpawner::SpawnerDepleted, ActivationDelay);
		return;
	}

	// 다음 적 생성을 예약한다.
	GetWorld()->GetTimerManager().SetTimer(SpawnTimer, this, &ACombatEnemySpawner::SpawnEnemy, RespawnDelay);
}

// 기능: 마지막으로 생성한 적이 죽으면 호출된다.
void ACombatEnemySpawner::SpawnerDepleted()
{
	// 활성화할 액터 목록을 순회한다.
	for (AActor* CurrentActor : ActorsToActivateWhenDepleted)
	{
		// 활성화 가능한 인터페이스를 가진 액터인지 확인한다.
		if (ICombatActivatable* CombatActivatable = Cast<ICombatActivatable>(CurrentActor))
		{
			// 액터를 활성화한다.
			CombatActivatable->ActivateInteraction(this);
		}
	}
}

// ==================================================
// 외부 활성화 계약
// 토글/비활성화의 현재 빈 본문과 지연 모드에서 한 번만 시작하는 활성화 구현을 둔다.
// ==================================================
// 기능: 생성기의 활성 상태를 반전한다.
void ACombatEnemySpawner::ToggleInteraction(AActor* ActivationInstigator)
{
	// 현재는 구현이 비어 있는 자리다.
}

// 기능: 생성기를 활성화한다.
void ACombatEnemySpawner::ActivateInteraction(AActor* ActivationInstigator)
{
	// 지연 생성 설정에서 한 번만 활성화되도록 확인한다.
	if (bHasBeenActivated || bShouldSpawnEnemiesImmediately)
	{
		return;
	}

	// 활성화되었음을 기록한다.
	bHasBeenActivated = true;

	// 첫 적을 생성한다.
	SpawnEnemy();
}

// 기능: 생성기를 비활성화한다.
void ACombatEnemySpawner::DeactivateInteraction(AActor* ActivationInstigator)
{
	// 현재는 구현이 비어 있는 자리다.
}
