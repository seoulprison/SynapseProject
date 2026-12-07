// 파일 역할: 겹친 캐릭터에 점프와 수직 발사 속도를 적용하는 발판이다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 겹친 캐릭터를 위로 발사하는 점프 발판이다.
// 연결해서 읽기: Box overlap에서 ACharacter로 Cast한 뒤 Jump와 LaunchCharacter를 호출한다.
// 구분할 점: LaunchCharacter의 두 bool은 XY/Z 속도 덮어쓰기 선택이다. 새 캐릭터 생성 요청이 아니다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SideScrollingJumpPad.generated.h"

class UBoxComponent;

// ==================================================
// 발판 겹침과 수직 발사
// Box overlap에서 ACharacter로 Cast한 뒤 Jump와 LaunchCharacter를 호출한다.
// ==================================================
/** 캐릭터를 공중으로 띄우는 점프 발판. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ASideScrollingJumpPad : public AActor
{
	GENERATED_BODY()

	/** 점프 발판의 감지 박스. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UBoxComponent* Box;

protected:
	/** 발판을 사용할 때 캐릭터에 지정할 수직 속도. */
	UPROPERTY(EditAnywhere, Category = "Jump Pad", meta = (ClampMin = 0, ClampMax = 10000, Units = "cm/s"))
	float ZStrength = 1000.0f;

public:
	/** 생성자. */
	ASideScrollingJumpPad();

protected:
	UFUNCTION()
	void BeginOverlap(AActor* OverlappedActor, AActor* OtherActor);
};
