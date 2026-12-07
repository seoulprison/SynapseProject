// 파일 역할: 보스 패배 → 퇴장 연출 → 유물 등장/획득 → 데모 종료 화면의 진행을 관리한다.
#include "Cinematics/SynapseBossEndingDirector.h"
#include "Cinematics/SynapseDormSlumIntroDirector.h"
#include "Cinematics/SynapseEndingArtifact.h"
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Audio/AudioManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "UI/SynapseDemoEndWidget.h"

ASynapseBossEndingDirector::ASynapseBossEndingDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ASynapseBossEndingDirector::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer)
	{
		SetActorTickEnabled(false);
		return;
	}
	if (Boss)
	{
		if (BattleMusic && Boss->GetBossState() != ESynapseDemogorgonState::Dead)
			if (UGameInstance* GI = GetGameInstance())
				if (UAudioManagerSubsystem* Audio = GI->GetSubsystem<UAudioManagerSubsystem>())
					Audio->PlayBGM(BattleMusic);
		Boss->OnDefeated.AddUniqueDynamic(this, &ASynapseBossEndingDirector::HandleDefeated);
		if (Boss->GetBossState() == ESynapseDemogorgonState::Dead)
			HandleDefeated();
	}
}

// 기능: 도입 입력 잠금이 끝난 뒤 보스 발 위치에 패배 연출을 시작한다.
void ASynapseBossEndingDirector::HandleDefeated()
{
	if (Stage != ESynapseBossEndingStage::Fighting || !IsValid(Boss))
		return;
	// 도착 컷씬과 입력/카메라 잠금이 겹치지 않도록 기다린다.
	for (TActorIterator<ASynapseDormSlumIntroDirector> It(GetWorld()); It; ++It)
		if (It->IsIntroPlaying())
			return;
	const FVector Feet =
	    Boss->GetActorLocation() - FVector(0, 0, Boss->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(EndingGround), true, Boss);
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Pawn)
		Query.AddIgnoredActor(Pawn);
	FVector Ground = Feet;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Feet + FVector(0, 0, 45), Feet - FVector(0, 0, 1000), ECC_Visibility,
	                                         Query))
		Ground = Hit.ImpactPoint + FVector(0, 0, 2);
	FRotator Facing = Pawn ? (Pawn->GetActorLocation() - Ground).Rotation() : Boss->GetActorRotation();
	Facing.Pitch = Facing.Roll = 0;
	SetActorLocationAndRotation(Ground, Facing);
	Stage = ESynapseBossEndingStage::ShowingDefeat;
	Boss->SetActorHiddenInGame(true);
	PlaySequence(DefeatSequence);
}

// 기능: 입력/카메라 제어는 IntroDirector에 맡기고 엔딩 단계에 맞는 시퀀스를 재생한다.
void ASynapseBossEndingDirector::PlaySequence(TSoftObjectPtr<ULevelSequence> Sequence)
{
	if (!Intro)
	{
		Intro = GetWorld()->SpawnActorDeferred<ASynapseDormSlumIntroDirector>(
		    ASynapseDormSlumIntroDirector::StaticClass(), GetActorTransform(), this);
		if (!Intro)
		{
			HandleIntroFinished(false);
			return;
		}
		Intro->bAutoPlay = false;
		Intro->bUseDirectorTransformOrigin = true;
		Intro->CallLine = FText::GetEmpty();
		Intro->OnIntroFinished.AddUniqueDynamic(this, &ASynapseBossEndingDirector::HandleIntroFinished);
		Intro->FinishSpawning(GetActorTransform());
	}
	Intro->SetActorTransform(GetActorTransform());
	Intro->IntroSequence = Sequence;
	Intro->StartIntro();
}

// 기능: 퇴장 시점에 잔잔한 BGM과 유물을 한 번 표시한다.
void ASynapseBossEndingDirector::RevealArtifact()
{
	if (bArtifactRevealed)
		return;
	bArtifactRevealed = true;
	if (UGameInstance* GI = GetGameInstance())
		if (UAudioManagerSubsystem* Audio = GI->GetSubsystem<UAudioManagerSubsystem>())
			if (CalmMusic)
				Audio->PlayBGM(CalmMusic, 2.f);
	Artifact =
	    GetWorld()->SpawnActor<ASynapseEndingArtifact>(GetActorLocation() + FVector(0, 0, 12), GetActorRotation());
	if (Artifact)
	{
		Artifact->Ending = this;
		Artifact->Configure(ArtifactMesh, ArtifactMaterial);
	}
	UE_LOG(LogTemp, Display, TEXT("Boss ending: escape portal closed, calm music and artifact revealed."));
}

