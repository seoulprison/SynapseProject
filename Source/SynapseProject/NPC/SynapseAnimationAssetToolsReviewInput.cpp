// 파일 역할: 로컬 플레이어 입력 서브시스템 조회와 게임 월드 시험 키 입력 도구.
// 학습 안내: 애니메이션·블루프린트·내비·시험 입력 보조 함수들을 제공하는 정적 함수 모음이다.
// 연결해서 읽기: 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// 구분할 점: WITH_EDITOR 구간과 런타임 함수를 구분한다. MarkPackageDirty는 변경 표시이며 디스크 저장이 아니다.
// 구현 읽기: 시험 입력 전용 cpp: 로컬 플레이어의 EnhancedInput 서브시스템 조회와 에디터 게임 월드의 모의 키 전달을
// 제공한다. 구현 읽기: GetPlayerInputSubsystem은 조회이고 SendReviewKey는 InputKey 호출이다. 실제 입력 액션 자산 연결은
// 외부 설정이다.

#include "SynapseAnimationAssetTools.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"

// ==================================================
// 로컬 입력 서브시스템과 모의 키
// 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// ==================================================
// 기능: 로컬 플레이어의 향상된 입력 서브시스템을 반환한다. 컨트롤러나 로컬 플레이어가 없으면 nullptr이다.
UObject* USynapseAnimationAssetTools::GetPlayerInputSubsystem(APlayerController* PC)
{
	return PC && PC->GetLocalPlayer()
	           ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer())
	           : nullptr;
}

// 기능: 에디터 실행 시험: 유효한 게임 월드의 컨트롤러에 키 누름·해제 또는 축 입력을 모의 전달한다.
bool USynapseAnimationAssetTools::SendReviewKey(APlayerController* PC, FName KeyName, float Amount, bool bPressed)
{
#if WITH_EDITOR
	if (!PC || !PC->GetWorld() || !PC->GetWorld()->IsGameWorld())
	{
		return false;
	}
	const FKey Key(KeyName);
	if (!Key.IsValid())
	{
		return false;
	}
	FInputKeyEventArgs Args = FInputKeyEventArgs::CreateSimulated(
	    Key, Key.IsAnalog() ? IE_Axis : (bPressed ? IE_Pressed : IE_Released), Amount, 1);
	Args.DeltaTime = PC->GetWorld()->GetDeltaSeconds();
	return PC->InputKey(Args);
#else
	return false;
#endif
}