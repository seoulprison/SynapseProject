// 파일 역할: SideScrollingCharacter의 주변 상호작용과 충돌한 물리 객체 밀기.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 평면 이동·점프·아래 통과·상호작용을 구현한다.
// 연결해서 읽기: 카메라 컴포넌트, EnhancedInput, 벽/바닥 trace, 벽 점프 타이머, 상호작용 인터페이스를 연결한다.
// 구분할 점: SoftCollisionObjectType 응답을 바꾸는 SetSoftCollision과 bHasWallJumped 입력 잠금을 구분한다.
// 구현 읽기: 물리/상호작용 전용 cpp: 낙하 중 물리 액터에 충격을 주고 주변 sweep 결과의 인터페이스를 호출한다.
// 구현 읽기: FHitResult의 액터를 Cast한 인터페이스 포인터는 그 액터에 대한 일시 접근이며 새 인스턴스가 아니다.
// 수명/이벤트 읽기: Super:: 호출은 부모의 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "SideScrollingCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "InputActionValue.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Engine/World.h"
#include "SideScrollingInteractable.h"
#include "Kismet/KismetMathLibrary.h"
#include "TimerManager.h"

// ==================================================
// 낙하 중 물리 객체 밀기
// 카메라 컴포넌트, EnhancedInput, 벽/바닥 trace, 벽 점프 타이머, 상호작용 인터페이스를 연결한다.
// ==================================================
// 기능: 충돌을 처리한다.
void ASideScrollingCharacter::NotifyHit(class UPrimitiveComponent* MyComp, AActor* Other,
                                        class UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation,
                                        FVector HitNormal,
                                        FVector NormalImpulse, const FHitResult& Hit)
{
	Super::NotifyHit(MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit);

	// 낙하 중일 때만 밀어내는 충격량을 적용한다.
	if (!GetCharacterMovement()->IsFalling())
	{
		return;
	}

	// 충돌한 컴포넌트가 유효한지 확인한다.
	if (OtherComp)
	{
		// 움직일 수 있고 물리 시뮬레이션 중인 컴포넌트인지 확인한다.
		if (OtherComp->Mobility == EComponentMobility::Movable && OtherComp->IsSimulatingPhysics())
		{
			const FVector PushDir = FVector(ActionValueY > 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f);

			// 컴포넌트를 밀어낸다.
			OtherComp->AddImpulse(PushDir * JumpPushImpulse, NAME_None, true);
		}
	}
}

// ==================================================
// 주변 액터 상호작용 요청
// sphere sweep로 찾은 액터의 상호작용 계약에 요청자 this를 전달한다.
// ==================================================
// 기능: 조작 장치나 UI의 상호작용 입력을 처리한다.
// 학습 포인트: 입력 흐름: 주변 액터 sweep → ISideScrollingInteractable Cast → Interaction(this) 순서로 요청자를 전달한다.
void ASideScrollingCharacter::DoInteract()
{
	// 구 스윕으로 상호작용 가능한 객체를 찾는다.
	FHitResult OutHit;

	const FVector Start = GetActorLocation();
	const FVector End = Start + FVector(100.0f, 0.0f, 0.0f);

	FCollisionShape ColSphere;
	ColSphere.SetSphere(InteractionRadius);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	if (GetWorld()->SweepSingleByObjectType(
		OutHit, Start, End, FQuat::Identity, ObjectParams, ColSphere, QueryParams))
	{
		// 상호작용 가능한 객체에 닿았는지 확인한다.
		if (ISideScrollingInteractable* Interactable = Cast<ISideScrollingInteractable>(OutHit.GetActor()))
		{
			// 상호작용을 실행한다.
			Interactable->Interaction(this);
		}
	}
}
