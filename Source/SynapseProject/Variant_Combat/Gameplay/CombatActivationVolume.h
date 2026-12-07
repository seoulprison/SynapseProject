// 파일 역할: 플레이어가 감지 볼륨에 진입하면 활성화 인터페이스를 구현한 액터 목록을 실행한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플레이어가 들어왔을 때 지정 액터들의 활성화를 요청한다.
// 연결해서 읽기: Box overlap에서 플레이어 여부를 확인하고 ActorsToActivate를 ICombatActivatable로 Cast한다.
// 구분할 점: ActorsToActivate의 포인터는 이미 배치/참조된 액터다. 목록에 넣었다고 새 액터가 생성되지 않는다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CombatActivationVolume.generated.h"

class UBoxComponent;

// ==================================================
// 플레이어 진입과 액터 활성화
// Box overlap에서 플레이어 여부를 확인하고 ActorsToActivate를 ICombatActivatable로 Cast한다.
// ==================================================
/** 플레이어 폰이 들어오면 지정한 액터 목록을 활성화하는 볼륨. */
UCLASS()
class ACombatActivationVolume : public AActor
{
	GENERATED_BODY()

	/** 충돌 박스 볼륨. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UBoxComponent* Box;

protected:
	/** 이 볼륨에 들어오면 활성화할 액터 목록. */
	UPROPERTY(EditAnywhere, Category = "Activation Volume")
	TArray<AActor*> ActorsToActivate;

public:
	/** 생성자. */
	ACombatActivationVolume();

protected:
	/** 박스 볼륨의 겹침을 처리한다. */
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	               UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	               const FHitResult& SweepResult);
};
