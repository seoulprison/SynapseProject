// 파일 역할: 보스룸 월드의 시작을 감지해 GameInstance 음향 서비스에 BGM 재생을 요청한다.
// 역할: 보스룸 월드의 시작을 GameInstance 음향 서비스에 전달한다.
#include "Audio/BossRoomAudioSubsystem.h"

#include "Audio/AudioManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundCue.h"
#include "UObject/ConstructorHelpers.h"

// ==================================================
// Default Asset Lookup
// CDO/인스턴스 구성 단계의 기본 에셋 참조. 여기서는 재생하지 않는다.
// ==================================================
// static 지역 FObjectFinder는 같은 클래스 생성마다 검색 도우미를 새로 초기화하지 않도록 공유한다.
// MusicFinder는 값 객체이므로 .Object로 결과 포인터를 읽어 반영된 BossRoomMusic에 보관한다.
UBossRoomAudioSubsystem::UBossRoomAudioSubsystem()
{
	static ConstructorHelpers::FObjectFinder<USoundCue> MusicFinder(
	    TEXT("/Game/_Assets/Audio/BossChase/Dead_by_Daylight_The_Demogorgon_Chase_Music_KLICKAUD_Cue."
	         "Dead_by_Daylight_The_Demogorgon_Chase_Music_KLICKAUD_Cue"));
	BossRoomMusic = MusicFinder.Object;
}

// ==================================================
// World Eligibility and Playback
// 플레이 월드와 맵 이름을 확인해 지정된 보스룸에서만 재생을 요청한다.
// ==================================================
// EWorldType::Type은 월드 종류 enum이다. 소스에서 Game과 PIE만 허용한다.
bool UBossRoomAudioSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// 역할: 전용 서버/다른 맵을 제외하고 PlayBGM까지 연결한다.
// 호출 주체/시점: 엔진의 월드 플레이 시작. 입력 InWorld는 엔진이 관리하는 UWorld의 참조다.
// 흐름: 부모 처리 → 서버/맵 조건 → GameInstance 조회 → AudioManager 조회 → 재생 요청.
// 주의: nullptr 조회 결과가 있을 수 있어 각 if 안에서만 ->를 사용한다.
void UBossRoomAudioSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// PIE에서 붙는 UEDPIE 접두사를 제거한 맵 이름으로 검사한다.
	// InWorld.는 참조를 통한 객체 접근, &InWorld는 그 객체 주소를 만드는 표현식이다.
	// GetCurrentLevelName의 월드 컨텍스트 포인터 인자에 전달하며 새 월드 복사나 참조 선언이 아니다.
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(&InWorld, true);
	if (InWorld.IsNetMode(NM_DedicatedServer) ||
	    (LevelName != TEXT("BossRoom_Test") && LevelName != TEXT("Lvl_BossFight")))
	{
		return;
	}
	if (UGameInstance* GameInstance = InWorld.GetGameInstance())
	{
		if (UAudioManagerSubsystem* Audio = GameInstance->GetSubsystem<UAudioManagerSubsystem>())
		{
			Audio->PlayBGM(BossRoomMusic);
		}
	}
}