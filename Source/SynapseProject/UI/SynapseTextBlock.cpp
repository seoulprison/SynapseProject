// 파일 역할: 공통 글꼴 설정을 제공하는 텍스트 블록. 대화와 상호작용 안내가 같은 텍스트 기본값을 사용하게 한다.
#include "SynapseTextBlock.h"

#include "Engine/Font.h"
#include "UObject/ConstructorHelpers.h"

// ==================================================
// 프로젝트 공통 텍스트 폰트
// 부모 초기화 뒤 기본 글꼴 값을 설정해 대화와 안내가 공유하도록 한다.
// ==================================================
// 기능: 생성자: 프로젝트 공통 텍스트 위젯의 기본 글꼴을 지정한다.
USynapseTextBlock::USynapseTextBlock(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UFont> FontAsset(
	    TEXT("/Game/_Assets/Synapse/UI/Fonts/윤고딕320_Font.윤고딕320_Font"));

	if (FontAsset.Succeeded())
	{
		FSlateFontInfo FontInfo = GetFont();
		// FontInfo는 기존 폰트 설정의 값 복사다. 지역 값 수정 후 SetFont로 실제 위젯에 다시 적용한다.

		FontInfo.FontObject = FontAsset.Object;
		FontInfo.TypefaceFontName = NAME_None;
		FontInfo.Size = 24;

		SetFont(FontInfo);
	}
}