// 파일 역할: 주변 NPC를 확장하여 문장 순서와 반복 대사를 관리한다. 실제 화면 표시는 상호작용한 플레이어의 컨트롤러에
// 요청한다. 학습 안내: 주변 NPC를 상속하여 대사 순서와 화면 상호작용 안내를 추가한다. 연결해서 읽기: 상호작용 Pawn의
// SynapseProjectPlayerController에 ShowDialogue를 요청한 뒤 배회를 잠시 멈춘다. 구분할 점: 대사는 CDO의 배열을 const
// 참조로 읽으며, 표시 성공 후에만 인스턴스 대사 인덱스가 증가한다. 수명/이벤트 읽기: Super:: 호출은 부모의
// 초기화·정리·이벤트 처리를 유지한 뒤 이 클래스의 동작을 이어 주는 부분이다. 생성/소유 읽기: CreateDefaultSubobject는
// 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다. 타입/주소 읽기: Cast<T>는 기존
// 객체를 T로 다룰 수 있는지 검사하여 포인터를 돌려준다. 실패 시 nullptr이며 새 객체를 만들지 않는다.

#include "SynapseDialogueNPC.h"

#include "GameFramework/Pawn.h"
#include "Player/SynapseProjectPlayerController.h"
#include "SynapseProject.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "UI/SynapseInteractionPromptWidget.h"
#include "Cinematics/SynapseDormSlumIntroDirector.h"
#include "LevelSequence.h"
#include "AIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"

// ==================================================
// 대화 NPC 구성과 안내 컴포넌트
// 상호작용 Pawn의 SynapseProjectPlayerController에 ShowDialogue를 요청한 뒤 배회를 잠시 멈춘다.
// ==================================================
// 기능: 대화 NPC 구성: 기본 대사와 반복 대사·표시 이름을 설정하고 머리 위 상호작용 안내 위젯을 만든다.
ASynapseDialogueNPC::ASynapseDialogueNPC()
{
	DialogueAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("DialogueAudio"));
	DialogueAudio->SetupAttachment(RootComponent);
	DialogueAudio->bAutoActivate = false;
	DialogueAudio->bIsUISound = true;
	// 기존 NPCMesh가 부착된 이름을 유지하면서 Character의 캡슐 아래에 연결.
	InteractableMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InteractableMesh"));
	InteractableMesh->SetupAttachment(RootComponent);
	InteractableMesh->SetMobility(EComponentMobility::Movable);
	InteractableMesh->SetCollisionProfileName(TEXT("BlockAll"));

	// 대사 목록에 기본 문장 한 개를 추가.
	DialogueLines.Add(NSLOCTEXT("SynapseDialogue", "DefaultGreeting", "무슨 일이시죠?"));

	// 첫 대화를 모두 본 이후 사용할 기본 문장.
	RepeatDialogueText =
	    NSLOCTEXT("SynapseDialogue", "DefaultRepeatDialogue", "접선자가 기다리고 있습니다. 서두르세요.");

	// NPC 이름의 기본값.
	NPCDisplayName = NSLOCTEXT("SynapseInteraction", "DefaultsNPCName", "방랑자");

	// 1. 안내 위젯을 표시할 컴포넌트 생성.
	InteractionPromptComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractionPromptComponent"));

	// 2. NPC의 루트에 부착하고 위쪽으로 배치.
	InteractionPromptComponent->SetupAttachment(RootComponent);

	InteractionPromptComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));

	// 3. NPC 위치를 따라가면서 화면 방향으로 표시.
	InteractionPromptComponent->SetWidgetSpace(EWidgetSpace::Screen);

	// 4. 컴포넌트가 사용할 위젯 클래스 지정.
	InteractionPromptComponent->SetWidgetClass(USynapseInteractionPromptWidget::StaticClass());

	// 5. 내용에 맞는 크기와 배치 기준점 설정.
	InteractionPromptComponent->SetDrawAtDesiredSize(true);

	InteractionPromptComponent->SetPivot(FVector2D(0.5f, 1.0f));

	// 6. 안내 UI는 충돌하지 않으며, 처음에는 숨긴다.
	InteractionPromptComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	InteractionPromptComponent->SetVisibility(false);
}

