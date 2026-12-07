// 파일 역할: 아이템과 NPC를 주변 구체에서 찾고 장애물·인터페이스 조건을 검사한다. 안내 표시는 타이머, 실제 실행은 입력
// 시 요청으로 처리한다.
#include "SynapseInteractionComponent.h"

#include "SynapseInteractable.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Player/SynapseProjectCharacter.h"
#include "World/Interactables/SynapseInteractableActor.h"
#include "NPC/SynapseAmbientBehavior.h"

// ==================================================
// 컴포넌트 갱신 방식
// 프레임 Tick 대신 반복 타이머로 안내를 갱신하도록 기본 설정한다.
// ==================================================
// 기능: 생성자: 매 프레임 Tick을 끈다. 안내 표시는 BeginPlay에서 설정하는 타이머로 갱신한다.
USynapseInteractionComponent::USynapseInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// ==================================================
// 시선·주변 상호작용 대상 검색
// 생존·거리·장애물·인터페이스 조건으로 현재 요청 가능한 대상을 찾는다.
// ==================================================
// 기능: 대상 탐색: 주변 구체와 겹친 아이템/NPC 중 가려지지 않은 가장 가까운 대상을 선택한다. 다른 인터페이스 대상의
// 시선 탐색은 유지한다.
AActor* USynapseInteractionComponent::FindInteractionTarget() const

