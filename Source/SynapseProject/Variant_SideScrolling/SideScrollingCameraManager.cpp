// 파일 역할: 횡스크롤 관찰 카메라. 수평 경계를 제한하고 높이 변화는 착지 예상과 보간으로 부드럽게 처리한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 시점의 고정 방향·높이 보간·경계 제한을 계산한다.
// 연결해서 읽기: UpdateViewTarget이 기존 Pawn을 읽고 참조 매개변수 OutVT의 POV를 갱신한다.
// 구분할 점: OutVT는 복사본이 아니라 호출자가 제공한 출력 대상이다. Pawn 포인터 조회는 캐릭터 생성이 아니다.
// 타입/주소 읽기: Cast<T>는 기존 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.


#include "SideScrollingCameraManager.h"
#include "GameFramework/Pawn.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"

// ==================================================
// 횡스크롤 시점 계산과 보간
// UpdateViewTarget이 기존 Pawn을 읽고 참조 매개변수 OutVT의 POV를 갱신한다.
// ==================================================
// 기능: 기본 관찰 대상 시점 계산을 재정의한다.
// 학습 포인트: 출력 참조: OutVT&는 호출자가 준 시점 데이터다. POV 멤버를 쓰면 호출자에게 새 카메라 결과가 전달된다.
void ASideScrollingCameraManager::UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime)
{
	// 카메라의 관찰 대상이 폰인지 확인한다.
	APawn* TargetPawn = Cast<APawn>(OutVT.Target);

	// 관찰 대상이 유효한지 확인한다.
	if (IsValid(TargetPawn))
	{
		// 관찰 시야각과 회전을 설정한다.
		OutVT.POV.Rotation = FRotator(0.0f, -90.0f, 0.0f);
		OutVT.POV.FOV = 65.0f;

		// 현재 위치를 저장한다.
		FVector CurrentActorLocation = OutVT.Target->GetActorLocation();

		// 현재 카메라 위치를 복사한다.
		FVector CurrentCameraLocation = GetCameraLocation();

		// 시야각을 이용해 대상과 유지할 카메라 거리를 계산한다.
		float CurrentY = CurrentZoom + CurrentActorLocation.Y;

		// 첫 갱신 시 초기 설정을 수행한다.
		if (bSetup)
		{
			// 초기 설정 표시를 해제한다.
			bSetup = false;

			// 카메라 시점을 초기화하고 반환한다.
			OutVT.POV.Location.X = CurrentActorLocation.X;
			OutVT.POV.Location.Y = CurrentY;
			OutVT.POV.Location.Z = CurrentActorLocation.Z + CameraZOffset;

			// 현재 카메라 높이를 저장한다.
			CurrentZ = OutVT.POV.Location.Z;

			// 이후 계산을 생략한다.
			return;
		}

		// 카메라 높이 갱신이 필요한지 확인한다.
		bool bZUpdate = false;

		// 캐릭터가 수직으로 움직이는지 확인한다.
		if (FMath::IsNearlyZero(TargetPawn->GetVelocity().Z))
		{
			// 높이 갱신 여부를 결정한다.
			bZUpdate = FMath::IsNearlyEqual(CurrentZ, CurrentCameraLocation.Z, 25.0f);
		}
		else
		{
			// 캐릭터 아래를 검사하여 높이 갱신이 필요한지 판단한다.
			FHitResult OutHit;

			const FVector End = CurrentActorLocation + FVector(0.0f, 0.0f, -1000.0f);

			FCollisionQueryParams QueryParams;
			QueryParams.AddIgnoredActor(TargetPawn);

			// 곧 바닥에 닿을 상황이 아닐 때만 높이를 갱신한다.
			bZUpdate = !GetWorld()->LineTraceSingleByChannel(
				OutHit, CurrentActorLocation, End, ECC_Visibility, QueryParams);
		}

		// 높이를 갱신해야 하는지 확인한다.
		if (bZUpdate)
		{
			// 액터 위치로부터 목표 높이를 정한다.
			CurrentZ = CurrentActorLocation.Z;
		}
		else
		{
			// 목표 높이에 충분히 가까워졌는지 확인한다.
			if (FMath::IsNearlyEqual(CurrentZ, CurrentActorLocation.Z, 100.0f))
			{
				// 액터 위치로부터 목표 높이를 정한다.
				CurrentZ = CurrentActorLocation.Z;
			}
			else
			{
				// 액터 높이를 향해 카메라 높이를 부드럽게 보간한다.
				CurrentZ = FMath::FInterpTo(CurrentZ, CurrentActorLocation.Z, DeltaTime, 2.0f);
			}
		}

		// 카메라 X 위치를 최소·최대 경계 안으로 제한한다.
		float CurrentX = FMath::Clamp(CurrentActorLocation.X, CameraXMinBounds, CameraXMaxBounds);

		// 새 카메라 위치로 보간하고 최종 시점에 반영한다.
		FVector TargetCameraLocation(CurrentX, CurrentY, CurrentZ);

		OutVT.POV.Location = FMath::VInterpTo(CurrentCameraLocation, TargetCameraLocation, DeltaTime, 2.0f);
	}
}