// ==================================================
// 대사 선택과 화면 표시 요청
// 상호작용 가능 여부와 CDO 대사를 읽고 표시 성공 뒤 배회 정지·대사 진행을 처리한다.
// ==================================================
// 기능: NPC의 상호작용 활성 여부와 부모의 요청자 유효 조건을 함께 검사한다.
bool ASynapseDialogueNPC::CanInteract(AActor* InInteractor) const
{
	return !IsHidden() && bInteractionEnabled && !bDepartureStarted && Super::CanInteract(InInteractor);
}

// 기능: 대화 진행: 클래스 기본 대사에서 현재 문장을 선택한다. 플레이어 화면에 표시가 성공했을 때만 대사 인덱스를
// 증가시키고 배회를 잠시 멈춘다.
bool ASynapseDialogueNPC::Interact(AActor* InInteractor)
{
	// 부모에게서 물려받은 상호작용 조건 확인. 상호작용 가능한 요청인지 확인
	if (!CanInteract(InInteractor))
	{
		return false;
	}
	if (DialogueAudio && DialogueAudio->IsPlaying())
		return false;

	// 대사 설정은 NPC별 Blueprint의 Class Defaults를 기준으로 읽는다.
	// 이전에 배치된 인스턴스에 저장된 오래된 대사 배열은 사용하지 않는다.
	// 학습 포인트: const 포인터: CDO 주소를 읽는다. 이 포인터를 통해 기본 객체를 수정하지 않으며 새 대화 NPC를 생성하지
	// 않는다.
	const ASynapseDialogueNPC* DialogueDefaults = GetClass()->GetDefaultObject<ASynapseDialogueNPC>();
	// 학습 포인트: const 참조: CDO 배열의 원본을 복사하지 않고 읽는다. 인스턴스 진행 상태 CurrentDialogueIndex와 기본
	// 대사 데이터를 분리한다.
	const TArray<FText>& ActiveDialogueLines = DialogueDefaults->DialogueLines;

	// 대사가 비어있으면 실행하지 않음.
	if (ActiveDialogueLines.IsEmpty())
	{
		return false;
	}

	// 첫 대화에서 아직 보여줄 문장이 남아 있는지 확인.
	const bool bHasNextLine = ActiveDialogueLines.IsValidIndex(CurrentDialogueIndex);

	// 출발은 '마지막 문장 표시'와 별개의 재상호작용이다. 마지막 자막이 끝난 뒤에만 허용한다.
	APawn* DeparturePawn = Cast<APawn>(InInteractor);
	ASynapseProjectPlayerController* DeparturePC =
	    DeparturePawn ? Cast<ASynapseProjectPlayerController>(DeparturePawn->GetController()) : nullptr;
	if (!bHasNextLine && !DepartureSequence.IsNull())
	{
		if (!DeparturePC || DeparturePC->IsDialogueVisible() || !DepartureSequence.LoadSynchronous() ||
		    DepartureMap.IsNull())
			return false;
		// BeginPlay 자동 재생 전에 시퀀스와 맵을 설정해야 하므로 Deferred Spawn을 쓴다.
		ASynapseDormSlumIntroDirector* Director = GetWorld()->SpawnActorDeferred<ASynapseDormSlumIntroDirector>(
		    ASynapseDormSlumIntroDirector::StaticClass(), FTransform::Identity);
		if (!Director)
			return false;
		Director->bAutoPlay = false;
		Director->IntroSequence = DepartureSequence;
		Director->NextMap = DepartureMap;
		Director->BoundActor = this;
		Director->ActorBindingTag = TEXT("DepartureNPC");
		Director->CallLine = NSLOCTEXT("SurvivorDeparture", "LetsGo", "좋아, 가보자.");
		Director->CallStartSeconds = 1.7f;
		Director->CallEndSeconds = 4.0f;
		if (!bUseDepartureDialogue)
		{
			Director->CallLine = FText::GetEmpty();
			Director->CallStartSeconds = 0.0f;
			Director->CallEndSeconds = 0.0f;
		}
		Director->FinishSpawning(FTransform::Identity);
		Director->StartIntro();
		if (!Director->IsIntroPlaying())
		{
			Director->Destroy();
			return false;
		}
		bDepartureStarted = true;
		SetInteractionPromptVisible(false);
		// Sequencer가 실제 NPC의 몸을 제어하는 동안 배회/AI 이동은 멈춘다.
		if (AmbientBehavior)
			AmbientBehavior->SetComponentTickEnabled(false);
		if (AAIController* AI = Cast<AAIController>(GetController()))
			AI->StopMovement();
		GetCharacterMovement()->DisableMovement();
		return true;
	}

	FText Message;

	if (bHasNextLine)
	{
		// 남아 있으면 현재 순서의 대사 선택.
		Message = ActiveDialogueLines[CurrentDialogueIndex];
	}
	else
	{
		// 모두 보여줬으면 후속 대사 선택.
		Message = DialogueDefaults->RepeatDialogueText;
	}

	// 상호작용한 플레이어의 위젯에 표시한 경우에만 대화를 진행한다.
	APawn* InteractingPawn = Cast<APawn>(InInteractor);
	ASynapseProjectPlayerController* PlayerController =
	    InteractingPawn ? Cast<ASynapseProjectPlayerController>(InteractingPawn->GetController()) : nullptr;
	// 학습 포인트: 유효성/흐름: 왼쪽 검사 실패 시 단축 평가로 -> 호출을 건너뛴다. 표시 실패는 인덱스 증가 전 반환한다.
	if (!IsValid(PlayerController) || !PlayerController->ShowDialogue(Message))
	{
		return false;
	}

	float DialogueSeconds = 5.0f;
	if (bHasNextLine && DialogueDefaults->DialogueVoices.IsValidIndex(CurrentDialogueIndex))
	{
		if (USoundBase* Voice = DialogueDefaults->DialogueVoices[CurrentDialogueIndex].LoadSynchronous())
		{
			DialogueAudio->SetSound(Voice);
			DialogueAudio->Play();
			DialogueSeconds = FMath::Max(5.0f, Voice->GetDuration() + 0.3f);
			PlayerController->ExtendDialogueDisplay(DialogueSeconds);
		}
	}
	if (IsValid(AmbientBehavior))
	{
		AmbientBehavior->PauseForInteraction(DialogueSeconds);
	}

	UE_LOG(LogSynapseProject, Log, TEXT("NPC dialogue: %s | Index: %d | %s"), *GetName(), CurrentDialogueIndex,
	       *Message.ToString());

	// 첫 대사를 표시했을 때만 다음 순서로 이동.
	if (bHasNextLine)
	{
		++CurrentDialogueIndex;
	}

	return true;
}

