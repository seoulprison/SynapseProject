// 파일 역할: 도입/이동 컷신의 재생·바인딩·배우/UI 숨김·입력 잠금·복구와 완료 후 맵 이동을 관리한다.
#include "Cinematics/SynapseDormSlumIntroDirector.h"
#include "Player/SynapseProjectPlayerController.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "DefaultLevelSequenceInstanceData.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PawnMovementComponent.h"
#include "TimerManager.h"
#include "UI/SynapseDialogueWidget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "GroomComponent.h"
#include "GroomBindingAsset.h"
#include "Player/HanSora/Animation/HanSoraFaceAnimInstance.h"
#include "NPC/SynapseAmbientBehavior.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Enemy/Human/SynapseHumanEncounterManager.h"
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Components/SynapseHealthComponent.h"
#include "World/Interactables/SynapseWeaponPickup.h"

ASynapseDormSlumIntroDirector::ASynapseDormSlumIntroDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	IntroSequence = TSoftObjectPtr<ULevelSequence>(FSoftObjectPath(
		TEXT("/Game/_Assets/Synapse/Cinematics/DormSlumIntro/LS_DormSlum_Intro_Opening.LS_DormSlum_Intro_Opening")));
	CallLine = FText::FromString(TEXT("한소라씨!"));
}

void ASynapseDormSlumIntroDirector::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer)
		return;
	bUseAsyncIntroLoading =
		bPreloadHumanFightIntro && UGameplayStatics::GetCurrentLevelName(this, true) == TEXT("Lvl_HumanFight");
	if (bUseAsyncIntroLoading)
		PreloadIntroAssets();
	if (EncounterTrigger)
	{
		EncounterTrigger->OnEncounterCompleted.AddUniqueDynamic(
			this, &ASynapseDormSlumIntroDirector::HandleEncounterCompleted);
		if (EncounterTrigger->IsEncounterCompleted())
			HandleEncounterCompleted();
	}
	else if (bAutoPlay)
	{
		StartIntro();
	}
}

// 기능: 재생 시 필요한 시퀀스와 배우 외형 에셋을 미리 준비한다.
void ASynapseDormSlumIntroDirector::PreloadIntroAssets()
{
	if (bIntroPreloadRequested || IntroSequence.IsNull())
		return;
	bIntroPreloadRequested = true;
	TArray<FSoftObjectPath> Assets;
	Assets.Add(IntroSequence.ToSoftObjectPath());
	// ConfigureIntroVisual에서 사용하는 외형도 함께 준비한다. 맵/보스는 미리 로드하지 않는다.
	Assets.Emplace(TEXT(
		"/Game/_Assets/Synapse/Characters/HanSora/v04/MetaHuman/HanSora_v04/Face/SKM_MHC_HanSora_v04_FaceMesh.SKM_MHC_HanSora_v04_FaceMesh"));
	for (const TCHAR* Name : {TEXT("Hair"), TEXT("Eyebrows"), TEXT("Eyelashes")})
		Assets.Emplace(FString::Printf(
			TEXT("/Game/_Assets/Synapse/Cinematics/DormSlumIntro/Grooms/GB_Intro_%s_v04.GB_Intro_%s_v04"), Name, Name));
	IntroPreloadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Assets);
}

// 기능: 전투 완료를 기록해 후속 컷신 시작 조건으로 전달한다.
void ASynapseDormSlumIntroDirector::HandleEncounterCompleted()
{
	if (bEncounterQueued || !GetWorld())
		return;
	bEncounterQueued = true;
	GetWorldTimerManager().SetTimer(EncounterTimer, this, &ASynapseDormSlumIntroDirector::TryStartEncounterIntro,
	                                FMath::Max(0.01f, EncounterDelaySeconds), false);
}