// 기능: 현재 엔딩 단계의 시퀀스 시간에 맞춰 유물 표시/숨김을 갱신한다.
void ASynapseBossEndingDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Stage == ESynapseBossEndingStage::Fighting && Boss && Boss->GetBossState() == ESynapseDemogorgonState::Dead)
		HandleDefeated();
	if (!Intro || !Intro->IsIntroPlaying())
		return;
	const double Time = Intro->GetIntroTimeSeconds();
	if (Stage == ESynapseBossEndingStage::ShowingDefeat && Time >= DisappearSeconds)
		RevealArtifact();
	if (Stage == ESynapseBossEndingStage::ShowingPickup && Time >= PickupContactSeconds && Artifact)
	{
		Artifact->SetActorHiddenInGame(true);
		Artifact->SetActorEnableCollision(false);
	}
}

// 기능: 패배 연출 뒤 획득을 허용하고 획득 완료/취소를 다음 상태로 전달한다.
void ASynapseBossEndingDirector::HandleIntroFinished(bool bCompleted)
{
	if (bEndingShutdown)
		return;
	if (Stage == ESynapseBossEndingStage::ShowingDefeat)
	{
		RevealArtifact();
		Stage = ESynapseBossEndingStage::WaitingForPickup;
	}
	else if (Stage == ESynapseBossEndingStage::ShowingPickup)
	{
		if (bCompleted)
			ShowEndScreen();
		else
		{
			Stage = ESynapseBossEndingStage::WaitingForPickup;
			if (Artifact)
			{
				Artifact->SetActorHiddenInGame(false);
				Artifact->SetActorEnableCollision(true);
			}
		}
	}
}

// 기능: 유물 획득 조건을 검사한 뒤 플레이어와 연출 위치를 맞추고 획득 컷신을 시작한다.
bool ASynapseBossEndingDirector::BeginPickup(AActor* Interactor)
{
	if (!IsArtifactReady() || !Artifact || !Interactor || PickupSequence.IsNull())
		return false;
	const FVector Ground = Artifact->GetActorLocation() - FVector(0, 0, 12);
	FRotator Facing = (Ground - Interactor->GetActorLocation()).Rotation();
	Facing.Pitch = Facing.Roll = 0;
	SetActorLocationAndRotation(Ground, Facing);
	Stage = ESynapseBossEndingStage::ShowingPickup;
	PlaySequence(PickupSequence);
	// Match the asymmetrical crystal to the hand prop in the pickup shot's origin.
	Artifact->SetActorRotation(Facing);
	return Stage == ESynapseBossEndingStage::ShowingPickup;
}

// 기능: 게임 HUD를 정리하고 데모 완료 UI와 종료 입력 상태를 표시한다.
void ASynapseBossEndingDirector::ShowEndScreen()
{
	Stage = ESynapseBossEndingStage::Complete;
	if (Artifact)
	{
		Artifact->SetActorHiddenInGame(true);
		Artifact->SetActorEnableCollision(false);
	}
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
		return;
	TArray<UUserWidget*> Widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgets, UUserWidget::StaticClass(), true);
	for (UUserWidget* Widget : Widgets)
		if (!Widget->GetOwningPlayer() || Widget->GetOwningPlayer() == PC)
			Widget->SetVisibility(ESlateVisibility::Collapsed);
	PC->SetCinematicMode(true, false, false, true, true);
	if (PC->GetPawn())
		PC->GetPawn()->SetCanBeDamaged(false);
	if (PC->PlayerCameraManager)
		PC->PlayerCameraManager->SetManualCameraFade(1.f, FLinearColor::Black, false);
	EndWidget = CreateWidget<USynapseDemoEndWidget>(PC, USynapseDemoEndWidget::StaticClass());
	if (EndWidget)
	{
		EndWidget->AddToPlayerScreen(200);
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(EndWidget->TakeWidget());
		PC->SetInputMode(Mode);
		PC->bShowMouseCursor = true;
	}
	UE_LOG(LogTemp, Display, TEXT("Boss ending: demo complete."));
}

// 기능: 엔딩 이벤트와 임시 연출 연결을 정리한다.
void ASynapseBossEndingDirector::EndPlay(const EEndPlayReason::Type Reason)
{
	bEndingShutdown = true;
	if (Boss)
		Boss->OnDefeated.RemoveDynamic(this, &ASynapseBossEndingDirector::HandleDefeated);
	if (Intro)
	{
		Intro->OnIntroFinished.RemoveDynamic(this, &ASynapseBossEndingDirector::HandleIntroFinished);
		Intro->FinishIntro();
	}
	if (EndWidget)
		EndWidget->RemoveFromParent();
	Super::EndPlay(Reason);
}