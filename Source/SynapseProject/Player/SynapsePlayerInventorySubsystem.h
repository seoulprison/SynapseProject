// 파일 역할: 맵보다 오래 유지되는 게임 인스턴스에 플레이어의 권총과 남은 탄약을 보관한다.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SynapsePlayerInventorySubsystem.generated.h"

class UStaticMesh;

UCLASS()
class SYNAPSEPROJECT_API USynapsePlayerInventorySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void StorePistol(UStaticMesh* Mesh, int32 Ammo);
	// 새 게임에서 초기화한다. 맵 이동이나 같은 맵 재시작에서는 유지한다.
	void ResetForNewGame();
	UStaticMesh* GetPistolMesh() const { return PistolMesh.Get(); }
	int32 GetPistolAmmo() const { return PistolAmmo; }

private:
	// 에셋 참조만 유지한다. 이전 맵의 캐릭터/컴포넌트를 붙잡지 않는다.
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> PistolMesh;
	int32 PistolAmmo = 0;
};