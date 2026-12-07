// 파일 역할: 플레이어가 닿으면 게임 모드의 획득 수를 늘리고 중복 충돌을 끈다. 후속 효과와 제거는 블루프린트에 맡긴다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플레이어 획득을 횡스크롤 게임 모드에 전달한다.
// 연결해서 읽기: Sphere overlap에서 플레이어/게임 모드를 확인하고 ProcessPickup 후 충돌을 끄며 BP_OnPickedUp을 호출한다.
// 구분할 점: 획득 수 증가는 게임 모드, 효과와 제거는 BP 이벤트 영역이다. cpp가 Destroy를 직접 호출하지 않는다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "SideScrollingPickup.h"
#include "GameFramework/Character.h"
#include "SideScrollingGameMode.h"
#include "Components/SphereComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

// ==================================================
// 아이템 감지와 획득 전달
// Sphere overlap에서 플레이어/게임 모드를 확인하고 ProcessPickup 후 충돌을 끄며 BP_OnPickedUp을 호출한다.
// ==================================================
// 기능: 생성자.
ASideScrollingPickup::ASideScrollingPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	// 루트 컴포넌트를 만든다.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// 감지 구를 만든다.
	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Sphere->SetupAttachment(RootComponent);

	Sphere->SetSphereRadius(100.0f);

	Sphere->SetCollisionObjectType(ECC_WorldDynamic);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// 겹침 처리 함수를 연결한다.
	OnActorBeginOverlap.AddDynamic(this, &ASideScrollingPickup::BeginOverlap);
}

// 기능: 아이템 획득 충돌을 처리한다.
// 학습 포인트: 이벤트 흐름: 캐릭터/플레이어/게임 모드 확인 → 획득 수 처리 → 중복 충돌 끄기 → BP 효과 요청 순서다.
void ASideScrollingPickup::BeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	// 캐릭터와 충돌했는지 확인한다.
	if (ACharacter* OverlappedCharacter = Cast<ACharacter>(OtherActor))
	{
		// 플레이어 캐릭터인지 확인한다.
		if (OverlappedCharacter->IsPlayerControlled())
		{
			// 게임 모드를 얻는다.
			if (ASideScrollingGameMode* GM = Cast<ASideScrollingGameMode>(GetWorld()->GetAuthGameMode()))
			{
				// 게임 모드에 아이템 획득 처리를 요청한다.
				GM->ProcessPickup();

				// 중복 획득을 막기 위해 충돌을 끈다.
				SetActorEnableCollision(false);

				// 블루프린트 처리 함수를 호출한다. 아이템 제거도 이 함수가 담당한다.
				BP_OnPickedUp();
			}
		}
	}
}
