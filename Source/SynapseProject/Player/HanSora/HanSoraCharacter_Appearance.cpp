// 파일 역할: 리타깃 몸·얼굴의 포즈 연결, 표정/손 보간, 외형 관찰 카메라를 처리한다.
#include "HanSoraCharacter.h"
#include "Player/HanSora/Animation/HanSoraFaceAnimInstance.h"
#include "Components/ChildActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"

// ==================================================
// 외형 메시와 포즈 공급 연결
// 몸·얼굴·다른 부위의 기준 메시와 갱신 선행 조건을 설정한다.
// ==================================================
// 기능: 외형 연결: 이동 방식에 따라 기준 메시를 선택하고 몸·얼굴·나머지 부위의 포즈 공급 방식을 설정한다. 갱신 선행
// 조건으로 포즈 계산 순서를 맞춘다.
void AHanSoraCharacter::ConfigureAppearance()
{
	// OnConstruction과 BeginPlay가 호출한다. 아래 포인터는 기존 메시/외형 액터를 빌려 쓰는 조회 결과다.
	USkeletalMeshComponent* PoseLeader = bUseGameAnimationSample ? RetargetedBody.Get() : GetMesh();
	if (Appearance && Appearance->GetAttachParent() != PoseLeader)
	{
		Appearance->AttachToComponent(PoseLeader, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
	if (bUseGameAnimationSample)
	{
		// 포즈 공급자의 갱신이 먼저 끝나야 소비자가 최신 포즈를 읽으므로 Tick 선행 관계를 지정한다.
		RetargetedBody->AddTickPrerequisiteComponent(GetMesh());
	}
	AActor* Visual = Appearance ? Appearance->GetChildActor() : nullptr;
	if (!Visual)
	{
		return;
	}
	GetMesh()->SetVisibility(false, false);
	GetMesh()->SetHiddenInGame(true, false);
	TArray<USkeletalMeshComponent*> Parts;
	// Parts 배열에 기존 컴포넌트 포인터를 채운다. 반복문의 Part가 각 메시를 소유/복제하는 것은 아니다.
	Visual->GetComponents(Parts);
	for (USkeletalMeshComponent* Part : Parts)
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (Part->GetFName() == TEXT("Body"))
		{
			Part->SetLeaderPoseComponent(PoseLeader);
			Part->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		}
		else if (Part->GetFName() == TEXT("Face"))
		{
			Part->SetAnimInstanceClass(UHanSoraFaceAnimInstance::StaticClass());
			Part->AddTickPrerequisiteComponent(PoseLeader);
		}
		else
		{
			Part->SetLeaderPoseComponent(PoseLeader);
		}
	}
}

// ==================================================
// 손·표정·깜빡임 값
// 입력이 바꾼 목표를 보간하고 애니메이션 프록시가 읽을 값을 제공한다.
// ==================================================
// 기능: 표정 갱신: 자동 눈 깜빡임을 예약하고 사인 곡선으로 깜빡임 값을 만든다. 손과 표정 값은 보간하여 갑자기 바뀌지
// 않게 한다.
void AHanSoraCharacter::Tick(float Delta)
{
	// 부모 Tick은 카메라 전환과 자동 재장전을 담당한다. 이어서 얼굴/손의 실행 값을 갱신한다.
	Super::Tick(Delta);
	BlinkClock += Delta;
	if (bAutomaticBlink && BlinkClock > 3.7f)
	{
		Blink();
	}
	BlinkAmount = BlinkRemaining > 0 ? FMath::Sin(PI * (1.f - BlinkRemaining / .22f)) : 0.f;
	BlinkRemaining = FMath::Max(0.f, BlinkRemaining - Delta);
	HandGrip = FMath::FInterpTo(HandGrip, GripTarget, Delta, 10.f);
	BrowDown = FMath::FInterpTo(BrowDown, Expression == EHanSoraExpression::Tense ? .8f : 0.f, Delta, 6.f);
	BrowRaise = FMath::FInterpTo(BrowRaise, Expression == EHanSoraExpression::Resolve ? .18f : 0.f, Delta, 6.f);
	Frown = FMath::FInterpTo(Frown, Expression == EHanSoraExpression::Tense ? .6f : 0.f, Delta, 6.f);
	Smile = FMath::FInterpTo(Smile, Expression == EHanSoraExpression::Resolve ? .22f : 0.f, Delta, 6.f);
}

// 기능: 얼굴 제어 조회: 이름에 해당하는 현재 표정 값을 반환한다. 알 수 없는 이름은 0을 반환한다.
float AHanSoraCharacter::GetFaceControl(FName Control) const
{
	// 얼굴 프록시 PreUpdate가 이름별 값을 읽는다. FName은 이름 값이며 아래 비교는 객체 포인터 비교가 아니다.
	if (Control == TEXT("Blink"))
	{
		return BlinkAmount;
	}
	if (Control == TEXT("JawOpen"))
	{
		return FMath::Clamp(MouthOpen, 0.f, 1.f);
	}
	if (Control == TEXT("BrowDown"))
	{
		return BrowDown;
	}
	if (Control == TEXT("BrowRaise"))
	{
		return BrowRaise;
	}
	if (Control == TEXT("Frown"))
	{
		return Frown;
	}
	if (Control == TEXT("Smile"))
	{
		return Smile;
	}
	return 0.f;
}

// 기능: 표정 종류를 기록한다. 실제 눈썹·입꼬리 수치는 다음 Tick들에서 목표까지 보간된다.
void AHanSoraCharacter::SetExpression(EHanSoraExpression NewExpression)
{
	Expression = NewExpression;
}

// 기능: 손 쥐기 목표를 0~1로 제한한다. 실제 적용 값은 Tick에서 부드럽게 따라간다.
void AHanSoraCharacter::SetHandGrip(float Amount)
{
	GripTarget = FMath::Clamp(Amount, 0.f, 1.f);
}

// 기능: 눈 깜빡임 시계를 초기화하고 0.22초짜리 깜빡임을 시작한다.
void AHanSoraCharacter::Blink()
{
	BlinkClock = 0.f;
	BlinkRemaining = .22f;
}

// ==================================================
// 외형 관찰 시점 전환
// 카메라 거리·오프셋·회전을 얼굴 확인과 기본 관찰 상태 사이에서 바꾼다.
// ==================================================
// 기능: 외형 관찰 카메라 전환: 거리·오프셋·컨트롤러 회전을 바꾸어 얼굴 확인과 평소 시점 사이를 전환한다.
void AHanSoraCharacter::ToggleInspectCamera()
{
	bInspectCamera = !bInspectCamera;
	GetCameraBoom()->TargetArmLength = bInspectCamera ? 155.f : 300.f;
	GetCameraBoom()->SocketOffset = bInspectCamera ? FVector(0, 0, 35) : FVector(0, 40, 25);
	if (Controller)
	{
		Controller->SetControlRotation(GetActorRotation() + FRotator(-8, bInspectCamera ? 180.f : 0.f, 0));
	}
}