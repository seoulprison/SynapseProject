// 파일 역할: ACharacter를 상속하는 추상 설정 부모. 기존 편집 속성과 데이터 행 적용 정책을 보스에 제공한다.
// 학습 안내: ACharacter를 상속하는 추상 설정 부모. 기존 편집 속성과 데이터 행 적용 정책을 보스에 제공한다.
// 함께 읽기: Docs/Study/09_DataTable_KO.md (실제 호출 흐름과 확인 문제).
#include "Enemy/Demogorgon/Data/SynapseDemogorgonDefinition.h"
#include "Enemy/Demogorgon/Data/SynapseDemogorgonBalanceRow.h"
#include "UObject/UnrealType.h"

namespace
{
	// ==================================================
	// 수치 합성·검증·일괄 복사
	// 반영된 속성 타입을 확인하고 로컬 조정값 합성 후 검증된 숫자만 적용한다.
	// ==================================================
	// Schema compatibility is checked for the whole row before any value is changed.
	// 설정 로더 내부 함수: ASynapseDemogorgonDefinition&는 실제 보스 설정 객체를, const Row&는 기존 행을 참조한다.
	// 속성 이름/타입 검사 → 로컬 override 합성 → 전체 검증 → 일괄 복사. FProperty/void*는 반영된 저장 위치 접근이며 새
	// Actor 생성이 아니다.
	bool CopyBalanceRow(ASynapseDemogorgonDefinition& Owner, const FSynapseDemogorgonBalanceRow& Row,
	                    bool bPreserveOverrides)
	{
		const FSynapseDemogorgonBalanceRow NativeDefaults;
		FSynapseDemogorgonBalanceRow EffectiveRow = Row;
		// EffectiveRow는 행 전체의 값 복사본이다. 이후 유효성 검사까지 Owner의 숫자 필드는 변경하지 않는다.
		for (TFieldIterator<FProperty> It(FSynapseDemogorgonBalanceRow::StaticStruct()); It; ++It)
		{
			const FProperty* Destination =
			    FindFProperty<FProperty>(ASynapseDemogorgonDefinition::StaticClass(), It->GetFName());
			if (!Destination || !Destination->SameType(*It))
			{
				UE_LOG(LogTemp, Warning, TEXT("Demogorgon balance schema mismatch: %s"), *It->GetName());
				return false;
			}
		}
		for (TFieldIterator<FProperty> It(FSynapseDemogorgonBalanceRow::StaticStruct()); It; ++It)
		{
			const FProperty* Destination =
			    FindFProperty<FProperty>(ASynapseDemogorgonDefinition::StaticClass(), It->GetFName());
			void* Current = Destination->ContainerPtrToValuePtr<void>(&Owner);
			// &Owner는 참조가 별칭으로 가리키는 실제 설정 객체의 주소. Current는 그 안 해당 속성의 메모리 주소다.
			// void* 자체에는 속성 타입이 없으므로 위 이름/타입 검사와 FProperty의 복사 API를 사용한다.
			const void* Default = It->ContainerPtrToValuePtr<void>(&NativeDefaults);
			if (bPreserveOverrides && !Destination->Identical(Current, Default))
			{
				It->CopyCompleteValue(It->ContainerPtrToValuePtr<void>(&EffectiveRow), Current);
			}
		}
		FString Error;
		if (!EffectiveRow.Validate(Error))
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: effective balance %s; keeping local values"), *Owner.GetName(), *Error);
			return false;
		}
		for (TFieldIterator<FProperty> It(FSynapseDemogorgonBalanceRow::StaticStruct()); It; ++It)
		{
			const FProperty* Destination =
			    FindFProperty<FProperty>(ASynapseDemogorgonDefinition::StaticClass(), It->GetFName());
			Destination->CopyCompleteValue(Destination->ContainerPtrToValuePtr<void>(&Owner),
			                               It->ContainerPtrToValuePtr<void>(&EffectiveRow));
		}
		return true;
	}
}

// ==================================================
// 설정 기본값 구성
// soft 표 경로와 네이티브 숫자 기본값을 보스 설정에 준비한다.
// ==================================================
// 호출: 설정 부모 구성. soft 에셋 경로를 지정하고 행의 네이티브 기본 숫자를 보스 설정 메모리에 복사한다.
// soft 경로 지정은 여기서 DataTable을 동기 로드하는 작업과 다르다. 로드는 ApplyBalanceData에서 수행한다.
ASynapseDemogorgonDefinition::ASynapseDemogorgonDefinition()
{
	BalanceTable = TSoftObjectPtr<UDataTable>(
	    FSoftObjectPath(TEXT("/Game/_Assets/Synapse/Data/DT_DemogorgonBalance.DT_DemogorgonBalance")));
	// CDOs/old Blueprints have the same numeric defaults even if the table is absent.
	CopyBalanceRow(*this, FSynapseDemogorgonBalanceRow(), false);
	// this는 설정 객체 주소, *this는 그 객체를 참조 인자로 전달하는 역참조다. delete나 복사가 아니다.
}

// ==================================================
// 플레이 시작 데이터표 적용
// 표/행 타입과 숫자를 검사하고 보존 정책에 따라 현재 설정에 적용한다.
// ==================================================
// 호출: 보스 BeginPlay. soft 표 로드 → 행 타입/이름·숫자 검증 → 기존 조정값 정책으로 합성/일괄 적용.
// FindRow 결과는 표 내부의 기존 행에 대한 const 포인터다. 실패하면 현재 설정을 유지한다.
bool ASynapseDemogorgonDefinition::ApplyBalanceData()
{
	if (BalanceTable.IsNull() || BalanceRowName.IsNone())
		return false;
	UDataTable* Table = BalanceTable.LoadSynchronous();
	if (!Table || Table->GetRowStruct() != FSynapseDemogorgonBalanceRow::StaticStruct())
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: missing or incompatible Demogorgon balance table; keeping local values"),
		       *GetName());
		return false;
	}
	const auto* Row = Table->FindRow<FSynapseDemogorgonBalanceRow>(BalanceRowName, TEXT("Demogorgon balance"), false);
	// 실제 타입은 const FSynapseDemogorgonBalanceRow*. 표가 보유하는 행을 빌려 읽으며 Row->는 그 행에 접근한다.
	if (!Row)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: balance row %s not found; keeping local values"), *GetName(),
		       *BalanceRowName.ToString());
		return false;
	}
	FString Error;
	if (!Row->Validate(Error))
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: %s; keeping local values"), *GetName(), *Error);
		return false;
	}
	return CopyBalanceRow(*this, *Row, bPreserveLocalBalanceOverrides);
	// *Row는 기존 행 객체를 const 참조 인자에 전달하는 역참조이며, 위 nullptr 검사 후에만 수행한다.
}