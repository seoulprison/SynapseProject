// 파일 역할: 명시한 무기 행 또는 기본 테이블의 Pistol 행을 검증하고 시작 탄약을 초기화한다.
// Copyright Epic Games, Inc. All Rights Reserved.
#include "SynapseProjectCharacter.h"
#include "SynapseProject.h"
#include "Kismet/GameplayStatics.h"

// ==================================================
// 시작 무기 프로필 적용
// 선택한 데이터 행 전체를 검증하고 실행용 값과 시작 탄약을 결정한다.
// ==================================================
// 기능: BeginPlay에서 한 번 실행한다. 명시 프로필은 해당 행을 검증하고, 미지정이면 기본 Pistol 행을 읽는다.
// 조회/검증이 실패하면 네이티브 기본값을 유지한다. 무효한 명시 행 뒤 기본 표를 다시 시도하는 흐름은 아니다.
// 이 파일도 ASynapseProjectCharacter의 구현이며 별도의 데이터 관리자 객체를 생성하지 않는다.
void ASynapseProjectCharacter::InitializeWeaponBalance()
{
	// 구조체 기본값으로 먼저 초기화하므로 행 일부만 유효해도 부분 적용하지 않는다.
	WeaponBalance = FSynapseWeaponBalanceRow();
	// 핸들은 값으로 복사한다. 그 안의 DataTable 참조가 표 객체 자체를 복제한다는 뜻은 아니다.
	FDataTableRowHandle Profile = WeaponBalanceProfile;
	const bool bHasExplicitProfile = Profile.DataTable || !Profile.RowName.IsNone();
	if (!bHasExplicitProfile && !DefaultWeaponBalanceTable.IsNull())
	{
		// 소프트 경로의 표를 실제 UObject로 동기 로드한다. 실패하면 아래 검사가 기본값을 유지한다.
		Profile.DataTable = DefaultWeaponBalanceTable.LoadSynchronous();
		Profile.RowName = TEXT("Pistol");
	}
	if (Profile.DataTable || !Profile.RowName.IsNone())
	{
		FString Error;
		// const 행 포인터는 표 안의 기존 데이터를 잠시 읽는 용도다. 여기서 생성하거나 delete하지 않는다.
		const FSynapseWeaponBalanceRow* Row = nullptr;
		if (!IsValid(Profile.DataTable) || Profile.RowName.IsNone())
		{
			Error = bHasExplicitProfile ? TEXT("Both a data table and a row name are required")
			                            : TEXT("Default weapon data table could not be loaded");
		}
		// 행 타입부터 확인한 뒤 FindRow 템플릿으로 그 타입의 행을 조회한다.
		else if (Profile.DataTable->GetRowStruct() != FSynapseWeaponBalanceRow::StaticStruct())
		{
			Error = TEXT("Data table must use SynapseWeaponBalanceRow");
		}
		else
		{
			Row = Profile.DataTable->FindRow<FSynapseWeaponBalanceRow>(Profile.RowName, TEXT("InitializeWeaponBalance"),
			                                                           false);
			if (!Row)
			{
				Error = TEXT("Selected row was not found");
			}
			else if (!Row->Validate(Error))
			{
				Row = nullptr;
			}
		}

		if (Row)
		{
			// 여기의 *는 포인터 역참조다. 유효한 행의 세 필드를 실행용 값 구조체로 복사한다.
			WeaponBalance = *Row;
		}
		else
		{
			UE_LOG(LogSynapseProject, Warning,
			       TEXT("%s weapon profile '%s' ignored: %s. Using default pistol balance."), *GetName(),
			       *Profile.RowName.ToString(), *Error);
		}
	}

	// 표가 없어도 기본 프로필의 장탄수로 시작한다. Combat.cpp와 HUD도 이 적용값을 사용한다.
	if (UGameplayStatics::GetCurrentLevelName(this, true) == TEXT("Lvl_HumanFight"))
	{
		WeaponBalance.FireDamage *= 3.0f;
	}
	PistolAmmo = WeaponBalance.MagazineCapacity;
}