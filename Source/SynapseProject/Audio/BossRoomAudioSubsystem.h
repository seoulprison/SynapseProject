// 파일 역할: 보스룸 월드의 시작을 감지해 GameInstance 음향 서비스에 BGM 재생을 요청한다.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BossRoomAudioSubsystem.generated.h"

class USoundCue;

// 보스룸 플레이 시작 시 BGM을 요청한다. 에디터 미리보기에서는 재생하지 않는다.
// 생성/소유: UWorldSubsystem 컬렉션이 월드마다 생성·관리한다. GameInstance의 AudioManager와 수명이 다르다.
// 관계: UWorld → 이 서비스 → GameInstance → UAudioManagerSubsystem → BGM AudioComponent.
// UCLASS/GENERATED_BODY는 UObject 기반 서브시스템을 엔진 타입 체계에 연결한다.
UCLASS()
class SYNAPSEPROJECT_API UBossRoomAudioSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// ==================================================
	// Asset Defaults and World Startup
	// 생성자는 기본 곡을 찾고 실제 재생은 플레이 시작 시점에 요청한다.
	// ==================================================
	UBossRoomAudioSubsystem();
	// UWorld&는 이미 존재하는 월드의 참조다. 월드를 복사하거나 새로 소유하지 않는다.
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	// const 멤버 함수로, 서비스 상태를 바꾸지 않고 지원하는 WorldType enum 값만 판정한다.
	// virtual/override는 부모가 이 판정 함수를 호출할 때 현재 구현이 선택되게 한다.
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	// UPROPERTY+TObjectPtr는 찾아 둔 SoundCue 에셋 참조를 GC가 추적하도록 한다. 음향 내용 전체를 복사하지 않는다.
	UPROPERTY()
	TObjectPtr<USoundCue> BossRoomMusic;
};