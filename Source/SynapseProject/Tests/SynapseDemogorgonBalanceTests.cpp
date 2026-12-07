// 파일 역할: 보스 수치 행 검증과 로컬 값 보존/표 우선 적용, 무효 행의 일괄 거절을 검사한다.
// 학습 단위: 보스 수치 행 검증과 로컬 값 보존/표 우선 적용, 무효 행의 일괄 거절을 검사한다.
// 아래 FSynapse... 타입은 자동 검사 매크로가 만드는 일반 C++ 검사 클래스이며 UObject/Actor가 아니다.
// WITH_DEV_AUTOMATION_TESTS/WITH_EDITOR 조건은 검사 코드가 포함되는 빌드를 제한한다. 게임 기능의 매 프레임 경로가
// 아니다.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Enemy/Demogorgon/Data/SynapseDemogorgonBalanceRow.h"
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"
#include "Engine/World.h"
#include "UObject/UnrealType.h"

// ==================================================
// Automation Registration
// 엔진 자동 검사 시스템에 이름과 실행 환경 플래그를 등록한다.
// ==================================================
// |는 이 위치에서 비트 OR: 두 실행 플래그를 결합한다. 포인터/참조 연산이 아니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSynapseDemogorgonBalanceTest, "Synapse.Boss.Demogorgon.BalanceData",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// 역할: 위에 등록한 시험 조건을 구성하고 실제 결과를 TestTrue/TestEqual 등에 기록한다.
// 호출 주체: Unreal Automation Framework. 호출 시점은 이 검사를 실행할 때이며 BeginPlay 훅이 아니다.
// 입력: Parameters는 FString의 읽기 전용 참조다. 문자열 전체 복사를 피하고 호출자의 값을 변경하지 않는다.
// 출력: RunTest의 bool 외에도 각 Test* 호출에 기록된 오류가 최종 성공 판정에 반영된다.
// 주의: 검사 소스에 기대값이 적혀 있다는 사실만으로 이번 실행이 성공했다는 뜻은 아니다.
bool FSynapseDemogorgonBalanceTest::RunTest(const FString& Parameters)
{
	// ==================================================
	// Row Validation
	// 월드 생성 전에 값 구조체의 경계/무효 범위를 검사한다.
	// ==================================================
	// Row는 UObject가 아닌 구조체 값이다. Validate(Error)의 Error는 실패 설명을 쓰는 FString& 출력 인자다.
	FString Error;
	FSynapseDemogorgonBalanceRow Row;
	TestTrue(TEXT("Native default profile is valid"), Row.Validate(Error));
	Row.GroundBurstSpikeRiseSeconds = .01f;
	Row.GroundBurstSpikeSinkSeconds = .01f;
	Row.GroundBurstIntervalSeconds = .01f;
	Row.PortalScale = .01f;
	TestTrue(TEXT("Float clamp boundaries are accepted exactly"), Row.Validate(Error));
	Row.ChargeMinRange = Row.ChargeMaxRange + 1.f;
	TestFalse(TEXT("Inverted pounce range is rejected"), Row.Validate(Error));
	Row = FSynapseDemogorgonBalanceRow();
	Row.GroundSlamSpikeCount = 25;
	TestFalse(TEXT("Invalid spike count is rejected"), Row.Validate(Error));
	Row = FSynapseDemogorgonBalanceRow();
	Row.BurrowHealFraction = 1.1f;
	TestFalse(TEXT("Invalid heal fraction is rejected"), Row.Validate(Error));

	// ==================================================
	// Reflected Balance Application
	// 실제 보스 속성에 표가 적용되는지 반영 정보로 읽고 비교한다.
	// ==================================================
	UWorld* World = FAutomationEditorCommonUtils::CreateNewMap();
	auto* Boss = World->SpawnActor<ASynapseDemogorgonBoss>();
	if (!TestNotNull(TEXT("Native boss"), Boss))
		return false;
	auto FloatProperty = [](FName Name)
	{ return FindFProperty<FFloatProperty>(ASynapseDemogorgonDefinition::StaticClass(), Name); };
	// FFloatProperty는 UObject가 아니라 FField 계열 속성 메타데이터다. const 포인터는 이 경로로 메타데이터를 수정하지
	// 않는다. GetPropertyValue_InContainer(Boss)는 메타데이터가 가리키는 보스 인스턴스의 숫자를 읽는다.
	const FFloatProperty* Damage = FloatProperty(TEXT("ChargeDamage"));
	const FFloatProperty* MinRange = FloatProperty(TEXT("ChargeMinRange"));
	const FFloatProperty* MaxRange = FloatProperty(TEXT("ChargeMaxRange"));
	TestEqual(TEXT("Native defaults copied from row"), Damage->GetPropertyValue_InContainer(Boss), 30.f);
	auto* Table = NewObject<UDataTable>(Boss);
	Table->RowStruct = FSynapseDemogorgonBalanceRow::StaticStruct();
	Row = FSynapseDemogorgonBalanceRow();
	Row.ChargeDamage = 47.f;
	Table->AddRow(TEXT("Custom"), Row);
	Boss->BalanceTable = Table;
	Boss->BalanceRowName = TEXT("Custom");
	TestTrue(TEXT("Valid tuning table applied"), Boss->ApplyBalanceData());
	TestEqual(TEXT("Table damage is consumed"), Damage->GetPropertyValue_InContainer(Boss), 47.f);
	Damage->SetPropertyValue_InContainer(Boss, 19.f);
	TestTrue(TEXT("Valid table with local override applied"), Boss->ApplyBalanceData());
	TestEqual(TEXT("Local tuning survives in compatibility mode"), Damage->GetPropertyValue_InContainer(Boss), 19.f);
	Boss->bPreserveLocalBalanceOverrides = false;
	TestTrue(TEXT("Authoritative table applied"), Boss->ApplyBalanceData());
	TestEqual(TEXT("Table replaces local override when requested"), Damage->GetPropertyValue_InContainer(Boss), 47.f);

	// ==================================================
	// Atomic Rejection
	// 잘못된 원본 행 또는 로컬 값과 합쳐진 잘못된 범위가 기존 값을 부분 변경하지 않는지 검사한다.
	// ==================================================
	Row.ChargeDamage = -1.f;
	Table->AddRow(TEXT("Custom"), Row);
	AddExpectedError(TEXT("Invalid ChargeDamage"), EAutomationExpectedErrorFlags::Contains, 1);
	TestFalse(TEXT("Bad row rejected atomically"), Boss->ApplyBalanceData());
	TestEqual(TEXT("Failed row keeps last valid damage"), Damage->GetPropertyValue_InContainer(Boss), 47.f);

	Row = FSynapseDemogorgonBalanceRow();
	Row.ChargeMaxRange = 800.f;
	Row.ChargeDamage = 51.f;
	Table->AddRow(TEXT("Custom"), Row);
	MinRange->SetPropertyValue_InContainer(Boss, 1000.f);
	Boss->bPreserveLocalBalanceOverrides = true;
	AddExpectedError(TEXT("effective balance ChargeMinRange exceeds ChargeMaxRange"),
	                 EAutomationExpectedErrorFlags::Contains, 1);
	TestFalse(TEXT("Conflicting row and local range rejected atomically"), Boss->ApplyBalanceData());
	TestEqual(TEXT("Range not partially updated"), MaxRange->GetPropertyValue_InContainer(Boss), 1400.f);
	TestEqual(TEXT("Damage not partially updated"), Damage->GetPropertyValue_InContainer(Boss), 47.f);
	Boss->BalanceRowName = TEXT("Missing");
	AddExpectedError(TEXT("balance row Missing not found"), EAutomationExpectedErrorFlags::Contains, 1);
	TestFalse(TEXT("Missing row retains values"), Boss->ApplyBalanceData());
	Boss->Destroy();
	return true;
}
#endif