// 기능: 전투 완료와 기존 컷신 종료 조건을 만족할 때 후속 연출을 시작한다.
void ASynapseDormSlumIntroDirector::TryStartEncounterIntro()
{
	// 도착 컷씬 중 마지막 적을 처치한 경우에도 입력/카메라 잠금을 겹치지 않는다.
	for (TActorIterator<ASynapseDormSlumIntroDirector> It(GetWorld()); It; ++It)
	{
		if (*It != this && (It->bPlaying || It->bWaiting))
		{
			GetWorldTimerManager().SetTimer(EncounterTimer, this,
			                                &ASynapseDormSlumIntroDirector::TryStartEncounterIntro, 0.1f, false);
			return;
		}
	}
	StartIntro();
}

// 기능: 시퀀스 재생을 요청하며 실제 준비/입력 잠금은 TryStartIntro가 처리한다.
void ASynapseDormSlumIntroDirector::StartIntro()
{
	if (bPlaying || bWaiting || !GetWorld())
		return;
	bWaiting = true;
	SuspendBosses();
	WaitStartedAt = GetWorld()->GetTimeSeconds();
	// BeginPlay 순서는 고정되어 있지 않다. 플레이어 빙의가 끝난 뒤 시작한다.
	TryStartIntro();
}

// 기능: 재생기·카메라·배우 바인딩을 구성하고 게임 입력/외형을 잠근 뒤 컷신을 시작한다.
void ASynapseDormSlumIntroDirector::TryStartIntro()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (PC && PC->IsLocalController() && PC->PlayerCameraManager)
	{
		PlayerController = PC;
		PC->PlayerCameraManager->SetManualCameraFade(1.0f, FLinearColor::Black, false);
	}
	if (!PC || !PC->IsLocalController() || !Pawn)
	{
		// 플레이어가 생성되지 않더라도 영원히 암전 상태로 남기지 않는다.
		if (GetWorld()->GetTimeSeconds() - WaitStartedAt >= 5.0)
		{
			UE_LOG(LogTemp, Warning, TEXT("DormSlum intro: player not ready; skipping intro."));
			FinishIntro();
			return;
		}
		GetWorldTimerManager().SetTimer(StartTimer, this, &ASynapseDormSlumIntroDirector::TryStartIntro, 0.05f, false);
		return;
	}
	PlayerController = PC;
	PlayerPawn = Pawn;
	// 실제 플레이어는 컷씬 외형과 별개로 월드에 남아 있다. 로드 대기부터 보호한다.
	if (!bPlayerDamageStateCaptured)
	{
		bPreviousPlayerCanBeDamaged = Pawn->CanBeDamaged();
		bPlayerDamageStateCaptured = true;
		Pawn->SetCanBeDamaged(false);
	}
	if (bUseAsyncIntroLoading)
	{
		PreloadIntroAssets();
		if (IntroPreloadHandle && !IntroPreloadHandle->HasLoadCompleted())
		{
			if (GetWorld()->GetTimeSeconds() - WaitStartedAt >= 30.0)
			{
				UE_LOG(LogTemp, Error,
				       TEXT("HumanFight intro: async asset preparation timed out; restoring gameplay."));
				FinishIntro();
				return;
			}
			GetWorldTimerManager().SetTimer(StartTimer, this, &ASynapseDormSlumIntroDirector::TryStartIntro, 0.05f,
			                                false);
			return;
		}
	}
	ULevelSequence* Sequence = bUseAsyncIntroLoading ? IntroSequence.Get() : IntroSequence.LoadSynchronous();
	if (!Sequence)
	{
		UE_LOG(LogTemp, Error, TEXT("DormSlum intro: sequence missing; returning to gameplay."));
		FinishIntro();
		return;
	}
	FMovieSceneSequencePlaybackSettings Settings;
	Settings.bAutoPlay = false;
	ALevelSequenceActor* SpawnedSequenceActor = nullptr;
	SequencePlayer =
		ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(), Sequence, Settings, SpawnedSequenceActor);
	SequenceActor = SpawnedSequenceActor;
	if (!SequencePlayer)
	{
		FinishIntro();
		return;
	}
	if (bUseDirectorTransformOrigin)
	{
		UDefaultLevelSequenceInstanceData* Data = NewObject<UDefaultLevelSequenceInstanceData>(SequenceActor);
		Data->TransformOrigin = GetActorTransform();
		SequenceActor->bOverrideInstanceData = true;
		SequenceActor->DefaultInstanceData = Data;
	}
	if (BoundActor && !ActorBindingTag.IsNone())
	{
		SequenceActor->SetBindingByTag(ActorBindingTag, {BoundActor.Get()}, false);
	}
	bWaiting = false;
	bPlaying = true;
	bVisualConfigured = false;
	GetWorldTimerManager().ClearTimer(StartTimer);
	// 시작/끝 호출을 짝지어 다른 시스템의 입력 억제 상태까지 초기화하지 않는다.
	PC->SetCinematicMode(true, false, false, true, true);
	bPreviousMouseCursor = PC->bShowMouseCursor;
	PC->bShowMouseCursor = false;
	// 이동/시점뿐 아니라 공격·상호작용 입력도 컷씬 중에는 받지 않는다.
	PC->SetInputMode(FInputModeUIOnly());
	if (UPawnMovementComponent* Movement = Pawn->GetMovementComponent())
	{
		Movement->StopMovementImmediately();
	}
	HideGameplayActors();
	HideGameplayWidgets();
	WidgetScanSeconds = 0.0f;
	SubtitleWidget = CreateWidget<USynapseDialogueWidget>(PC, USynapseDialogueWidget::StaticClass());
	if (SubtitleWidget)
	{
		SubtitleWidget->SetDialogueText(CallLine);
		SubtitleWidget->AddToPlayerScreen(100);
	}
	SequencePlayer->OnFinished.AddUniqueDynamic(this, &ASynapseDormSlumIntroDirector::HandleSequenceFinished);
	SequencePlayer->OnStop.AddUniqueDynamic(this, &ASynapseDormSlumIntroDirector::HandleSequenceStopped);
	SetActorTickEnabled(true);
	SequencePlayer->Play();
	ConfigureIntroVisual();
}

