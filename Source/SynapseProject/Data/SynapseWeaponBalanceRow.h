// 학습 안내: FTableRowBase 기반 권총 숫자 프로필. 피해·조준 탐색 거리·장탄 수를 제공하며 적용은 플레이어 Data cpp가
// 담당한다. 함께 읽기: Docs/Study/09_DataTable_KO.md (실제 호출 흐름과 확인 문제). 파일 역할: 무기 밸런스 데이터테이블
// 행과 기존 권총 동작의 기본 수치를 정의한다.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "SynapseWeaponBalanceRow.generated.h"

/** Numeric weapon settings. Meshes, montages, full-damage distance and fire interval stay on the character Blueprint.
 */
// ==================================================
// 권총 숫자 프로필의 기본값
// 피해/카메라 조준 탐색 거리/장탄 수의 값 구조체와 검증 함수를 정의한다.
// ==================================================
USTRUCT(BlueprintType)
// [표의 행 타입] 피해/거리/장탄 수를 복사해 사용하는 값 구조체. 자체 발사 로직이나 UObject 수명은 없다.
struct SYNAPSEPROJECT_API FSynapseWeaponBalanceRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "0.0"))
	float FireDamage = 25.f;

	// Legacy aiming distance retained for existing data tables. The pistol now uses an engine-scale ray.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "1.0", Units = "cm"))
	float FireTraceDistance = 10000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "1"))
	int32 MagazineCapacity = 6;

	// Validate the whole row before applying it, including cooked builds without editor metadata.
	bool Validate(FString& OutError) const;
	// OutError의 &는 호출자가 준비한 문자열에 오류 설명을 쓰는 참조다. const는 이 행의 일반 멤버를 바꾸지 않는다.
};