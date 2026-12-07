// 파일 역할: 주변 NPC를 확장하여 문장 순서와 반복 대사를 관리한다. 실제 화면 표시는 상호작용한 플레이어의 컨트롤러에
// 요청한다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다. 학습 안내: 주변
// NPC를 상속하여 대사 순서와 화면 상호작용 안내를 추가한다. 연결해서 읽기: 상호작용 Pawn의
// SynapseProjectPlayerController에 ShowDialogue를 요청한 뒤 배회를 잠시 멈춘다. 구분할 점: 대사는 CDO의 배열을 const
// 참조로 읽으며, 표시 성공 후에만 인스턴스 대사 인덱스가 증가한다. UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이
// 타입의 리플렉션 코드를 생성하도록 연결한다. UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기
// 플래그는 에디터·BP 접근 조건을 정한다. 포인터 읽기: TObjectPtr<T>는 객체 참조를 감싼 타입이다. UPROPERTY와 함께
// 추적되며 .Get()은 T* 접근을 제공한다. C++ 상속 읽기: virtual은 실제 객체 타입의 구현을 호출하게 하고, override는
// 부모/인터페이스와 시그니처가 맞는지 검사한다. 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가
// 만들어지지는 않는다.

#pragma once

#include "CoreMinimal.h"
#include "NPC/SynapseAmbientBehavior.h"
#include "SynapseDialogueNPC.generated.h"

class UWidgetComponent;
class ULevelSequence;
class UWorld;
class USoundBase;
class UAudioComponent;

// ==================================================
// 대화 NPC 구성과 안내 컴포넌트
// 상호작용 Pawn의 SynapseProjectPlayerController에 ShowDialogue를 요청한 뒤 배회를 잠시 멈춘다.
// ==================================================
UCLASS(Blueprintable)
class SYNAPSEPROJECT_API ASynapseDialogueNPC : public ASynapseAmbientNPC
{
	GENERATED_BODY()

public:
	ASynapseDialogueNPC();

	// NPC의 상호작용 활성 여부와 부모의 요청자 유효 조건을 함께 검사한다.
	virtual bool CanInteract(AActor* InInteractor) const override;

	// 대화 진행: 클래스 기본 대사에서 현재 문장을 선택한다. 플레이어 화면에 표시가 성공했을 때만 대사 인덱스를
	// 증가시키고 배회를 잠시 멈춘다.
	virtual bool Interact(AActor* InInteractor) override;

	// 상호작용 안내를 표시하거나 숨긴다.
	//  대화 안내 표시: 위젯에 NPC 이름과 대화 키를 전달한 뒤 표시 여부를 바꾼다.
	virtual void SetInteractionPromptVisible(bool bVisible) override;

	// 이 인스턴스만 첫 대화가 끝난 뒤 출발 컷씬을 사용한다. 비어 있으면 기존 반복 대사 유지.
	UPROPERTY(EditAnywhere, Category = "Dialogue|Departure")
	TSoftObjectPtr<ULevelSequence> DepartureSequence;

	UPROPERTY(EditAnywhere, Category = "Dialogue|Departure")
	TSoftObjectPtr<UWorld> DepartureMap;

	UPROPERTY(EditDefaultsOnly, Category = "Dialogue|Voice")
	TArray<TSoftObjectPtr<USoundBase>> DialogueVoices;

	// 기존 출발 대사는 기본값으로 보존하고, 말없이 걷는 컷씬은 false로 설정한다.
	UPROPERTY(EditAnywhere, Category = "Dialogue|Departure")
	bool bUseDepartureDialogue = true;

private:
	// 기존 대화 Blueprint의 메시와 부착 관계를 보존하는 컴포넌트.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UStaticMeshComponent> InteractableMesh;

	UPROPERTY(EditAnywhere, Category = "Interaction")
	bool bInteractionEnabled = true;

	// 처음 대화할 때 순서대로 표시할 문장들.
	UPROPERTY(EditDefaultsOnly, Category = "Dialogue", meta = (MultiLine = "true"))
	TArray<FText> DialogueLines;

	// 첫 대화를 끝낸 뒤 반복할 문장
	UPROPERTY(EditDefaultsOnly, Category = "Dialogue", meta = (MultiLine = "true"))
	FText RepeatDialogueText;

	// 다음에 표시할 첫 대화의 위치
	int32 CurrentDialogueIndex = 0;
	bool bDepartureStarted = false;

	UPROPERTY(VisibleAnywhere, Category = "Dialogue|Voice")
	TObjectPtr<UAudioComponent> DialogueAudio;

	// NPC의 머리 위에 안내 위젯을 표시하는 컴포넌트.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> InteractionPromptComponent;

	// NPC 별 Blueprint의 Class Defaults에서 설정할 이름.
	UPROPERTY(EditDefaultsOnly, Category = "Dialogue")
	FText NPCDisplayName;
};