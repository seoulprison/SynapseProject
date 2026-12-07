// 파일 역할: GameInstance 수명 동안 BGM 채널과 무작위 부착 음향 재생을 관리한다.
// 역할: GameInstance 음향 서비스의 생명주기와 엔진 재생 API 연결.
#include "AudioManagerSubsystem.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"

// ==================================================
// Subsystem Lifecycle
// 엔진이 생성한 서비스의 초기화와 종료. BeginPlay/EndPlay를 가진 Actor와 훅 이름이 다르다.
// ==================================================
// 호출 주체: GameInstance의 서브시스템 컬렉션. Super는 부모의 초기화도 유지한다.
void UAudioManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	BGMComponent = nullptr;
	CurrentTrack = nullptr;
}

void UAudioManagerSubsystem::Deinitialize()
{
	// TObjectPtr 자체는 남아 있어도 UObject가 종료 중일 수 있어 nullptr 검사보다 넓은 IsValid를 사용한다.
	if (IsValid(BGMComponent))
	{
		BGMComponent->Stop();
		BGMComponent = nullptr;
	}
	CurrentTrack = nullptr;
	Super::Deinitialize();
}

// ==================================================
// Background Music
// 같은 곡 중복 시작을 피하고 이전 곡 종료/새 곡 시작을 요청한다.
// ==================================================
// 역할: 음향 에셋을 받아 2D 재생 컴포넌트를 만들고 페이드 인한다.
// 호출 주체: BossRoomAudioSubsystem::OnWorldBeginPlay에서 확인되며 BP 호출도 가능하다.
// 입력: NewTrack은 기존 USoundBase 에셋의 빌린 포인터, FadeInDuration은 초 단위 값이다.
// 흐름: null 거절 → 같은 곡 확인 → 이전 곡 페이드 아웃 → 새 컴포넌트 생성 → 재생/참조 기록.
// 수명: CreateSound2D의 월드 지속 옵션은 false, 자동 파괴 옵션은 true다. 서비스와 재생 객체 수명이 같지 않다.
void UAudioManagerSubsystem::PlayBGM(USoundBase* NewTrack, float FadeInDuration)
{
	if (!NewTrack)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayBGM called with null NewTrack"));
		return;
	}

	if (NewTrack == CurrentTrack && IsValid(BGMComponent) && BGMComponent->IsPlaying())
	{
		return; // 이미 같은 곡이 재생 중이면 재시작하지 않음
	}

	if (IsValid(BGMComponent) && BGMComponent->IsPlaying())
	{
		BGMComponent->FadeOut(FadeInDuration, 0.0f);
	}

	// 맵을 떠나면 월드의 오디오 정리와 함께 종료한다.
	BGMComponent = UGameplayStatics::CreateSound2D(this, NewTrack, 1.f, 1.f, 0.f, nullptr, false, true);
	if (BGMComponent)
	{
		BGMComponent->FadeIn(FadeInDuration, 1.0f);
		CurrentTrack = NewTrack;
		// *NewTrack->GetPathName(): FString의 operator*가 로그용 TCHAR 문자열 포인터를 제공한다.
		// USoundBase 포인터를 역참조하는 *가 아니며, GetPathName()의 문자열 결과에 적용된다.
		UE_LOG(LogTemp, Log, TEXT("BGM started: %s (Playing=%d, Looping=%d)"), *NewTrack->GetPathName(),
		       BGMComponent->IsPlaying(), NewTrack->IsLooping());
	}
}

// StopBGM은 페이드 종료 요청이다. 이 함수 안에서 메모리를 즉시 delete하는 것이 아니다.
void UAudioManagerSubsystem::StopBGM(float FadeOutDuration)
{
	if (IsValid(BGMComponent))
	{
		BGMComponent->FadeOut(FadeOutDuration, 0.0f);
		CurrentTrack = nullptr;
	}
}

// ==================================================
// Random Attached Sound
// 위치를 따라갈 컴포넌트와 유효한 음향 후보를 검사한 뒤 하나를 재생한다.
// ==================================================
// 역할: 유효 후보 목록을 별도 지역 TArray에 만들고 엔진의 SpawnSoundAttached로 넘긴다.
// 입력: Sounds는 읽기 전용 배열 참조, AttachToComponent는 부착할 기존 SceneComponent 포인터다.
// 출력: 새 재생 UAudioComponent의 주소 또는 nullptr. 지역 배열이 사라져도 재생 객체를 직접 삭제하지 않는다.
// 호출 주체: 보스의 공격/추적/가시 음향 도우미. BlueprintCallable이므로 BP 호출도 가능하다.
UAudioComponent* UAudioManagerSubsystem::PlayRandomSoundAttached(const TArray<USoundBase*>& Sounds,
                                                                 USceneComponent* AttachToComponent,
                                                                 float VolumeMultiplier)
{
	if (!IsValid(AttachToComponent))
	{
		return nullptr;
	}

	// 배열 자체는 지역 값 객체이며 요소에는 기존 UObject 주소가 들어간다.
	// 이 지역 TArray는 UPROPERTY가 아니고 에셋 소유권을 인수하지 않는다.
	TArray<USoundBase*> ValidSounds;
	for (USoundBase* Sound : Sounds)
	{
		if (IsValid(Sound))
		{
			ValidSounds.Add(Sound);
		}
	}
	if (ValidSounds.IsEmpty())
	{
		return nullptr;
	}

	return UGameplayStatics::SpawnSoundAttached(
	    ValidSounds[FMath::RandHelper(ValidSounds.Num())], AttachToComponent, NAME_None, FVector::ZeroVector,
	    FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true, FMath::Max(VolumeMultiplier, 0.f));
}