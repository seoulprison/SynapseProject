// 파일 역할: 횡스크롤 관찰 카메라. 수평 경계를 제한하고 높이 변화는 착지 예상과 보간으로 부드럽게 처리한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 시점의 고정 방향·높이 보간·경계 제한을 계산한다.
// 연결해서 읽기: UpdateViewTarget이 기존 Pawn을 읽고 참조 매개변수 OutVT의 POV를 갱신한다.
// 구분할 점: OutVT는 복사본이 아니라 호출자가 제공한 출력 대상이다. Pawn 포인터 조회는 캐릭터 생성이 아니다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.


#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "SideScrollingCameraManager.generated.h"

// ==================================================
// 횡스크롤 시점 계산과 보간
// UpdateViewTarget이 기존 Pawn을 읽고 참조 매개변수 OutVT의 POV를 갱신한다.
// ==================================================
/** 부드러운 추적과 수평 이동 경계를 가진 횡스크롤 카메라. */
UCLASS()
class ASideScrollingCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

public:
	/** 기본 관찰 대상 시점 계산을 재정의한다. */
	virtual void UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime) override;

public:
	/** 관찰 대상과 유지하고 싶은 거리. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling Camera",
		meta = (ClampMin = 0, ClampMax = 10000, Units = "cm"))
	float CurrentZoom = 1000.0f;

	/** 관찰 대상 위쪽으로 시선을 올릴 높이. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling Camera",
		meta = (ClampMin = 0, ClampMax = 10000, Units = "cm"))
	float CameraZOffset = 100.0f;

	/** 월드 좌표 기준 카메라 이동 최소 경계. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling Camera",
		meta = (ClampMin = -100000, ClampMax = 100000, Units = "cm"))
	float CameraXMinBounds = -400.0f;

	/** 월드 좌표 기준 카메라 이동 최대 경계. */
	UPROPERTY(EditAnywhere, Category = "Side Scrolling Camera",
		meta = (ClampMin = -100000, ClampMax = 100000, Units = "cm"))
	float CameraXMaxBounds = 10000.0f;

protected:
	/** 마지막 카메라 높이. 필요한 경우에만 높이를 갱신한다. */
	float CurrentZ = 0.0f;

	/** 첫 갱신 시 카메라 초기 설정이 필요한지 나타낸다. */
	bool bSetup = true;
};