{
	APawn* OwningPawn = Cast<APawn>(GetOwner());
	// GetOwner는 컴포넌트가 속한 액터다. Cast는 타입을 확인하며 새 Pawn을 생성하거나 복제하지 않는다.
	UWorld* InteractionWorld = GetWorld();

	if (!IsValid(OwningPawn) || !InteractionWorld)
	{
		return nullptr;
	}

	const USynapseHealthComponent* HealthComponent = OwningPawn->FindComponentByClass<USynapseHealthComponent>();

	if (!IsValid(HealthComponent) || HealthComponent->GetCurrentHealth() <= 0.0f)
	{
		return nullptr;
	}

	APlayerController* OwningPlayercontroller = Cast<APlayerController>(OwningPawn->GetController());

	if (!IsValid(OwningPlayercontroller) || !OwningPlayercontroller->IsLocalController())
	{
		return nullptr;
	}

	// 주변 탐색 대상 이외의 인터페이스는 기존 화면 중앙 선택 방식을 유지한다.
	// [&]는 바깥 지역 변수들을 참조로 캡처한다. 람다는 이 함수 안에서 즉시 실행되고 외부에 저장되지 않는다.
	const auto FindAimedTarget = [&]() -> AActor*
	{
		// 1. 현재 카메라 위치와 방향 가져오기
		FVector ViewLocation;
		FRotator ViewRotation;

		OwningPlayercontroller->GetPlayerViewPoint(ViewLocation, ViewRotation);

		const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * TraceDistance;

		// 탐색할 때 자기 캐릭터는 제외
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SynapseInteraction), false, OwningPawn);

		// 2. 화면 중앙 방향에서 처음 막히는 물체 찾기
		FHitResult ViewHit;

		if (!InteractionWorld->LineTraceSingleByChannel(ViewHit, ViewLocation, TraceEnd, ECC_Visibility, QueryParams))
		{
			return nullptr;
		}

		AActor* TargetActor = ViewHit.GetActor();

		if (!IsValid(TargetActor))
		{
			return nullptr;
		}

		// 3. 캐릭터가 물체에 충분히 가까운지 확인
		const float DistanceSquared = FVector::DistSquared(OwningPawn->GetActorLocation(), ViewHit.ImpactPoint);

		if (DistanceSquared > FMath::Square(MaxInteractionDistance))
		{
			return nullptr;
		}

		// 4. 캐릭터와 물체 사이에 장애물이 있는지 확인
		FHitResult ObstructionHit;

		const bool bHasBlockingHit = InteractionWorld->LineTraceSingleByChannel(
		    ObstructionHit, OwningPawn->GetPawnViewLocation(), ViewHit.ImpactPoint, ECC_Visibility, QueryParams);
		if (bHasBlockingHit && ObstructionHit.GetActor() != TargetActor)
		{
			return nullptr;
		}

		// 5. 상호작용 인터페이스를 구현한 대상인지 확인
		// 인터페이스 포인터는 같은 TargetActor의 기능 구현에 접근한다. 별도의 상호작용 객체를 만드는 것이 아니다.
		ISynapseInteractable* Interactable = Cast<ISynapseInteractable>(TargetActor);

		if (!Interactable || !Interactable->CanInteract(OwningPawn))
		{
			return nullptr;
		}

		// 모든 조건을 통과한 대상을 반환한다.
		// 여기서는 실제 상호작용을 실행하지 않는다.
		return TargetActor;
	};

	AActor* AimedTarget = FindAimedTarget();
	if (IsValid(AimedTarget) && !AimedTarget->IsA<ASynapseInteractableActor>() &&
	    !AimedTarget->IsA<ASynapseAmbientNPC>())
	{
		return AimedTarget;
	}

	const ASynapseProjectCharacter* Character = Cast<ASynapseProjectCharacter>(OwningPawn);
	const USphereComponent* Sphere = Character ? Character->GetInteractionSphere() : nullptr;
	if (!IsValid(Sphere))
	{
		return AimedTarget;
	}

	// 겹침 이벤트 플래그에 의존하지 않고 현재 위치의 구체와 겹친 충돌을 직접 조회한다.
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SynapseNearbyInteraction), false, OwningPawn);
	InteractionWorld->OverlapMultiByObjectType(
	    Overlaps, Sphere->GetComponentLocation(), FQuat::Identity, FCollisionObjectQueryParams::AllObjects,
	    FCollisionShape::MakeSphere(Sphere->GetScaledSphereRadius()), QueryParams);

	AActor* NearestTarget = nullptr;
	float NearestDistanceSquared = TNumericLimits<float>::Max();
	// const &는 overlap 결과 원소를 복사 없이 읽는다. GetActor/GetComponent는 충돌한 기존 객체 포인터를 반환한다.
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		UPrimitiveComponent* TargetCollision = Overlap.GetComponent();
		if (!IsValid(Target) || !IsValid(TargetCollision))
		{
			continue;
		}
		const ASynapseAmbientNPC* NPC = Cast<ASynapseAmbientNPC>(Target);
		if (!Target->IsA<ASynapseInteractableActor>() && !NPC)
		{
			continue;
		}
		// NPC의 메시/안내 위젯 대신 실제 몸의 캡슐을 기준으로 거리와 가림을 검사한다.
		if (NPC && TargetCollision != NPC->GetCapsuleComponent())
		{
			continue;
		}
		ISynapseInteractable* Interactable = Cast<ISynapseInteractable>(Target);
		if (!Interactable || !Interactable->CanInteract(OwningPawn))
		{
			continue;
		}

		// 메시 피벗 대신 충돌 표면까지의 거리로 가장 가까운 물체를 고른다.
		FVector TargetPoint = TargetCollision->Bounds.Origin;
		FVector ClosestPoint;
		if (TargetCollision->GetClosestPointOnCollision(Sphere->GetComponentLocation(), ClosestPoint) > 0.0f)
		{
			TargetPoint = ClosestPoint;
		}
		const float DistanceSquared = FVector::DistSquared(Sphere->GetComponentLocation(), TargetPoint);
		if (NPC && DistanceSquared > FMath::Square(Sphere->GetScaledSphereRadius()))
		{
			continue;
		}
		if (DistanceSquared >= NearestDistanceSquared)
		{
			continue;
		}

		FHitResult ObstructionHit;
		if (InteractionWorld->LineTraceSingleByChannel(ObstructionHit, OwningPawn->GetPawnViewLocation(), TargetPoint,
		                                               ECC_Visibility, QueryParams) &&
		    ObstructionHit.GetActor() != Target)
		{
			continue;
		}
		NearestTarget = Target;
		NearestDistanceSquared = DistanceSquared;
	}
	return NearestTarget;
}

