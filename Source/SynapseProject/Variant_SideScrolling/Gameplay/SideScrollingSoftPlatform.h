// 파일 역할: 아래에서 통과할 수 있는 발판. 감지 박스 진입·이탈에 따라 캐릭터의 통과형 충돌 채널 응답을 바꾼다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 아래로 통과할 수 있는 발판의 충돌 전환 요청을 보낸다.
// 연결해서 읽기: 감지 Box 진입/종료에서 SideScrollingCharacter.SetSoftCollision을 호출한다.
// 구분할 점: 발판의 감지 이벤트와 캐릭터의 충돌 채널 응답 설정을 함께 읽어야 실제 전환 흐름이 보인다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SideScrollingSoftPlatform.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UBoxComponent;

// ==================================================
// 발판 감지와 통과 채널 전환
// 감지 Box 진입/종료에서 SideScrollingCharacter.SetSoftCollision을 호출한다.
// ==================================================
/** 아래에서 뛰어오르거나 아래로 내려갈 때 통과할 수 있는 횡스크롤 발판. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ASideScrollingSoftPlatform : public AActor
{
	GENERATED_BODY()

	/** 루트 컴포넌트. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USceneComponent* Root;

	/** 화면 표시와 물리 충돌을 담당하는 발판 메시. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* Mesh;

	/** 캐릭터가 발판 아래에 있을 때 통과형 충돌을 전환하는 감지 영역. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UBoxComponent* CollisionCheckBox;

public:
	/** 생성자. */
	ASideScrollingSoftPlatform();

protected:
	/** 통과형 발판 검사 박스의 겹침을 처리한다. */
	UFUNCTION()
	void OnSoftCollisionOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                            UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	                            const FHitResult& SweepResult);

	/** 겹침이 끝나면 통과형 충돌 상태를 복원한다. */
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;
};
