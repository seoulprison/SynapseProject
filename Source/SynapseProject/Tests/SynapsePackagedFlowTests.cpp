// Runs only when explicitly selected through the Development automation runner.
// Real cooked worlds/actors, natural cutscenes and story transitions are used.
// Teleport, player immunity and direct enemy damage are test fixtures, not normal play.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"
#include "StateTree.h"
#include "Components/StateTreeComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/UnrealType.h"
#include "UI/SynapseTitleScreenGameMode.h"
#include "UI/SynapseDemoEndWidget.h"
#include "Player/SynapseProjectCharacter.h"
#include "Player/SynapseProjectPlayerController.h"
#include "Interaction/SynapseInteractionComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "NPC/SynapseDialogueNPC.h"
#include "Enemy/Zombie/SynapseZombieWaveTrigger.h"
#include "Enemy/Common/Character/SynapseEnemyCharacter.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Enemy/Human/SynapseHumanEncounterManager.h"
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "Cinematics/SynapseDormSlumIntroDirector.h"
#include "Cinematics/SynapseBossEndingDirector.h"
#include "Cinematics/SynapseEndingArtifact.h"
#include "World/Interactables/SynapseWeaponPickup.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapsePackagedFlowTest, "Synapse.Package.PlayableFlow",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

namespace
{
    template<typename T> T* FindActor(UWorld* World, const TCHAR* NamePart = TEXT(""))
    {
        for (TActorIterator<T> It(World); It; ++It)
            if (It->GetName().Contains(NamePart)) return *It;
        return nullptr;
    }
    bool AnyIntro(UWorld* World)
    {
        for (TActorIterator<ASynapseDormSlumIntroDirector> It(World); It; ++It)
            if (It->IsIntroPlaying()) return true;
        return false;
    }
    void PlacePlayer(ASynapseProjectCharacter* Pawn, const FVector& Position)
    {
        Pawn->SetCanBeDamaged(false);
        Pawn->GetCharacterMovement()->DisableMovement();
        Pawn->SetActorLocation(Position, false, nullptr, ETeleportType::TeleportPhysics);
    }

