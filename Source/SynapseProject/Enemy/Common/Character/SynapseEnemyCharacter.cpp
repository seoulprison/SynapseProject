// 학습 안내: ACharacter를 상속하는 일반 적. 체력 컴포넌트를 만들고 이벤트·충돌·기본 애니메이션을 연결한다.
// 함께 읽기: Docs/Study/06_Enemy_AI_KO.md (실제 호출 흐름과 확인 문제).
// 파일 역할: 일반 적의 체력 컴포넌트 생성·충돌 초기화·체력 이벤트 연결과 대기 애니메이션을 관리한다.
#include "Enemy/Common/Character/SynapseEnemyCharacter.h"
#include "Components/SynapseHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"

// ==================================================
// 일반 적 구성과 체력 이벤트 연결
// 체력 컴포넌트와 기본 충돌/모션을 준비하고 체력 delegate를 연결·해제한다.
// ==================================================
// 기본값을 설정한다.
// 기능: 생성자: 체력 컴포넌트를 만든다. 주기적 전투 판단은 AI 컨트롤러가 맡으므로 이 캐릭터의 Tick은 기본적으로 꺼져
// 있다. 호출: Unreal이 일반 적 객체/기본 객체를 구성할 때. 체력 기본 서브오브젝트를 만들며 전투 시작 처리는
// BeginPlay다.
ASynapseEnemyCharacter::ASynapseEnemyCharacter()
{
	// 이 캐릭터의 매 프레임 Tick은 끈다. 반복 AI 판단은 컨트롤러의 타이머가 담당한다.
	PrimaryActorTick.bCanEverTick = false;

	HealthComponent = CreateDefaultSubobject<USynapseHealthComponent>(TEXT("HealthComponent"));
	// 음성 목록이 없는 다른 적은 재생하지 않는다. 좀비의 등장/피격 울음만 별도로 관리한다.
	ZombieVoiceComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("ZombieVoice"));
	ZombieVoiceComponent->SetupAttachment(GetRootComponent());
	ZombieVoiceComponent->SetRelativeLocation(FVector(0, 0, 60));
	ZombieVoiceComponent->SetAutoActivate(false);
	ZombieVoiceComponent->SetComponentTickEnabled(false);
	ZombieVoiceComponent->bAutoDestroy = false;
}

// 게임 시작 또는 액터 생성 후 호출된다.
// 기능: 시작: 적 전용 충돌과 회피 설정을 적용하고 체력 변경·사망 이벤트를 구독한다. 대기는 애니메이션 블루프린트가
// 담당한다. 호출: 엔진의 플레이 시작. 충돌/이동 설정 → 체력 변화·사망 delegate 연결 → 기본 AnimBP 확인.
// AddUniqueDynamic은 현재 적 인스턴스와 UFUNCTION을 수신자로 등록한다. 등록만으로 함수를 즉시 실행하지 않는다.
void ASynapseEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	// ECC_GameTraceChannel2는 Project Settings에서 만든 Ememy 오브젝트 채널입니다.
	// 이동 충돌은 캡슐만 담당합니다. 몸 메시 충돌은 아래에서 별도로 무시합니다.
	GetCapsuleComponent()->SetCollisionObjectType(ECC_GameTraceChannel2);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Block);
	GetCapsuleComponent()->CanCharacterStepUpOn = ECB_No;
	GetCapsuleComponent()->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.0f));
	GetMesh()->CanCharacterStepUpOn = ECB_No;
	GetMesh()->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Ignore);

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		// 캐릭터가 겹쳤을 때 큰 거리로 순간 보정되며 튀는 현상을 줄입니다.
		Movement->bEnablePhysicsInteraction = false;
		Movement->RepulsionForce = 0.0f;
		Movement->MaxDepenetrationWithPawn = 10.0f;
		// 다른 캐릭터 위에서 자동으로 튀어 오르는 동작을 막고, 접근 시 회피합니다.
		Movement->JumpOffJumpZFactor = 0.0f;
		Movement->AvoidanceConsiderationRadius = 500.0f;
		Movement->AvoidanceWeight = 0.5f;
		Movement->SetAvoidanceEnabled(true);
	}

	if (IsValid(HealthComponent))
	{
		HealthComponent->OnHealthChanged.AddUniqueDynamic(this, &ASynapseEnemyCharacter::HandleHealthChanged);

		HealthComponent->OnDied.AddUniqueDynamic(this, &ASynapseEnemyCharacter::HandleDeath);
	}

	PlayIdleAnimation();
}

// 기능: 종료: 공격을 취소하고 체력 관련 이벤트 연결을 해제한다.
// 호출: 적의 플레이 종료. 공격 취소와 delegate 해제를 수행한 뒤 부모의 종료 처리를 호출한다.
void ASynapseEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(HitReactionTimer);
	CancelAttack();

	if (IsValid(HealthComponent))
	{
		HealthComponent->OnHealthChanged.RemoveDynamic(this, &ASynapseEnemyCharacter::HandleHealthChanged);

		HealthComponent->OnDied.RemoveDynamic(this, &ASynapseEnemyCharacter::HandleDeath);
	}

	Super::EndPlay(EndPlayReason);
}

// 기능: 대기 재생 준비: 지정된 애니메이션 블루프린트가 있는지 확인하고 메시를 해당 재생 모드로 전환한다.
// 호출: BeginPlay. 현재 코드는 IdleAnimation 단일 클립을 틀지 않고 기존 AnimClass를 확인해 AnimationBlueprint 모드를
// 유지한다.
void ASynapseEnemyCharacter::PlayIdleAnimation()
{
	if (bIsDead || !IsValid(GetMesh()))
	{
		return;
	}

	// 대기 애니메이션은 에디터에서 지정한 Animation Blueprint가 재생한다.
	if (!GetMesh()->GetAnimClass())
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: Animaiton Blueprint is Missing."), *GetName());
		return;
	}

	if (GetMesh()->GetAnimationMode() != EAnimationMode::AnimationBlueprint)
	{
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	}
}

// 매 프레임 호출된다.
// 기능: 부모 Tick만 호출하는 확장 자리다. 생성자에서 기본 Tick을 비활성화했으므로 현재 별도 전투 판단은 여기서 하지
// 않는다. 현재 구현은 부모 Tick만 호출한다. 생성자에서 일반 적의 Actor Tick은 비활성화되어 있다.
void ASynapseEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// 입력에 기능을 연결할 때 호출된다.
// 기능: 현재는 부모의 입력 설정만 유지한다. 일반 적의 판단은 AI 컨트롤러에서 수행한다.
// 현재 구현은 부모 입력 설정만 호출한다. AI의 반복 판단은 이 입력 함수에서 수행하지 않는다.
void ASynapseEnemyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}
