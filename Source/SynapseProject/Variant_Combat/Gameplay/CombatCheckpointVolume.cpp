// 파일 역할: 한 번 사용한 체크포인트를 기록하고 플레이어 컨트롤러의 다음 재생성 변환을 갱신한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 첫 진입 시 전투 플레이어의 재생성 위치를 갱신한다.
// 연결해서 읽기: 겹친 CombatCharacter의 CombatPlayerController에 SetRespawnTransform을 호출한다.
// 구분할 점: bCheckpointUsed가 중복 갱신을 막는다. 실제 재생성은 플레이어 컨트롤러가 처리한다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "CombatCheckpointVolume.h"
#include "CombatCharacter.h"
#include "CombatPlayerController.h"

// ==================================================
// 체크포인트 진입과 재생성 위치
// 겹친 CombatCharacter의 CombatPlayerController에 SetRespawnTransform을 호출한다.
// ==================================================
// 기능: 생성자.
ACombatCheckpointVolume::ACombatCheckpointVolume()
{
	// 박스 볼륨을 만든다.
	RootComponent = Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	check(Box);

	// 박스의 반크기를 설정한다.
	Box->SetBoxExtent(FVector(500.0f, 500.0f, 500.0f));

	// 동적 객체와 겹치는 기본 충돌 프로필을 지정한다.
	Box->SetCollisionProfileName(FName("OverlapAllDynamic"));

	// 겹침 시작 이벤트를 연결한다.
	Box->OnComponentBeginOverlap.AddDynamic(this, &ACombatCheckpointVolume::OnOverlap);
}

// 기능: 박스 볼륨의 겹침을 처리한다.
void ACombatCheckpointVolume::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                        const FHitResult& SweepResult)
{
	// 한 번만 사용하도록 확인한다.
	if (bCheckpointUsed)
	{
		return;
	}

	// 플레이어가 이 볼륨에 들어왔는지 확인한다.
	ACombatCharacter* PlayerCharacter = Cast<ACombatCharacter>(OtherActor);

	if (PlayerCharacter)
	{
		if (ACombatPlayerController* PC = Cast<ACombatPlayerController>(PlayerCharacter->GetController()))
		{
			// 체크포인트가 사용되었음을 기록한다.
			bCheckpointUsed = true;

			// 플레이어의 재생성 체크포인트를 갱신한다.
			PC->SetRespawnTransform(PlayerCharacter->GetActorTransform());
		}
	}
}
