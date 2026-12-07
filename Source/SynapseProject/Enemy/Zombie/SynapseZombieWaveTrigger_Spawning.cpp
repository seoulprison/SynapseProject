// 파일 역할: 웨이브 활성화 지점의 거리·가림·공간·길찾기 조건과 에디터 Nav 재생성을 담당한다.
// 같은 클래스의 기능별 구현 파일이다. Blueprint 클래스/노출 설정은 기존 헤더가 관리한다.
#include "Enemy/Zombie/SynapseZombieWaveTrigger.h"
#include "Enemy/Zombie/SynapsePooledZombieCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Cinematics/SynapseDormSlumIntroDirector.h"
#include "NPC/SynapseDialogueNPC.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

// 기능: 거리·동시좀비 간격·가림·캡슐 겹침·완전한 Nav 경로를 순서대로 검사해 활성화 지점을 고른다.
bool ASynapseZombieWaveTrigger::ChooseHiddenSpawn(FVector& Location) const
{
	ACharacter* Player = Cast<ACharacter>(WaveTarget.Get());
	if (!Player || !Player->GetController() || !WaveSpawnOrder.IsValidIndex(NextZombie))
		return false;
	ASynapseEnemyCharacter* SpawningZombie = WaveSpawnOrder[NextZombie];
	if (!IsValid(SpawningZombie))
		return false;
	FVector ViewLocation;
	FRotator ViewRotation;
	Player->GetController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ZombieHiddenSpawn), false, Player);
	// 접근한 캐릭터가 카메라 앞을 막아도 그 뒤의 실제 벽/차량을 검사한다.
	// 공간 충돌 검사에는 원래 Params를 써서 다른 캐릭터와의 겹침을 허용하지 않는다.
	FCollisionQueryParams VisibilityParams(Params);
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		VisibilityParams.AddIgnoredActor(*It);
	}
	for (int32 Offset = 0; Offset < SpawnLocations.Num(); ++Offset)
	{
		const UCapsuleComponent* Capsule = SpawningZombie->GetCapsuleComponent();
		FNavLocation Ground;
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		if (!Nav || !Nav->ProjectPointToNavigation(SpawnLocations[(NextZombie + Offset) % SpawnLocations.Num()],
		                                         Ground, FVector(120, 120, 400)))
			continue;
		// 작은 DeadManX부터 큰 변종까지 각자의 몸 높이에 맞춰 지면 바로 위에 놓는다.
		const FVector Point = Ground.Location + FVector(0, 0, Capsule->GetScaledCapsuleHalfHeight() + 5.0f);

		if (FVector::DistSquared(Point, Player->GetActorLocation()) < FMath::Square(MinSpawnDistance))
			continue;
		if (WaveSpawnOrder.ContainsByPredicate(
		        [&Point](const ASynapseEnemyCharacter* Z)
		        {
			        return IsValid(Z) && Z->IsGameplayActive() &&
			               FVector::DistSquared(Z->GetActorLocation(), Point) < FMath::Square(180.0f);
		        }))
			continue;
		// 벽/건물 뒤 또는 카메라 시야 밖의 출입 지점에서만 나타난다.
		// 플레이어가 출입 지점 가까이 이동해도 화면 안에서 갑자기 생기지는 않는다.
		FHitResult Hit;
		if (bRequireHiddenSpawns)
		{
			const bool bBehindCover = GetWorld()->LineTraceSingleByChannel(
			    Hit, ViewLocation, Point + FVector(0, 0, 60), ECC_Visibility, VisibilityParams) &&
			    Hit.GetActor() && !Hit.GetActor()->IsA<APawn>();
			const bool bOutsideView = FVector::DotProduct((Point - ViewLocation).GetSafeNormal(),
			                                               ViewRotation.Vector()) < 0.3f;
			if (!bBehindCover && !bOutsideView)
				continue;
		}
		// 길 위여도 캡슐 전체가 벽에 겹치는 지점은 제외한다.
		if (GetWorld()->OverlapBlockingTestByChannel(
		        Point, FQuat::Identity, ECC_GameTraceChannel2,
		        FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight()),
		        Params))
			continue;
		const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
		    GetWorld(), Point, Player->GetActorLocation(), SpawningZombie);
		if (!Path || !Path->IsValid() || Path->IsPartial())
			continue;
		Location = Point;
		return true;
	}
	return false; // 가려진 지점이 없으면 다음 타이머까지 기다린다.
}

// 기능: 에디터 월드에서 배치된 웨이브 구역의 내비게이션 데이터를 다시 만든다.
void ASynapseZombieWaveTrigger::RebuildWaveNavigation()
{
#if WITH_EDITOR
	if (GetWorld() && !GetWorld()->IsGameWorld())
	{
		if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
			Nav->Build();
	}
#endif
}
