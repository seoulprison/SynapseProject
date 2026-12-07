// 파일 역할: 한 번 사용한 체크포인트를 기록하고 플레이어 컨트롤러의 다음 재생성 변환을 갱신한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 첫 진입 시 전투 플레이어의 재생성 위치를 갱신한다.
// 연결해서 읽기: 겹친 CombatCharacter의 CombatPlayerController에 SetRespawnTransform을 호출한다.
// 구분할 점: bCheckpointUsed가 중복 갱신을 막는다. 실제 재생성은 플레이어 컨트롤러가 처리한다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/BoxComponent.h"
#include "CombatCheckpointVolume.generated.h"

// ==================================================
// 체크포인트 진입과 재생성 위치
// 겹친 CombatCharacter의 CombatPlayerController에 SetRespawnTransform을 호출한다.
// ==================================================
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ACombatCheckpointVolume : public AActor
{
	GENERATED_BODY()

	/** 충돌 박스 볼륨. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Components, meta = (AllowPrivateAccess = "true"))
	UBoxComponent* Box;

public:
	/** 생성자. */
	ACombatCheckpointVolume();

protected:
	/** 사용 후 참으로 설정하여 같은 체크포인트가 다시 덮어쓰이지 않도록 한다. */
	bool bCheckpointUsed = false;

	/** 박스 볼륨의 겹침을 처리한다. */
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	               UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	               const FHitResult& SweepResult);
};
