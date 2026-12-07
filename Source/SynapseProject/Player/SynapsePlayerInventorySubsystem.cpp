// 파일 역할: 실행 중 권총 소유권과 탄약 스냅샷을 갱신한다. 디스크 저장 기능은 아니다.
#include "Player/SynapsePlayerInventorySubsystem.h"
#include "Engine/StaticMesh.h"

void USynapsePlayerInventorySubsystem::StorePistol(UStaticMesh* Mesh, int32 Ammo)
{
	PistolMesh = Mesh;
	PistolAmmo = IsValid(Mesh) ? FMath::Max(Ammo, 0) : 0;
}

void USynapsePlayerInventorySubsystem::ResetForNewGame()
{
	StorePistol(nullptr, 0);
}