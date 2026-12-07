// 파일 역할: 전투 예제의 입력과 재생성 담당. 폰 제거 이벤트에 반응하여 체크포인트 변환으로 새 캐릭터를 생성하고 빙의한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제의 입력 매핑·터치 UI·체크포인트 재생성을 담당한다.
// 연결해서 읽기: 빙의한 Pawn의 제거 이벤트를 받고 CharacterClass로 새 캐릭터를 생성하여 Possess한다.
// 구분할 점: TSubclassOf는 생성할 클래스 참조이며 이미 생성된 캐릭터 포인터가 아니다. 재생성은 풀 재사용이 아니다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// 포인터 읽기: TObjectPtr<T>는 객체 참조를 감싼 타입이다. UPROPERTY와 함께 추적되며 .Get()은 T* 접근을 제공한다.
// 클래스/인스턴스 구분: TSubclassOf<T>는 T 계열의 생성 가능한 클래스 참조이고, T*는 생성된 객체의 주소를 가리킨다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는 부모/인터페이스와 시그니처가 맞는지 검사한다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CombatPlayerController.generated.h"

class UInputMappingContext;
class ACombatCharacter;

// ==================================================
// 전투 입력 매핑과 터치 UI
// 빙의한 Pawn의 제거 이벤트를 받고 CharacterClass로 새 캐릭터를 생성하여 Possess한다.
// ==================================================
/** 3인칭 전투용 플레이어 컨트롤러. 입력 매핑을 관리하고 조종 캐릭터가 제거되면 체크포인트에 다시 생성한다. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract, Config = "Game")
class ACombatPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	/** 이 플레이어의 입력 매핑 컨텍스트. */
	UPROPERTY(EditAnywhere, Category = "Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** 입력 매핑 컨텍스트 목록. */
	UPROPERTY(EditAnywhere, Category = "Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** 생성할 모바일 조작 위젯 클래스. */
	UPROPERTY(EditAnywhere, Category = "Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** 생성된 모바일 조작 위젯 참조. */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** 참이면 모바일이 아니어도 UMG 터치 조작 UI를 사용한다. */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** 조종하던 폰이 제거되면 다시 생성할 캐릭터 클래스. */
	UPROPERTY(EditAnywhere, Category = "Respawn")
	// 학습 포인트: 타입/값: ACombatCharacter 계열 클래스 참조다. 아직 월드에 존재하는 캐릭터 인스턴스의 포인터가 아니다.
	TSubclassOf<ACombatCharacter> CharacterClass;

	/** 캐릭터 재생성에 사용할 변환. 체크포인트에서 갱신할 수 있다. */
	FTransform RespawnTransform;

protected:
	/** 게임 실행 초기화. */
	virtual void BeginPlay() override;

	/** 입력 연결을 초기화한다. */
	virtual void SetupInputComponent() override;

	/** 조종할 폰을 초기화한다. */
	virtual void OnPossess(APawn* InPawn) override;

public:
	/** 캐릭터 재생성 변환을 갱신한다. */
	void SetRespawnTransform(const FTransform& NewRespawn);

protected:
	/** 조종하던 폰이 제거되면 호출된다. */
	UFUNCTION()
	void OnPawnDestroyed(AActor* DestroyedActor);

	/** UMG 터치 조작을 사용해야 하면 참을 반환한다. */
	bool ShouldUseTouchControls() const;
};
