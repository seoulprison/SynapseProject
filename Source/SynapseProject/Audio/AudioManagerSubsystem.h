// 파일 역할: GameInstance 수명 동안 BGM 채널과 무작위 부착 음향 재생을 관리한다.
// 책임: BGM 재생 상태와 랜덤 부착 음향 재생 요청을 모은다. 음향 에셋 자체를 생성하지는 않는다.
// 생성/수명: UGameInstanceSubsystem이므로 GameInstance의 서브시스템 컬렉션이 생성·종료한다.
// 참조 관계: BossRoomAudioSubsystem과 보스가 재생을 요청하고 PlayerController가 사망 화면에서 BGM 종료를 요청한다.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AudioManagerSubsystem.generated.h"

class USoundBase;
class UAudioComponent;
class USceneComponent;

// UCLASS/GENERATED_BODY는 UObject 계열 서비스의 타입 정보와 반영 코드를 연결한다.
// 별도의 AActor가 아니므로 월드 위치나 Actor Tick을 갖지 않는다.
UCLASS()
class SYNAPSEPROJECT_API UAudioManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// ==================================================
	// Subsystem Lifecycle
	// GameInstance가 관리하는 시작·종료에 맞춰 재생 참조를 정리한다.
	// ==================================================
	// 서브시스템 생명주기 훅 — 시작/종료 시 안전하게 정리하기 위해 오버라이드
	// Collection은 FSubsystemCollectionBase&: 엔진 컬렉션을 복사하지 않고 참조로 받는다.
	// override는 부모의 가상 함수와 시그니처가 일치하는지 확인한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ==================================================
	// Music and Attached Sound
	// 재생 요청을 엔진 AudioComponent 생성/페이드 함수에 전달한다.
	// ==================================================
	// BlueprintCallable은 BP에서도 같은 C++ 진입점을 호출하게 한다. 실제 BP 호출자는 소스만으로 알 수 없다.
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayBGM(USoundBase* NewTrack, float FadeInDuration = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void StopBGM(float FadeOutDuration = 1.0f);

	// 유효한 후보 중 하나만 같은 확률로 뽑아 재생한다. 연속 중복은 허용한다.
	// const TArray<USoundBase*>&는 배열 원본을 읽기 전용 참조로 받는다. 배열 요소는 음향 객체의 주소다.
	// const는 배열을 수정하지 못하게 하며, 각 USoundBase 객체까지 const로 바꾸는 문법은 아니다.
	// 반환 UAudioComponent*는 엔진이 만든 재생 객체의 포인터다. 실패하면 nullptr이며 호출자가 delete하지 않는다.
	UFUNCTION(BlueprintCallable, Category = "Audio")
	UAudioComponent* PlayRandomSoundAttached(const TArray<USoundBase*>& Sounds, USceneComponent* AttachToComponent,
	                                         float VolumeMultiplier = 1.0f);

private:
	// ==================================================
	// Reflected Playback References
	// 숫자/음향 데이터의 복사 대신 현재 재생 객체와 에셋을 참조한다.
	// ==================================================
	// UPROPERTY의 TObjectPtr 참조는 이 서브시스템이 살아 있는 동안 GC가 추적한다.
	// 강한 참조도 컴포넌트의 명시적 종료/파괴를 막지는 않는다. 사용 전 IsValid로 상태를 확인한다.
	UPROPERTY()
	TObjectPtr<UAudioComponent> BGMComponent;

	UPROPERTY()
	TObjectPtr<USoundBase> CurrentTrack;
};