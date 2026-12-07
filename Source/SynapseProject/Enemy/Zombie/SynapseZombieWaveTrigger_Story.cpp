// 파일 역할: 도입 컷신 이후 웨이브 허용과 선행 웨이브/완료 NPC의 잠금·복구를 담당한다.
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

// 기능: 도입 종료를 기다리도록 트리거를 잠그고 완료 NPC/선행 웨이브의 원래 상태를 기록한다.
void ASynapseZombieWaveTrigger::ConfigureStoryGates()
{
	if (IsValid(StartAfterIntro))
	{
		bIntroReady = false;
		TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		StartAfterIntro->OnIntroFinished.AddUniqueDynamic(this, &ASynapseZombieWaveTrigger::HandleIntroFinished);
	}
	if (IsValid(CompletionNPC))
	{
		CompletionNPCTransform = CompletionNPC->GetActorTransform();
		bNPCOriginallyHidden = CompletionNPC->IsHidden();
		bNPCOriginallyCollisionEnabled = CompletionNPC->GetActorEnableCollision();
		bNPCOriginallyTickEnabled = CompletionNPC->IsActorTickEnabled();
		NPCOriginalMovementMode = CompletionNPC->GetCharacterMovement()->MovementMode;
		TArray<AActor*> NPCChildren;
		CompletionNPC->GetAllChildActors(NPCChildren, true);
		for (AActor* Child : NPCChildren)
			if (IsValid(Child))
				NPCChildVisibility.Emplace(Child, Child->IsHidden());
		SetCompletionNPCAvailable(false);
		for (ASynapseZombieWaveTrigger* Wave : RequiredClearedWaves)
			if (IsValid(Wave) && Wave != this)
				Wave->OnWaveCleared.AddUniqueDynamic(this, &ASynapseZombieWaveTrigger::TryRevealCompletionNPC);
	}
}

// 기능: 도입 종료와 선행 웨이브 완료 이벤트의 수신 연결을 해제한다.
void ASynapseZombieWaveTrigger::UnbindStoryGates()
{
	if (IsValid(StartAfterIntro))
		StartAfterIntro->OnIntroFinished.RemoveDynamic(this, &ASynapseZombieWaveTrigger::HandleIntroFinished);
	for (ASynapseZombieWaveTrigger* Wave : RequiredClearedWaves)
		if (IsValid(Wave) && Wave != this)
			Wave->OnWaveCleared.RemoveDynamic(this, &ASynapseZombieWaveTrigger::TryRevealCompletionNPC);
}

// 기능: 도입 종료 뒤 박스를 다시 켜고 이미 박스 안에 있는 플레이어도 웨이브를 시작하게 한다.
void ASynapseZombieWaveTrigger::HandleIntroFinished(bool bCompletedIntro)
{
	// 취소되어도 조작이 복구된 플레이어가 박스를 지나갈 수 있어야 한다.
	bIntroReady = true;
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->UpdateOverlaps();
	TArray<AActor*> Overlapping;
	TriggerBox->GetOverlappingActors(Overlapping, ACharacter::StaticClass());
	for (AActor* Actor : Overlapping)
		StartWave(Cast<ACharacter>(Actor));
}

// 기능: 완료 NPC와 자식 외형을 숨기거나 원래 표시·충돌·이동 상태로 복구한다.
void ASynapseZombieWaveTrigger::SetCompletionNPCAvailable(bool bAvailable)
{
	if (!IsValid(CompletionNPC))
		return;
	CompletionNPC->SetInteractionPromptVisible(false);
	CompletionNPC->SetActorHiddenInGame(bAvailable ? bNPCOriginallyHidden : true);
	CompletionNPC->SetActorEnableCollision(bAvailable && bNPCOriginallyCollisionEnabled);
	CompletionNPC->SetActorTickEnabled(bAvailable && bNPCOriginallyTickEnabled);
	for (const auto& Child : NPCChildVisibility)
		if (Child.Key.IsValid())
			Child.Key->SetActorHiddenInGame(bAvailable ? Child.Value : true);
	if (bAvailable)
	{
		CompletionNPC->SetActorTransform(CompletionNPCTransform, false, nullptr, ETeleportType::TeleportPhysics);
		CompletionNPC->GetCharacterMovement()->SetMovementMode(static_cast<EMovementMode>(NPCOriginalMovementMode));
	}
	else
	{
		CompletionNPC->GetCharacterMovement()->StopMovementImmediately();
		CompletionNPC->GetCharacterMovement()->DisableMovement();
	}
}

// 기능: 자신과 선행 웨이브가 모두 완료됐을 때 NPC를 한 번 해제한다.
void ASynapseZombieWaveTrigger::TryRevealCompletionNPC()
{
	if (!bCompleted || bNPCReleased || !IsValid(CompletionNPC))
		return;
	for (ASynapseZombieWaveTrigger* Wave : RequiredClearedWaves)
		if (!IsValid(Wave) || !Wave->IsWaveCompleted())
			return;
	bNPCReleased = true;
	SetCompletionNPCAvailable(true);
	UE_LOG(LogTemp, Log, TEXT("[ZombieWave] %s all required waves cleared; NPC available"), *GetName());
}