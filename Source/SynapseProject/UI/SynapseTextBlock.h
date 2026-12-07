// 파일 역할: 공통 글꼴 설정을 제공하는 텍스트 블록. 대화와 상호작용 안내가 같은 텍스트 기본값을 사용하게 한다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
#pragma once

#include "CoreMinimal.h"
#include "Components/TextBlock.h"
#include "SynapseTextBlock.generated.h"

// ==================================================
// 공통 텍스트 기본 구성
// UTextBlock 기능을 상속하며 생성자가 부모 초기화와 기본 폰트를 연결한다.
// ==================================================
// 대화/안내 WidgetTree가 이 종류의 텍스트를 생성한다. UTextBlock 기능을 상속하고 기본 폰트만 설정한다.
// DisplayName은 에디터 표시 이름이며 C++ 클래스 이름을 바꾸지 않는다.
UCLASS(meta = (DisplayName = "Synapse Text"))
class SYNAPSEPROJECT_API USynapseTextBlock : public UTextBlock
{
	GENERATED_BODY()

public:
	// 생성자가 받은 엔진 초기화 정보를 const 참조로 부모에게 전달한다.
	USynapseTextBlock(const FObjectInitializer& ObjectInitializer);
};