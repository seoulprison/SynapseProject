// 파일 역할: 게임 월드의 충돌 지형과 추가 로드된 레벨을 파쿠르 검사 대상에 등록/해제한다.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SynapseTraversalWorldSubsystem.generated.h"

class ULevel;

// 게임 월드의 충돌 지형을 파쿠르 검사에 등록한다. 에셋/에디터 맵을 수정하거나 Tick하지 않는다.
UCLASS()
class SYNAPSEPROJECT_API USynapseTraversalWorldSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	void RegisterInitialLevels();
	void RegisterLevel(ULevel* Level, UWorld* World);
	FDelegateHandle LevelAddedHandle;
};