// ==================================================
// 선택 안내 전환
// 이전 약한 대상과 새 대상을 비교해 선택이 바뀔 때만 표시를 전달한다.
// ==================================================
// 기능: 안내 갱신: 선택 대상이 바뀔 때만 이전 안내를 숨기고 새 안내를 표시한다. 같은 대상의 위젯을 반복 초기화하지
// 않는다.
void USynapseInteractionComponent::UpdateInteractionPrompt()
{
	AActor* NewTarget = FindInteractionTarget();
	// 약한 참조를 다시 얻는다. 선택된 액터를 이 컴포넌트가 강하게 소유하지 않는다.
	AActor* PreviousTarget = CurrentPromptActor.Get();

	// 같은 대상이 선택되어 있으면 표시 상태를 건드리지 않는다.
	if (PreviousTarget == NewTarget)
	{
		return;
	}

	// 이전 대상의 안내를 숨긴다.
	if (ISynapseInteractable* PreviousInteractable = Cast<ISynapseInteractable>(PreviousTarget))
	{
		PreviousInteractable->SetInteractionPromptVisible(false);
	}

	// 새 대상을 기억한다.
	CurrentPromptActor = NewTarget;

	// 새 대상이 있다면 안내를 표시한다.
	if (ISynapseInteractable* NewInteractable = Cast<ISynapseInteractable>(NewTarget))
	{
		NewInteractable->SetInteractionPromptVisible(true);
	}
}

// ==================================================
// 입력 순간 실행 요청
// 현재 대상을 다시 검사한 뒤 실제 Interact 구현을 호출한다.
// ==================================================
// 기능: 상호작용 실행: 입력 순간 대상을 다시 검사한 뒤 인터페이스의 Interact를 호출하고 성공 여부를 반환한다.
bool USynapseInteractionComponent::TryInteract()
{
	AActor* TargetActor = FindInteractionTarget();

	if (!IsValid(TargetActor))
	{
		return false;
	}

	ISynapseInteractable* Interactable = Cast<ISynapseInteractable>(TargetActor);

	APawn* OwningPawn = Cast<APawn>(GetOwner());

	if (!Interactable || !IsValid(OwningPawn))
	{
		return false;
	}

	// 대상의 override로 가상 호출된다. 회복 아이템·무기 아이템·NPC마다 처리 내용이 다르다.
	return Interactable->Interact(OwningPawn);
}

// ==================================================
// 안내 타이머 시작과 종료
// 반복 예약을 연결하고 종료 시 예약·기존 안내·약한 참조를 정리한다.
// ==================================================
// 기능: 시작: 0.1초마다 안내 대상 탐색을 실행하는 반복 타이머를 등록한다.
void USynapseInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	// this는 타이머가 호출할 수신 컴포넌트, &클래스::함수는 멤버 함수 표현, 마지막 true는 반복 예약이다.
	GetWorld()->GetTimerManager().SetTimer(InteractionPromptTimer, this,
	                                       &USynapseInteractionComponent::UpdateInteractionPrompt, 0.1f, true);
}

// 기능: 종료: 안내 타이머를 해제하고 마지막 대상의 안내를 숨긴 뒤 약한 참조를 비운다.
void USynapseInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InteractionPromptTimer);
	}

	if (ISynapseInteractable* PreviousInteractable = Cast<ISynapseInteractable>(CurrentPromptActor.Get()))
	{
		PreviousInteractable->SetInteractionPromptVisible(false);
	}

	// Reset은 약한 핸들을 비우며 대상 액터를 삭제하는 연산이 아니다.
	CurrentPromptActor.Reset();

	Super::EndPlay(EndPlayReason);
}