// 기능: 시퀀스 배우가 기존 게임 외형과 맞도록 외형/애니메이션 상태를 구성한다.
void ASynapseDormSlumIntroDirector::ConfigureIntroVisual()
{
	// 이동 컷씬 외형은 Sequencer의 Transform만 사용한다. 공유 NPC BP/실제 플레이어는 유지한다.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("SynapseTravelVisual")))
			continue;
		if (USynapseAmbientBehavior* Ambient = It->FindComponentByClass<USynapseAmbientBehavior>())
			Ambient->SetComponentTickEnabled(false);
		if (ACharacter* Character = Cast<ACharacter>(*It))
		{
			Character->GetCharacterMovement()->StopMovementImmediately();
			Character->GetCharacterMovement()->DisableMovement();
		}
	}
	// Spawnable의 Construction Script가 구형 얼굴로 되돌리므로, 생성된 뒤 적용한다.
	// 태그가 있는 컷씬 외형만 처리하여 실제 게임 플레이어의 외형은 건드리지 않는다.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Visual = *It;
		if (!Visual->ActorHasTag(TEXT("SynapseIntroVisual")))
			continue;
		USkeletalMeshComponent* Face = nullptr;
		USkeletalMeshComponent* Body = nullptr;
		TArray<USkeletalMeshComponent*> Parts;
		Visual->GetComponents(Parts);
		for (USkeletalMeshComponent* Part : Parts)
		{
			if (Part->GetFName() == TEXT("Face"))
				Face = Part;
			if (Part->GetFName() == TEXT("Body"))
				Body = Part;
		}
		if (!Face || !Body)
			return;
		const TCHAR* FacePath = TEXT(
			"/Game/_Assets/Synapse/Characters/HanSora/v04/MetaHuman/HanSora_v04/Face/SKM_MHC_HanSora_v04_FaceMesh.SKM_MHC_HanSora_v04_FaceMesh");
		USkeletalMesh* Mesh = bUseAsyncIntroLoading
			                      ? Cast<USkeletalMesh>(FSoftObjectPath(FacePath).ResolveObject())
			                      : LoadObject<USkeletalMesh>(nullptr, FacePath);
		if (!Mesh)
			return;
		TArray<UGroomComponent*> Grooms;
		Visual->GetComponents(Grooms);
		// 기존 얼굴 정점 번호를 새 얼굴에 사용하면 머리카락이 크게 변형된다.
		for (UGroomComponent* Groom : Grooms)
			Groom->SetBindingAsset(nullptr);
		Face->SetLeaderPoseComponent(nullptr);
		Face->SetSkeletalMeshAsset(Mesh);
		Face->EmptyOverrideMaterials();
		Face->SetAnimInstanceClass(UHanSoraFaceAnimInstance::StaticClass());
		Face->AddTickPrerequisiteComponent(Body);
		Face->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		for (UGroomComponent* Groom : Grooms)
		{
			const FName Name = Groom->GetFName();
			if (Name != TEXT("Hair") && Name != TEXT("Eyebrows") && Name != TEXT("Eyelashes"))
				continue;
			const FString Path =
				FString::Printf(TEXT("/Game/_Assets/Synapse/Cinematics/DormSlumIntro/Grooms/GB_Intro_%s_v04.GB_Intro_%s_v04"),
				                *Name.ToString(), *Name.ToString());
			UGroomBindingAsset* Binding = bUseAsyncIntroLoading
				                              ? Cast<UGroomBindingAsset>(FSoftObjectPath(Path).ResolveObject())
				                              : LoadObject<UGroomBindingAsset>(nullptr, *Path);
			if (Binding)
				Groom->SetBindingAsset(Binding);
		}
		bVisualConfigured = true;
		return;
	}
}

