// 파일 역할: 아래에서 통과할 수 있는 발판. 감지 박스 진입·이탈에 따라 캐릭터의 통과형 충돌 채널 응답을 바꾼다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 아래로 통과할 수 있는 발판의 충돌 전환 요청을 보낸다.
// 연결해서 읽기: 감지 Box 진입/종료에서 SideScrollingCharacter.SetSoftCollision을 호출한다.
// 구분할 점: 발판의 감지 이벤트와 캐릭터의 충돌 채널 응답 설정을 함께 읽어야 실제 전환 흐름이 보인다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "SideScrollingSoftPlatform.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "SideScrollingCharacter.h"

// ==================================================
// 발판 감지와 통과 채널 전환
// 감지 Box 진입/종료에서 SideScrollingCharacter.SetSoftCollision을 호출한다.
// ==================================================
// 기능: 생성자.
ASideScrollingSoftPlatform::ASideScrollingSoftPlatform()
{
	PrimaryActorTick.bCanEverTick = true;

	// 루트 컴포넌트를 만든다.
	RootComponent = Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// 메시 컴포넌트를 만든다.
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);

	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetCollisionObjectType(ECC_WorldStatic);
	Mesh->SetCollisionResponseToAllChannels(ECR_Block);

	// 충돌 검사 박스를 만든다.
	CollisionCheckBox = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision Check Box"));
	CollisionCheckBox->SetupAttachment(Mesh);

	CollisionCheckBox->SetRelativeLocation(FVector(0.0f, 0.0f, -40.0f));
	CollisionCheckBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionCheckBox->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionCheckBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionCheckBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// 겹침 이벤트를 연결한다.
	CollisionCheckBox->OnComponentBeginOverlap.AddDynamic(
		this, &ASideScrollingSoftPlatform::OnSoftCollisionOverlap);
}

// 기능: 통과형 발판 검사 박스의 겹침을 처리한다.
void ASideScrollingSoftPlatform::OnSoftCollisionOverlap(UPrimitiveComponent* OverlappedComponent,
                                                        AActor* OtherActor, UPrimitiveComponent* OtherComp,
                                                        int32 OtherBodyIndex, bool bFromSweep,
                                                        const FHitResult& SweepResult)
{
	// 캐릭터가 겹쳤는지 확인한다.
	if (ASideScrollingCharacter* Char = Cast<ASideScrollingCharacter>(OtherActor))
	{
		// 통과형 발판 충돌 채널을 비활성화한다.
		Char->SetSoftCollision(true);
	}
}

// 기능: 겹침이 끝나면 통과형 충돌 상태를 복원한다.
void ASideScrollingSoftPlatform::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);

	// 캐릭터가 겹쳤는지 확인한다.
	if (ASideScrollingCharacter* Char = Cast<ASideScrollingCharacter>(OtherActor))
	{
		// 통과형 발판 충돌 채널을 활성화한다.
		Char->SetSoftCollision(false);
	}
}
