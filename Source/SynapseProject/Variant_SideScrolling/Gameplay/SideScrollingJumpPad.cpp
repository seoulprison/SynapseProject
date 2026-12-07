// 파일 역할: 겹친 캐릭터에 점프와 수직 발사 속도를 적용하는 발판이다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 겹친 캐릭터를 위로 발사하는 점프 발판이다.
// 연결해서 읽기: Box overlap에서 ACharacter로 Cast한 뒤 Jump와 LaunchCharacter를 호출한다.
// 구분할 점: LaunchCharacter의 두 bool은 XY/Z 속도 덮어쓰기 선택이다. 새 캐릭터 생성 요청이 아니다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "SideScrollingJumpPad.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SceneComponent.h"

// ==================================================
// 발판 겹침과 수직 발사
// Box overlap에서 ACharacter로 Cast한 뒤 Jump와 LaunchCharacter를 호출한다.
// ==================================================
// 기능: 생성자.
ASideScrollingJumpPad::ASideScrollingJumpPad()
{
	PrimaryActorTick.bCanEverTick = false;

	// 루트 컴포넌트를 만든다.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// 감지 박스를 만든다.
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetupAttachment(RootComponent);

	// 감지 박스를 설정한다.
	Box->SetBoxExtent(FVector(115.0f, 90.0f, 20.0f), false);
	Box->SetRelativeLocation(FVector(0.0f, 0.0f, 16.0f));

	Box->SetCollisionObjectType(ECC_WorldDynamic);
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// 겹침 처리 함수를 연결한다.
	OnActorBeginOverlap.AddDynamic(this, &ASideScrollingJumpPad::BeginOverlap);
}

// 기능: 겹친 액터가 캐릭터이면 점프를 요청하고 발판의 수직 발사 속도로 덮어쓴다.
void ASideScrollingJumpPad::BeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	// 캐릭터와 겹쳤는지 확인한다.
	if (ACharacter* OverlappingCharacter = Cast<ACharacter>(OtherActor))
	{
		// 캐릭터에 점프를 요청한다.
		OverlappingCharacter->Jump();

		// 캐릭터를 발사하여 수직 속도를 덮어쓴다.
		FVector LaunchVelocity = FVector::UpVector * ZStrength;
		OverlappingCharacter->LaunchCharacter(LaunchVelocity, false, true);
	}
}