    class FPackagedFlowCommand final : public IAutomationLatentCommand
    {
    public:
        explicit FPackagedFlowCommand(FAutomationTestBase* InTest) : Test(InTest) {}
        bool Update() override
        {
            const double Now = FPlatformTime::Seconds();
            if (Now - Started > 720. || Now - StageTime > 150.)
            {
                Test->AddError(FString::Printf(TEXT("Cooked flow timed out in stage %d"), Stage));
                return true;
            }
            UWorld* World = nullptr;
            for (const FWorldContext& C : GEngine->GetWorldContexts())
                if (C.WorldType == EWorldType::Game) { World = C.World(); break; }
            if (!World) return false;
            APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
            if (!PC) return false;
            if (Stage == 0)
            {
                auto* Title = Cast<ASynapseTitleScreenPlayerController>(PC);
                if (!Title) return false;
                Check(TEXT("Cooked weapon balance table available"), LoadObject<UDataTable>(nullptr,
                    TEXT("/Game/_Assets/Synapse/Data/DT_WeaponBalance.DT_WeaponBalance")) != nullptr);
                auto* BossTree = LoadObject<UStateTree>(nullptr,
                    TEXT("/Game/_Assets/Synapse/Bosses/Demogorgon/AI/ST_Demogorgon.ST_Demogorgon"));
                Check(TEXT("Cooked boss StateTree available and compiled"), BossTree && BossTree->IsReadyToRun());
                Title->StartGame();
                Next(1);
                return false;
            }
            auto* Pawn = Cast<ASynapseProjectCharacter>(PC->GetPawn());
            if (!Pawn) return false;
            Pawn->SetCanBeDamaged(false);
            const FString Map = World->GetMapName();
            if (Stage == 1 && Map.Contains(TEXT("DormSlum")))
            {
                if (AnyIntro(World)) SeenIntro = true;
                if (!SeenIntro || AnyIntro(World) || PC->IsMoveInputIgnored()) return false;
                Check(TEXT("DormSlum cooked opening naturally completed"), true);
                Check(TEXT("DormSlum gameplay input restored"), !PC->IsLookInputIgnored() && !Pawn->IsHidden());
                if (auto* Adam = FindActor<ASynapseDialogueNPC>(World, TEXT("AdamFrancis")))
                    Check(TEXT("DormSlum Adam foot offset preserved"),
                        FMath::IsNearlyEqual(Adam->GetMesh()->GetRelativeLocation().Z, -113.2749704, .01));
                Next(2);
            }
            if (Stage == 2)
            {
                auto* NPC = FindActor<ASynapseDialogueNPC>(World, TEXT("ApocalypticSurvivor"));
                if (!NPC) return Fail(TEXT("DormSlum departure NPC missing"));
                if (RunDialogue(NPC, Pawn, Now)) Next(3);
            }
            if (Stage == 3 && Map.Contains(TEXT("ZombieFight")))
            {
                if (AnyIntro(World)) SeenIntro = true;
                if (!SeenIntro || AnyIntro(World) || PC->IsMoveInputIgnored()) return false;
                Check(TEXT("Actual survivor departure reached ZombieFight"), true);
                auto* Pickup = FindActor<ASynapseWeaponPickup>(World, TEXT("M1911"));
                if (!Pickup) return Fail(TEXT("Authored M1911 pickup missing"));
                PlacePlayer(Pawn, FVector(190.770341, -152., 128.137225));
                auto* Interaction = Pawn->FindComponentByClass<USynapseInteractionComponent>();
                if (!Interaction || !Interaction->TryInteract()) return Fail(TEXT("Cooked M1911 E-handler acquisition failed"));
                Next(4);
            }
            if (Stage == 4)
            {
                if (!Pawn->HasGunEquipped()) return false;
                Check(TEXT("M1911 acquisition animation equipped pistol"), true);
                Ammo = Pawn->GetPistolAmmo();
                Check(TEXT("Pistol starts with authored magazine"), Ammo == Pawn->GetPistolMagazineCapacity());
                Waves.Reset();
                for (TActorIterator<ASynapseZombieWaveTrigger> It(World); It; ++It) Waves.Add(*It);
                Waves.Sort([](const TWeakObjectPtr<ASynapseZombieWaveTrigger>& A, const TWeakObjectPtr<ASynapseZombieWaveTrigger>& B)
                    { return A->GetActorLocation().X < B->GetActorLocation().X; });
                if (Waves.Num() != 3) return Fail(TEXT("Expected three zombie waves"));
                Next(5);
            }
            if (Stage == 5)
            {
                auto* Wave = Waves[WaveIndex].Get();
                if (!Wave) return Fail(TEXT("Wave destroyed unexpectedly"));
                PlacePlayer(Pawn, Wave->TriggerBox->GetComponentLocation());
                for (TActorIterator<ASynapseEnemyCharacter> It(World); It; ++It)
                {
                    auto* Health = It->FindComponentByClass<USynapseHealthComponent>();
                    if (!It->IsHidden() && Health && Health->GetCurrentHealth() > 0.f)
                    {
                        if (Health->ApplyDamage(100000.f) > 0.f) ++KilledInWave;
                    }
                }
                if (Wave->IsWaveCompleted())
                {
                    Check(*FString::Printf(TEXT("Cooked wave %d has ten zombies"), WaveIndex + 1), KilledInWave == 10);
                    KilledInWave = 0;
                    if (++WaveIndex == Waves.Num()) { Waves.Reset(); Next(6); }
                }
            }
            if (Stage == 6)
            {
                auto* NPC = FindActor<ASynapseDialogueNPC>(World, TEXT("AdamFrancis_Zombie"));
                if (!NPC || !NPC->CanInteract(Pawn)) return false;
                if (RunDialogue(NPC, Pawn, Now)) Next(7);
            }
            if (Stage == 7 && Map.Contains(TEXT("HumanFight")))
            {
                if (AnyIntro(World)) SeenIntro = true;
                if (!SeenIntro || AnyIntro(World) || PC->IsMoveInputIgnored()) return false;
                Check(TEXT("Actual Adam guide departure reached HumanFight"), true);
                Check(TEXT("HumanFight pistol and ammo preserved"), Pawn->HasGunEquipped() && Pawn->GetPistolAmmo() == Ammo);
                Next(8);
            }
            if (Stage == 8)
            {
                auto* Manager = FindActor<ASynapseHumanEncounterManager>(World);
                if (!Manager || !Manager->IsEncounterInitialized()) return false;
                for (TActorIterator<ASynapseHumanEnemyCharacter> It(World); It; ++It)
                    if (auto* Health = It->FindComponentByClass<USynapseHealthComponent>())
                        if (Health->GetCurrentHealth() > 0.f) Health->ApplyDamage(100000.f);
                Check(TEXT("Cooked human encounter completed through deaths"), Manager->IsEncounterCompleted());
                Next(9);
            }
            if (Stage == 9 && Map.Contains(TEXT("BossFight")))
            {
                if (AnyIntro(World)) SeenIntro = true;
                if (!SeenIntro || AnyIntro(World) || PC->IsMoveInputIgnored()) return false;
                Check(TEXT("Human completion and portal cutscene reached BossFight"), true);
                Check(TEXT("BossFight pistol and ammo preserved"), Pawn->HasGunEquipped() && Pawn->GetPistolAmmo() == Ammo);
                auto* Boss = FindActor<ASynapseDemogorgonBoss>(World);
                if (!Boss) return Fail(TEXT("Cooked boss missing"));
                auto* TreeComponent = Boss->FindComponentByClass<UStateTreeComponent>();
                if (!TreeComponent || !TreeComponent->IsRunning()) return Fail(TEXT("Cooked boss AI is not running"));
                if (Boss->GetBossState() == ESynapseDemogorgonState::Idle) return false;
                Check(TEXT("Cooked boss AI started encounter after arrival"), true);
                if (!Boss->GetHealthComponent()) return Fail(TEXT("Boss health missing"));
                Boss->GetHealthComponent()->ApplyDamage(100000.f);
                Next(10);
            }
            if (Stage == 10)
            {
                auto* Ending = FindActor<ASynapseBossEndingDirector>(World);
                if (!Ending || !Ending->IsArtifactReady() || !Ending->Artifact) return false;
                Check(TEXT("Boss defeat naturally revealed interactable artifact"), true);
                PlacePlayer(Pawn, Ending->Artifact->GetActorLocation() + FVector(100, 0, 80));
                if (!Ending->Artifact->Interact(Pawn)) return Fail(TEXT("Ending artifact pickup failed"));
                Next(11);
            }
            if (Stage == 11)
            {
                auto* Ending = FindActor<ASynapseBossEndingDirector>(World);
                if (!Ending || Ending->Stage != ESynapseBossEndingStage::Complete) return false;
                TArray<UUserWidget*> Widgets;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, USynapseDemoEndWidget::StaticClass(), true);
                Check(TEXT("Cooked game reached visible DEMO END"), Widgets.Num() == 1 && Widgets[0]->IsVisible());
                Test->AddInfo(TEXT("Fixture: teleport, player immunity, direct enemy health damage; all story cutscenes play naturally."));
                return true;
            }
            return bFailed;
        }
    private:
        void Check(const TCHAR* Name, bool Value) { Test->TestTrue(Name, Value); if (!Value) bFailed = true; }
        bool Fail(const TCHAR* Message) { Test->AddError(Message); return true; }
        void Next(int32 Value)
        {
            Stage = Value; StageTime = FPlatformTime::Seconds(); SeenIntro = false;
            DialogueIndex = 0; NextDialogueTime = 0.;
            Test->AddInfo(FString::Printf(TEXT("Cooked flow entered stage %d"), Stage));
        }
        bool RunDialogue(ASynapseDialogueNPC* NPC, ASynapseProjectCharacter* Pawn, double Now)
        {
            if (Now < NextDialogueTime) return false;
            auto* PC = Cast<ASynapseProjectPlayerController>(Pawn->GetController());
            if (!PC || PC->IsDialogueVisible()) return false;
            for (UAudioComponent* Audio : TInlineComponentArray<UAudioComponent*>(NPC))
                if (Audio->IsPlaying()) return false;
            PlacePlayer(Pawn, NPC->GetActorLocation() + NPC->GetActorForwardVector() * 150.f);
            auto* Property = FindFProperty<FArrayProperty>(NPC->GetClass(), TEXT("DialogueLines"));
            if (!Property) { bFailed = true; Test->AddError(TEXT("NPC dialogue property missing")); return false; }
            const int32 Lines = FScriptArrayHelper(Property, Property->ContainerPtrToValuePtr<void>(NPC->GetClass()->GetDefaultObject())).Num();
            const bool Accepted = NPC->Interact(Pawn);
            Check(*FString::Printf(TEXT("%s dialogue/accept step %d"), *NPC->GetName(), DialogueIndex + 1), Accepted);
            if (!Accepted) return false;
            NextDialogueTime = Now + .5;
            return ++DialogueIndex > Lines;
        }
        FAutomationTestBase* Test;
        double Started = FPlatformTime::Seconds();
        double StageTime = Started;
        double NextDialogueTime = 0.;
        int32 Stage = 0, DialogueIndex = 0, WaveIndex = 0, KilledInWave = 0, Ammo = 0;
        bool SeenIntro = false, bFailed = false;
        TArray<TWeakObjectPtr<ASynapseZombieWaveTrigger>> Waves;
    };
}

bool FSynapsePackagedFlowTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FPackagedFlowCommand(this));
    return true;
}
#endif
