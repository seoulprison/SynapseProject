// 파일 역할: 주변 NPC의 액터 구성과 상호작용.
// 학습 안내: 주변 NPC의 대기·배회 컴포넌트, 애니메이션 인스턴스, NPC 액터를 함께 선언하는 계열이다.
// 연결해서 읽기: NPC가 행동 컴포넌트를 생성하고 일반 AIController로 이동한다. 애니메이션 프록시는 행동 결과를 읽어
// 포즈를 만든다. 구분할 점: 이 행동은 Tick와 시각 값으로 결정하며 StateTree나 FTimerManager로 예약하지 않는다. 구현
// 읽기: NPC 액터 구성 전용 cpp: 생성자는 컴포넌트와 AI 기본값을 연결하고 Interact는 배회를 잠시 정지한다. 구현 읽기:
// ACharacter가 제공한 Mesh/Movement/Capsule을 조회하는 Get 함수는 해당 객체를 새로 만드는 함수가 아니다. 생성/소유
// 읽기: CreateDefaultSubobject는 생성자에서 이 액터/컨트롤러의 기본 컴포넌트를 만든다. 반환 포인터로 설정을 연결한다.

#include "SynapseAmbientBehavior.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "AIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Engine.h"

// ==================================================
// 주변 NPC 구성과 기본 상호작용
// NPC가 행동 컴포넌트를 생성하고 일반 AIController로 이동한다. 애니메이션 프록시는 행동 결과를 읽어 포즈를 만든다.
// ==================================================
// 기능: 주변 NPC 구성: 캡슐·메시·행동 컴포넌트·AI를 연결하고 이동 방향 회전과 캐릭터 회피를 설정한다.
// 학습 포인트: 생성자 역할: 인스턴스 기본 구성과 CDO 기본값에도 쓰인다. 월드 의존 행동 결정은 컴포넌트 BeginPlay/Tick에
// 있다.
ASynapseAmbientNPC::ASynapseAmbientNPC()
{
	GetCapsuleComponent()->InitCapsuleSize(32, 90);

	GetMesh()->SetRelativeLocation(FVector(0, 0, -90));
	GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetAnimInstanceClass(USynapseAmbientAnimInstance::StaticClass());

	AmbientBehavior = CreateDefaultSubobject<USynapseAmbientBehavior>(TEXT("AmbientBehavior"));

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0, 160, 0);
	GetCharacterMovement()->bUseRVOAvoidance = true;
	GetCharacterMovement()->AvoidanceConsiderationRadius = 350;

	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

// 기능: 유효한 다른 액터가 요청한 경우 상호작용을 허용한다.
bool ASynapseAmbientNPC::CanInteract(AActor* InInteractor) const
{
	return IsValid(InInteractor) && InInteractor != this;
}

// 기능: 상호작용 시 배회를 5초간 멈추고 확인용 화면 메시지와 로그를 출력한다. 대사 순서 처리는 자식 대화 NPC가
// 확장한다.
bool ASynapseAmbientNPC::Interact(AActor* InInteractor)
{
	if (!CanInteract(InInteractor))
	{
		return false;
	}

	// 기존 NPC의 행동을 5초간 멈춤.
	AmbientBehavior->PauseForInteraction(5.0f);

	// 상호작용 확인용 메시지를 화면에 표시
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(1001, 5.0f, FColor::Yellow, TEXT("NPC: 무슨 일 이시죠?"));
	}

	UE_LOG(LogTemp, Log, TEXT("NPC interaction: %s"), *GetName());

	return true;
}