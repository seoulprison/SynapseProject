// 파일 역할: FTableRowBase 기반 권총 숫자 프로필. 피해·조준 탐색 거리·장탄 수를 제공하며 적용은 플레이어 Data cpp가
// 담당한다. 학습 안내: FTableRowBase 기반 권총 숫자 프로필. 피해·조준 탐색 거리·장탄 수를 제공하며 적용은 플레이어 Data
// cpp가 담당한다. 함께 읽기: Docs/Study/09_DataTable_KO.md (실제 호출 흐름과 확인 문제).
#include "Data/SynapseWeaponBalanceRow.h"

// ==================================================
// 권총 수치 행 전체 검증
// 피해/조준 거리/장탄 수의 허용 범위를 검사하며 실행 객체는 변경하지 않는다.
// ==================================================
// 호출: 플레이어 무기 데이터 초기화. 피해/trace 거리의 유한성과 하한, 장탄 수 하한을 확인한다.
// 행은 값 구조체다. const 함수는 행 수치를 바꾸지 않고 오류 문자열 출력 참조만 갱신한다.
bool FSynapseWeaponBalanceRow::Validate(FString& OutError) const
{
	OutError.Reset();
	if (!FMath::IsFinite(FireDamage) || FireDamage < 0.f)
	{
		OutError = TEXT("FireDamage must be finite and non-negative");
		return false;
	}
	if (!FMath::IsFinite(FireTraceDistance) || FireTraceDistance < 1.f)
	{
		OutError = TEXT("FireTraceDistance must be finite and at least 1 cm");
		return false;
	}
	if (MagazineCapacity < 1)
	{
		OutError = TEXT("MagazineCapacity must be at least 1");
		return false;
	}
	return true;
}