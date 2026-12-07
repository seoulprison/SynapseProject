// 파일 역할: 상호작용 물체의 기본 메시·충돌·안내를 제공한다. 회복 아이템과 무기 아이템은 이를 상속하여 실행 내용을
// 확장한다.
#include "SynapseInteractableActor.h"

#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "UI/SynapseInteractionPromptWidget.h"
#include "SynapseProject.h"
#include "Engine/Engine.h"

// ==================================================
// 물체 메시와 안내 컴포넌트
// 루트 메시·충돌·표시 문구·화면 방향의 안내 위젯을 구성한다.
// ==================================================
// 기능: 기본 상호작용 물체: 루트 메시·충돌·이름·조작 힌트와 화면 방향의 안내 위젯을 구성한다.
ASynapseInteractableActor::ASynapseInteractableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractableMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InteractableMesh"));

	// 생성자 기본 하위 객체를 루트로 지정한다. 메시와 안내 컴포넌트는 액터 구성에 속한다.
	SetRootComponent(InteractableMesh);

	InteractableMesh->SetMobility(EComponentMobility::Movable);
	InteractableMesh->SetCollisionProfileName(TEXT("BlockAll"));

	InteractionDisplayName = NSLOCTEXT("SynapseInteraction", "DefaultObjectName", "상호작용 물체");
	InteractionHint = NSLOCTEXT("SynapseInteraction", "DefaultObjectHint", "[E] 상호작용");

	InteractionPromptComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractionPromptComponent"));
	InteractionPromptComponent->SetupAttachment(RootComponent);
	InteractionPromptComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 30.0f));
	InteractionPromptComponent->SetWidgetSpace(EWidgetSpace::Screen);
	InteractionPromptComponent->SetWidgetClass(USynapseInteractionPromptWidget::StaticClass());
	InteractionPromptComponent->SetDrawAtDesiredSize(true);
	InteractionPromptComponent->SetPivot(FVector2D(0.5f, 1.0f));
	InteractionPromptComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InteractionPromptComponent->SetVisibility(false);
}

// ==================================================
// 기본 조건과 상호작용 실행
// 유효한 외부 요청자를 허용하고 기본 실행은 화면과 로그에 표시한다.
// ==================================================
// 기능: 상호작용 허용 검사: 활성 상태이며 유효한 다른 액터가 요청했는지 확인한다.
bool ASynapseInteractableActor::CanInteract(AActor* InInteractor) const
{
	// this는 아이템 자신, InInteractor는 요청한 외부 액터다. nullptr/자기 자신/비활성 상태를 거른다.
	return bInteractionEnabled && IsValid(InInteractor) && InInteractor != this;
}

// 기능: 기본 실행: 조건을 확인한 뒤 화면과 로그에 요청을 표시한다. 실제 아이템 기능은 자식 클래스에서 확장한다.
bool ASynapseInteractableActor::Interact(AActor* InInteractor)
{
	if (!CanInteract(InInteractor))
	{
		return false;
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(1001, 5.0f, FColor::Yellow, TEXT("상호작용이 전달되었습니다."));
	}

	UE_LOG(LogSynapseProject, Log, TEXT("InteractionL: %s -> %s"), *GetNameSafe(InInteractor), *GetName());

	return true;
}

// ==================================================
// 클래스 기본 안내 표시
// 실제 위젯에 CDO의 이름·힌트를 전달하고 표시 여부를 바꾼다.
// ==================================================
// 기능: 안내 표시: 클래스 기본값의 이름·힌트를 위젯에 전달하고 표시 여부를 변경한다.
void ASynapseInteractableActor::SetInteractionPromptVisible(bool bVisible)
{
	if (!IsValid(InteractionPromptComponent))
	{
		return;
	}

	if (bVisible)
	{
		// WidgetComponent가 실제 UUserWidget을 준비한다. 아래 Cast로 기존 안내 위젯을 조회해 텍스트를 전달한다.
		InteractionPromptComponent->InitWidget();
		if (USynapseInteractionPromptWidget* PromptWidget =
		        Cast<USynapseInteractionPromptWidget>(InteractionPromptComponent->GetUserWidgetObject()))
		{
			// CDO는 클래스 기본값 객체다. 새 아이템을 생성하는 API가 아니며 const 포인터로 읽기만 한다.
			const ASynapseInteractableActor* Defaults = GetClass()->GetDefaultObject<ASynapseInteractableActor>();
			PromptWidget->SetTargetName(Defaults->InteractionDisplayName);
			PromptWidget->SetHintText(Defaults->InteractionHint);
		}
	}

	InteractionPromptComponent->SetVisibility(bVisible);
}