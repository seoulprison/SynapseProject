// 파일 역할: 횡스크롤 예제 NPC. 상호작용을 받으면 밀려나고 잠시 비활성화된 뒤 타이머로 복구한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 상호작용으로 발사되고 잠시 추가 상호작용을 차단하는 NPC다.
// 연결해서 읽기: ISideScrollingInteractable 호출로 LaunchCharacter한 뒤 타이머 콜백이 bDeactivated를 해제한다.
// 구분할 점: 비활성 플래그는 중복 상호작용 차단이다. NPC 객체를 삭제하거나 풀에 반납하는 처리로 읽지 않는다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SideScrollingInteractable.h"
#include "SideScrollingNPC.generated.h"

// ==================================================
// NPC 발사·상호작용 잠금과 복구
// ISideScrollingInteractable 호출로 LaunchCharacter한 뒤 타이머 콜백이 bDeactivated를 해제한다.
// ==================================================
/** AI 컨트롤러가 행동을 결정하는 플랫포밍 NPC. 다른 액터의 상호작용으로 일시 비활성화할 수 있다. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ASideScrollingNPC : public ACharacter, public ISideScrollingInteractable
{
	GENERATED_BODY()

protected:
	/** 상호작용 시 NPC에 적용할 수평 발사 속도. */
	UPROPERTY(EditAnywhere, Category = "NPC", meta = (ClampMin = 0, ClampMax = 10000, Units = "cm/s"))
	float LaunchImpulse = 500.0f;

	/** 상호작용 시 NPC에 적용할 수직 발사 속도. */
	UPROPERTY(EditAnywhere, Category = "NPC", meta = (ClampMin = 0, ClampMax = 10000, Units = "cm/s"))
	float LaunchVerticalImpulse = 500.0f;

	/** 상호작용 후 NPC가 비활성 상태로 머무는 시간. */
	UPROPERTY(EditAnywhere, Category = "NPC", meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float DeactivationTime = 3.0f;

public:
	/** 참이면 비활성 상태여서 추가 상호작용을 받지 않는다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	bool bDeactivated = false;

	/** NPC를 다시 활성화하는 타이머. */
	FTimerHandle DeactivationTimer;

public:
	/** 생성자. */
	ASideScrollingNPC();

public:
	/** 종료 시 정리. */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

public:
	// 상호작용 인터페이스 구현 시작.

	/** 다른 액터가 요청한 상호작용을 수행한다. */
	virtual void Interaction(AActor* Interactor) override;

	// 상호작용 인터페이스 구현 끝.

	/** NPC를 다시 활성화한다. */
	void ResetDeactivation();
};
