// 파일 역할: 플레이어가 감지 볼륨에 진입하면 활성화 인터페이스를 구현한 액터 목록을 실행한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 플레이어가 들어왔을 때 지정 액터들의 활성화를 요청한다.
// 연결해서 읽기: Box overlap에서 플레이어 여부를 확인하고 ActorsToActivate를 ICombatActivatable로 Cast한다.
// 구분할 점: ActorsToActivate의 포인터는 이미 배치/참조된 액터다. 목록에 넣었다고 새 액터가 생성되지 않는다.
// 생성/소유 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "CombatActivationVolume.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "CombatActivatable.h"

// ==================================================
// 플레이어 진입과 액터 활성화
// Box overlap에서 플레이어 여부를 확인하고 ActorsToActivate를 ICombatActivatable로 Cast한다.
// ==================================================
// 기능: 생성자.
ACombatActivationVolume::ACombatActivationVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	// 박스 볼륨을 만든다.
	RootComponent = Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	check(Box);

	// 박스의 반크기를 설정한다.
	Box->SetBoxExtent(FVector(500.0f, 500.0f, 500.0f));

	// 동적 객체와 겹치는 기본 충돌 프로필을 지정한다.
	Box->SetCollisionProfileName(FName("OverlapAllDynamic"));

	// 겹침 시작 이벤트를 연결한다.
	Box->OnComponentBeginOverlap.AddDynamic(this, &ACombatActivationVolume::OnOverlap);
}

// 기능: 박스 볼륨의 겹침을 처리한다.
void ACombatActivationVolume::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                        const FHitResult& SweepResult)
{
	// 캐릭터가 볼륨에 들어왔는지 확인한다.
	ACharacter* PlayerCharacter = Cast<ACharacter>(OtherActor);

	if (PlayerCharacter)
	{
		// 플레이어가 조종하는 캐릭터인지 확인한다.
		if (PlayerCharacter->IsPlayerControlled())
		{
			// 활성화할 액터 목록을 순회한다.
			for (AActor* CurrentActor : ActorsToActivate)
			{
				// 참조 액터가 활성화 인터페이스를 구현했는지 확인한다.
				// 학습 포인트: 호출 계약: 목록의 액터가 활성화 인터페이스를 구현한 경우에만 활성화를 요청한다. 액터의 내부 동작은 구현체에 있다.
				if (ICombatActivatable* Activatable = Cast<ICombatActivatable>(CurrentActor))
				{
					Activatable->ActivateInteraction(PlayerCharacter);
				}
			}
		}
	}
}
