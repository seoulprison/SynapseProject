// 파일 역할: 전투 예제 적의 구성과 수명 관리. 공격·피해 구현은 기능별 cpp에 분리한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 적의 AI 공격·자체 체력·위험 기록·사망/착지 통지를 담당한다.
// 연결해서 읽기: AI 공격 작업이 이 적을 호출하고 적은 공격 완료·착지 delegate와 사망 multicast로 결과를 알린다.
// 구분할 점: 공격 완료 통지와 사망 통지는 서로 다른 delegate다. CurrentHP는 예제 내부 체력이다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "CombatEnemy.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CombatAIController.h"
#include "Components/WidgetComponent.h"
#include "Engine/DamageEvents.h"
#include "CombatLifeBar.h"
#include "TimerManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"

// ==================================================
// 적 구성과 체력 기본값
// AI 공격 작업이 이 적을 호출하고 적은 공격 완료·착지 delegate와 사망 multicast로 결과를 알린다.
// ==================================================
// 기능: 생성자.
ACombatEnemy::ACombatEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	// 공격 몽타주 종료 델리게이트에 함수를 연결한다.
	OnAttackMontageEnded.BindUObject(this, &ACombatEnemy::AttackMontageEnded);

	// 기본 AI 컨트롤러 클래스를 지정한다.
	AIControllerClass = ACombatAIController::StaticClass();

	// 맵 배치와 실행 중 생성 모두 AI 컨트롤러를 사용한다.
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// 컨트롤러의 좌우 회전을 몸에 직접 적용하지 않는다.
	bUseControllerRotationYaw = false;

	// 체력바를 만든다.
	LifeBar = CreateDefaultSubobject<UWidgetComponent>(TEXT("LifeBar"));
	LifeBar->SetupAttachment(RootComponent);

	// 충돌 캡슐 크기를 설정한다.
	GetCapsuleComponent()->SetCapsuleSize(35.0f, 90.0f);

	// 캐릭터 이동 속성을 설정한다.
	GetCharacterMovement()->bUseControllerDesiredRotation = true;

	// 현재 체력을 최대값으로 초기화한다.
	CurrentHP = MaxHP;
}

// 기능: 게임 실행 초기화.
// 학습 포인트: 초기화 순서 읽기: 이 함수의 HP 초기화와 Super::BeginPlay 순서를 그대로 따라가며 AI 시작 시점의 기본 체력을 확인한다.
void ACombatEnemy::BeginPlay()
{
	// 현재 체력을 최대값으로 초기화한다.
	CurrentHP = MaxHP;

	// 상태 트리가 올바른 값을 읽도록 BeginPlay 전에 체력을 채운다.
	Super::BeginPlay();

	// 위젯 컴포넌트에서 체력바 위젯을 얻는다.
	LifeBarWidget = Cast<UCombatLifeBar>(LifeBar->GetUserWidgetObject());
	check(LifeBarWidget);

	// 체력바를 가득 채운다.
	LifeBarWidget->SetLifePercentage(1.0f);
}

// 기능: 플레이 종료 시 정리한다.
void ACombatEnemy::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// 사망 타이머를 해제한다.
	GetWorld()->GetTimerManager().ClearTimer(DeathTimer);
}
