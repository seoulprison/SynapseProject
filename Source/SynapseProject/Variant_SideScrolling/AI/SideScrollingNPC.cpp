// 파일 역할: 횡스크롤 예제 NPC. 상호작용을 받으면 밀려나고 잠시 비활성화된 뒤 타이머로 복구한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 상호작용으로 발사되고 잠시 추가 상호작용을 차단하는 NPC다.
// 연결해서 읽기: ISideScrollingInteractable 호출로 LaunchCharacter한 뒤 타이머 콜백이 bDeactivated를 해제한다.
// 구분할 점: 비활성 플래그는 중복 상호작용 차단이다. NPC 객체를 삭제하거나 풀에 반납하는 처리로 읽지 않는다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 예약 읽기: SetTimer는 콜백을 나중에 실행하도록 등록한다. FTimerHandle은 예약 식별자이며 객체 주소나 소유 포인터가 아니다.


#include "SideScrollingNPC.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

// ==================================================
// NPC 발사·상호작용 잠금과 복구
// ISideScrollingInteractable 호출로 LaunchCharacter한 뒤 타이머 콜백이 bDeactivated를 해제한다.
// ==================================================
// 기능: 생성자.
ASideScrollingNPC::ASideScrollingNPC()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCharacterMovement()->MaxWalkSpeed = 150.0f;
}

// 기능: 종료 시 정리.
void ASideScrollingNPC::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// 비활성화 타이머를 해제한다.
	GetWorld()->GetTimerManager().ClearTimer(DeactivationTimer);
}

// 기능: 다른 액터가 요청한 상호작용을 수행한다.
// 학습 포인트: 계약 실행: 요청자의 전방 방향을 읽어 발사하고 bDeactivated로 중복 입력을 막은 뒤 타이머로 복구한다.
void ASideScrollingNPC::Interaction(AActor* Interactor)
{
	// 이미 비활성 상태인 NPC라면 무시한다.
	if (bDeactivated)
	{
		return;
	}

	// 비활성 상태로 표시하여 중복 상호작용을 막는다.
	bDeactivated = true;

	// 캐릭터 이동을 즉시 멈춘다.
	GetCharacterMovement()->StopMovementImmediately();

	// 상호작용한 액터의 반대 방향으로 NPC를 발사한다.
	FVector LaunchVector = Interactor->GetActorForwardVector() * LaunchImpulse;
	LaunchVector.Y = 0.0f;
	LaunchVector.Z = LaunchVerticalImpulse;

	LaunchCharacter(LaunchVector, true, true);

	// 다시 활성화할 타이머를 예약한다.
	GetWorld()->GetTimerManager().SetTimer(
		DeactivationTimer, this, &ASideScrollingNPC::ResetDeactivation, DeactivationTime, false);
}

// 기능: NPC를 다시 활성화한다.
void ASideScrollingNPC::ResetDeactivation()
{
	// 비활성 상태 표시를 초기화한다.
	bDeactivated = false;
}