// 기능: 컷신 동안 게임 위젯의 원래 표시 상태를 기록하고 숨긴다.
void ASynapseDormSlumIntroDirector::HideGameplayWidgets()
{
	// HUD 초기화가 컷씬 시작보다 늦을 수 있다. 새 위젯만 숨기고 원래 표시 상태를 보관한다.
	TArray<UUserWidget*> Widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgets, UUserWidget::StaticClass(), true);
	for (UUserWidget* Widget : Widgets)
	{
		if (Widget && Widget != SubtitleWidget &&
		    (!Widget->GetOwningPlayer() || Widget->GetOwningPlayer() == PlayerController.Get()) &&
		    !HiddenWidgets.ContainsByPredicate([Widget](const auto& State) { return State.Key.Get() == Widget; }))
		{
			HiddenWidgets.Emplace(Widget, Widget->GetVisibility());
			Widget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

// 기능: 게임 배우와 자식 외형의 원래 숨김 상태를 기록하고 연출 중 숨긴다.
void ASynapseDormSlumIntroDirector::HideGameplayActors()
{
	TArray<AActor*> Actors;
	if (APawn* Pawn = PlayerPawn.Get())
	{
		Pawn->GetAttachedActors(Actors, true, true);
		Actors.AddUnique(Pawn);
	}
	// 획득용 월드 권총이 클로즈업 뒤에서 공중에 떠 보이지 않게 한다.
	// World Partition으로 늦게 로드되는 아이템도 같은 복구 목록에 기록한다.
	for (TActorIterator<ASynapseWeaponPickup> It(GetWorld()); It; ++It)
		Actors.AddUnique(*It);
	if (EncounterTrigger && EncounterTrigger->IsEncounterCompleted())
	{
		for (TActorIterator<ASynapseHumanEnemyCharacter> It(GetWorld()); It; ++It)
		{
			const USynapseHealthComponent* Health = It->FindComponentByClass<USynapseHealthComponent>();
			if (Health && Health->GetCurrentHealth() <= 0.f)
				Actors.AddUnique(*It);
		}
	}
	for (AActor* Actor : Actors)
	{
		if (!IsValid(Actor) || Actor->ActorHasTag(TEXT("SynapseTravelVisual")))
			continue;
		if (!HiddenActors.ContainsByPredicate([Actor](const auto& State) { return State.Key.Get() == Actor; }))
			HiddenActors.Emplace(Actor, Actor->IsHidden());
		Actor->SetActorHiddenInGame(true);
	}
}

// 기능: 컷신 시각에 따른 자막과 늦게 로드된 보스 정지·새 게임 위젯/배우 숨김을 갱신한다.
void ASynapseDormSlumIntroDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bPlaying || !SequencePlayer)
		return;
	// World Partition의 보스가 BeginPlay 뒤에 로드되어도 컷씬 중 교전을 막는다.
	SuspendBosses();
	if (!bVisualConfigured)
		ConfigureIntroVisual();
	WidgetScanSeconds += DeltaSeconds;
	if (WidgetScanSeconds >= 0.25f)
	{
		HideGameplayActors();
		HideGameplayWidgets();
		WidgetScanSeconds = 0.0f;
	}
	// 음성과 자막은 같은 시퀀스 시간을 사용해 일시정지/재개 시 어긋나지 않는다.
	const double Time = SequencePlayer->GetCurrentTime().AsSeconds();
	if (SubtitleLines.IsEmpty())
	{
		SetSubtitleVisible(Time >= CallStartSeconds && Time < CallEndSeconds);
	}
	else
	{
		const FSynapseCinematicSubtitle* Active =
			SubtitleLines.FindByPredicate([Time](const FSynapseCinematicSubtitle& Line)
			{
				return Time >= Line.StartSeconds && Time < Line.EndSeconds;
			});
		if (Active && SubtitleWidget)
			SubtitleWidget->SetDialogueText(Active->Text);
		SetSubtitleVisible(Active != nullptr);
	}
}