// ==================================================
// 대화 대상 안내 표시
// 위젯 컴포넌트의 실제 위젯에 대상 이름·힌트를 전달하고 표시 여부를 바꾼다.
// ==================================================
// 기능: 대화 안내 표시: 위젯에 NPC 이름과 대화 키를 전달한 뒤 표시 여부를 바꾼다.
void ASynapseDialogueNPC::SetInteractionPromptVisible(bool bVisible)
{
	if (!IsValid(InteractionPromptComponent))
	{
		return;
	}

	// 표시할 때 NPC이름도 위젯에 전달한다.
	if (bVisible)
	{
		// 아직 위젯이 생성되지 않았다면 초기화한다.
		InteractionPromptComponent->InitWidget();

		USynapseInteractionPromptWidget* PromptWidget =
		    Cast<USynapseInteractionPromptWidget>(InteractionPromptComponent->GetUserWidgetObject());

		if (PromptWidget)
		{
			const ASynapseDialogueNPC* Defaults = GetClass()->GetDefaultObject<ASynapseDialogueNPC>();

			PromptWidget->SetTargetName(Defaults->NPCDisplayName);
			PromptWidget->SetHintText(NSLOCTEXT("SynapseInteraction", "TalkHint", "[E] 대화"));
		}
	}

	InteractionPromptComponent->SetVisibility(bVisible);
}