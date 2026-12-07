// 파일 역할: 한소라 전용 달리기·손 쥐기·표정·관찰 카메라 입력을 연결한다.
#include "HanSoraCharacter.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputCoreTypes.h"

// ==================================================
// 한소라 전용 입력 연결
// 부모 입력에 달리기·손·표정·관찰 카메라 수신 함수를 추가한다.
// ==================================================
// 기능: 입력 연결: 부모 조작에 표정·손 쥐기·관찰 카메라 키를 추가한다. 자체 달리기는 외부 예제 이동을 사용하지 않을
// 때만 연결한다.
void AHanSoraCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	// Input은 엔진이 준비한 입력 컴포넌트다. 부모 입력을 연결한 다음 이 캐릭터의 수신 함수를 추가한다.
	Super::SetupPlayerInputComponent(Input);
	if (!bUseGameAnimationSample)
	{
		Input->BindKey(EKeys::LeftShift, IE_Pressed, this, &AHanSoraCharacter::SprintStart);
		Input->BindKey(EKeys::LeftShift, IE_Released, this, &AHanSoraCharacter::SprintEnd);
	}
	Input->BindKey(EKeys::G, IE_Pressed, this, &AHanSoraCharacter::GripStart);
	Input->BindKey(EKeys::G, IE_Released, this, &AHanSoraCharacter::GripEnd);
	Input->BindKey(EKeys::B, IE_Pressed, this, &AHanSoraCharacter::Blink);
	Input->BindKey(EKeys::One, IE_Pressed, this, &AHanSoraCharacter::NeutralFace);
	Input->BindKey(EKeys::Two, IE_Pressed, this, &AHanSoraCharacter::TenseFace);
	Input->BindKey(EKeys::Three, IE_Pressed, this, &AHanSoraCharacter::ResolveFace);
	Input->BindKey(EKeys::Four, IE_Pressed, this, &AHanSoraCharacter::ToggleMouth);
	Input->BindKey(EKeys::V, IE_Pressed, this, &AHanSoraCharacter::ToggleInspectCamera);
}

// ==================================================
// 자체 이동 달리기
// 외부 이동 예제를 쓰지 않는 키 경로에서 최대 보행 속도를 변경한다.
// ==================================================
// 기능: 자체 이동 모드의 달리기 입력: 최대 지상 속도를 420으로 바꾼다. 외부 이동 예제의 전력질주 설정을 바꾸는 함수는
// 아니다.
void AHanSoraCharacter::SprintStart()
{
	GetCharacterMovement()->MaxWalkSpeed = 420.f;
}

// 기능: 자체 이동 모드의 달리기 해제: 최대 지상 속도를 180으로 복원한다.
void AHanSoraCharacter::SprintEnd()
{
	GetCharacterMovement()->MaxWalkSpeed = 180.f;
}

// ==================================================
// 손 쥐기 목표
// G 키의 누름과 해제로 다음 프레임이 따라갈 쥐기 강도를 설정한다.
// ==================================================
// 기능: 손 쥐기 목표를 1로 설정한다.
void AHanSoraCharacter::GripStart()
{
	// 즉시 뼈를 수정하지 않는다. 목표 설정 → 캐릭터 Tick 보간 → 몸 프록시 평가의 순서로 전달된다.
	SetHandGrip(1.f);
}

// 기능: 손 쥐기 목표를 0으로 설정한다.
void AHanSoraCharacter::GripEnd()
{
	SetHandGrip(0.f);
}

// ==================================================
// 표정과 입 벌림 선택
// 숫자 키 수신 함수가 표정 enum 또는 입 벌림 표시값을 변경한다.
// ==================================================
// 기능: 기본 표정 상태를 선택한다.
void AHanSoraCharacter::NeutralFace()
{
	SetExpression(EHanSoraExpression::Neutral);
}

// 기능: 긴장 표정 상태를 선택한다.
void AHanSoraCharacter::TenseFace()
{
	// 숫자 2 키가 호출한다. enum 목표 선택 이후 실제 커브 강도는 다른 파일의 Tick에서 계산한다.
	SetExpression(EHanSoraExpression::Tense);
}

// 기능: 결의 표정 상태를 선택한다.
void AHanSoraCharacter::ResolveFace()
{
	SetExpression(EHanSoraExpression::Resolve);
}

// 기능: 입 벌림 값을 닫힘과 0.6 사이에서 전환한다.
void AHanSoraCharacter::ToggleMouth()
{
	MouthOpen = MouthOpen > .1f ? 0.f : .6f;
}