// 기능: 컷신 동안 보스 교전을 중지하고 종료 시 복구할 원래 상태를 기록한다.
void ASynapseDormSlumIntroDirector::SuspendBosses()
{
	if (!bSuspendBossCombatDuringIntro || !GetWorld())
		return;
	for (TActorIterator<ASynapseDemogorgonBoss> It(GetWorld()); It; ++It)
	{
		ASynapseDemogorgonBoss* Boss = *It;
		if (!Boss->HasActorBegunPlay())
			continue;
		if (!SuspendedBosses.ContainsByPredicate([Boss](const auto& State) { return State.Key.Get() == Boss; }))
		{
			SuspendedBosses.Emplace(Boss, Boss->IsActorTickEnabled());
			Boss->SetActorTickEnabled(false);
		}
	}
}

// 기능: 지정된 컷신 대사의 화면 표시 여부를 반영한다.
void ASynapseDormSlumIntroDirector::SetSubtitleVisible(bool bVisible)
{
	if (bSubtitleVisible == bVisible)
		return;
	bSubtitleVisible = bVisible;
	if (SubtitleWidget)
	{
		SubtitleWidget->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

// 기능: 재생기의 현재 프레임을 자막/이벤트가 사용하는 초 단위 시간으로 변환한다.
double ASynapseDormSlumIntroDirector::GetIntroTimeSeconds() const
{
	return bPlaying && SequencePlayer ? SequencePlayer->GetCurrentTime().AsSeconds() : -1.0;
}

// 기능: 자연 완료임을 기록하고 공통 종료 정리를 호출한다.
void ASynapseDormSlumIntroDirector::HandleSequenceFinished()
{
	bNaturalFinish = true;
	FinishIntro();
}

// 기능: 명시적 정지 경로에서 공통 종료 정리를 호출한다.
void ASynapseDormSlumIntroDirector::HandleSequenceStopped()
{
	// UE 자연 완료도 Stop을 먼저 알린 뒤 OnFinished를 보낸다.
	// 한 틱 늦춰 복구하면 OnFinished의 맵 이동 요청을 먼저 처리할 수 있다.
	if (GetWorld())
		StopTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ASynapseDormSlumIntroDirector::FinishIntro);
}

// 기능: 카메라·입력·게임 배우/UI를 복구하고 자연 완료일 때만 후속 맵 이동/전투를 실행한다.
void ASynapseDormSlumIntroDirector::FinishIntro()
{
	if (!bPlaying && !bWaiting)
		return;
	const bool bHadInputLock = bPlaying;
	const bool bCompleted = bNaturalFinish;
	bNaturalFinish = false;
	bPlaying = false;
	bWaiting = false;
	if (bPlayerDamageStateCaptured)
	{
		if (APawn* Pawn = PlayerPawn.Get())
			Pawn->SetCanBeDamaged(bPreviousPlayerCanBeDamaged);
		bPlayerDamageStateCaptured = false;
	}
	for (const auto& State : SuspendedBosses)
		if (ASynapseDemogorgonBoss* Boss = State.Key.Get())
			Boss->SetActorTickEnabled(State.Value);
	SuspendedBosses.Reset();
	SetActorTickEnabled(false);
	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(StartTimer);
		GetWorldTimerManager().ClearTimer(StopTimer);
	}
	if (SequencePlayer)
	{
		// Stop은 OnStop을 호출하므로 먼저 해제해 복구 함수의 재진입을 막는다.
		SequencePlayer->OnFinished.RemoveDynamic(this, &ASynapseDormSlumIntroDirector::HandleSequenceFinished);
		SequencePlayer->OnStop.RemoveDynamic(this, &ASynapseDormSlumIntroDirector::HandleSequenceStopped);
		if (SequencePlayer->IsPlaying())
			SequencePlayer->Stop();
	}
	for (const auto& State : HiddenActors)
		if (AActor* Actor = State.Key.Get())
			Actor->SetActorHiddenInGame(State.Value);
	HiddenActors.Reset();
	for (const auto& State : HiddenWidgets)
		if (UUserWidget* Widget = State.Key.Get())
			Widget->SetVisibility(State.Value);
	HiddenWidgets.Reset();
	if (SubtitleWidget)
		SubtitleWidget->RemoveFromParent();
	SubtitleWidget = nullptr;
	bSubtitleVisible = false;
	if (APlayerController* PC = PlayerController.Get())
	{
		if (bHadInputLock)
		{
			PC->SetCinematicMode(false, false, false, true, true);
			PC->SetInputMode(FInputModeGameOnly());
			PC->bShowMouseCursor = bPreviousMouseCursor;
		}
		if (PC->PlayerCameraManager)
			PC->PlayerCameraManager->SetManualCameraFade(0.0f, FLinearColor::Black, false);
		if (APawn* Pawn = PlayerPawn.Get())
		{
			if (bCompleted && bMovePlayerOnFinish)
			{
				Pawn->SetActorTransform(PlayerFinishTransform, false, nullptr, ETeleportType::TeleportPhysics);
				PC->SetControlRotation(PlayerFinishTransform.Rotator());
			}
			PC->SetViewTarget(Pawn);
		}
	}
	UE_LOG(LogTemp, Display, TEXT("DormSlum intro finished: gameplay restored."));
	if (bHadInputLock && !bSuppressFinishMessage && NextMap.IsNull() && !FinishMessage.IsEmpty())
		if (auto* PC = Cast<ASynapseProjectPlayerController>(PlayerController.Get()))
			PC->ShowDialogue(FinishMessage);
	OnIntroFinished.Broadcast(bCompleted);
	if (bCompleted && IsValid(BossEncounterTarget) && PlayerPawn.IsValid())
		BossEncounterTarget->StartEncounter(PlayerPawn.Get());
	if (bCompleted && !NextMap.IsNull())
	{
		if (APlayerController* PC = PlayerController.Get())
			if (PC->PlayerCameraManager)
				PC->PlayerCameraManager->SetManualCameraFade(1.f, FLinearColor::Black, false);
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, NextMap);
	}
}

// 기능: 남은 재생과 외부 완료 이벤트 연결을 정리하고 배우/UI 상태를 복구한다.
void ASynapseDormSlumIntroDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bSuppressFinishMessage = true;
	if (EncounterTrigger)
		EncounterTrigger->OnEncounterCompleted.RemoveDynamic(this,
		                                                     &ASynapseDormSlumIntroDirector::HandleEncounterCompleted);
	if (GetWorld())
		GetWorldTimerManager().ClearTimer(EncounterTimer);
	FinishIntro();
	if (IntroPreloadHandle)
	{
		IntroPreloadHandle->CancelHandle();
		IntroPreloadHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}