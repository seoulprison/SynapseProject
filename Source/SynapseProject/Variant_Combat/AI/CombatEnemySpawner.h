// 파일 역할: 적을 한 명씩 생성하고 사망 후 다음 생성을 예약한다. 모든 횟수를 소진하면 지정한 액터들에 활성화를 요청한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 적을 한 번에 생성하고 사망 후 다음 생성 또는 소진 활성화를 예약한다.
// 연결해서 읽기: EnemyClass로 SpawnActor한 적의 OnEnemyDied를 구독하고 ActorsToActivateWhenDepleted에 활성화를 전달한다.
// 구분할 점: SpawnTimer는 예약 식별자다. 새 액터를 생성하는 흐름이며 ObjectPool의 획득·반납 구조가 아니다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// 클래스/인스턴스 구분: TSubclassOf<T>는 T 계열의 생성 가능한 클래스 참조이고, T*는 생성된 객체의 주소를 가리킨다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CombatActivatable.h"
#include "CombatEnemySpawner.generated.h"

class UCapsuleComponent;
class UArrowComponent;
class ACombatEnemy;

// ==================================================
// 적 생성 지점 구성과 시작 예약
// EnemyClass로 SpawnActor한 적의 OnEnemyDied를 구독하고 ActorsToActivateWhenDepleted에 활성화를 전달한다.
// ==================================================
/** 적을 한 명씩 생성하고 사망을 감시하는 액터. 적이 죽으면 다음 적을 만들며, 활성화 인터페이스로 원격 시작할 수 있다. 마지막 적이 죽으면 다른 활성화 가능 액터들을 실행한다. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ACombatEnemySpawner : public AActor, public ICombatActivatable
{
	GENERATED_BODY()

	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCapsuleComponent* SpawnCapsule;

	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UArrowComponent* SpawnDirection;

protected:
	/** 생성할 적 클래스. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner")
	// 학습 포인트: 클래스 참조: 생성할 적 타입이다. 생성된 적 주소는 SpawnEnemy의 SpawnActor 반환값에서 얻는다.
	TSubclassOf<ACombatEnemy> EnemyClass;

	/** 참이면 게임 시작 시 첫 적을 생성한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner")
	bool bShouldSpawnEnemiesImmediately = true;

	/** 게임 시작 후 첫 적 생성까지 기다릴 시간. */
	UPROPERTY(
		EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner", meta = (ClampMin = 0, ClampMax = 10))
	float InitialSpawnDelay = 5.0f;

	/** 생성할 적의 수. */
	UPROPERTY(
		EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner", meta = (ClampMin = 0, ClampMax = 100))
	int32 SpawnCount = 1;

	/** 현재 적이 죽은 뒤 다음 적 생성까지 기다릴 시간. */
	UPROPERTY(
		EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner", meta = (ClampMin = 0, ClampMax = 10))
	float RespawnDelay = 5.0f;

	/** 생성 횟수를 모두 소진한 뒤 액터 목록을 활성화하기까지의 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activation", meta = (ClampMin = 0, ClampMax = 10))
	float ActivationDelay = 1.0f;

	/** 마지막 적이 죽으면 활성화할 액터 목록. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activation")
	TArray<AActor*> ActorsToActivateWhenDepleted;

	/** 한 번만 활성화되도록 기록하는 값. */
	bool bHasBeenActivated = false;

	/** 적을 지연 생성하는 타이머. */
	FTimerHandle SpawnTimer;

public:
	/** 생성자. */
	ACombatEnemySpawner();

public:
	/** 초기화. */
	virtual void BeginPlay() override;

	/** 종료 시 정리. */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

protected:
	// ==================================================
	// 적 생성·사망·소진 콜백과 외부 요청
	// 생성/완료 예약 콜백과 활성화 인터페이스 구현을 선언한다.
	// ==================================================
	/** 적을 생성하고 해당 적의 사망 이벤트를 구독한다. */
	void SpawnEnemy();

	/** 생성한 적이 죽으면 호출된다. */
	UFUNCTION()
	void OnEnemyDied();

	/** 마지막으로 생성한 적이 죽으면 호출된다. */
	void SpawnerDepleted();

public:
	// 전투 활성화 인터페이스 구현 시작.

	/** 생성기의 활성 상태를 반전한다. */
	UFUNCTION(BlueprintCallable, Category = "Activatable")
	virtual void ToggleInteraction(AActor* ActivationInstigator) override;

	/** 생성기를 활성화한다. */
	UFUNCTION(BlueprintCallable, Category = "Activatable")
	virtual void ActivateInteraction(AActor* ActivationInstigator) override;

	/** 생성기를 비활성화한다. */
	UFUNCTION(BlueprintCallable, Category = "Activatable")
	virtual void DeactivateInteraction(AActor* ActivationInstigator) override;

	// 활성화 인터페이스 구현 끝.
};
