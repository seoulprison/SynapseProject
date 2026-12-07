// 파일 역할: AActor를 상속하는 포탈 표현 액터. 보스가 생성/재사용하며 포탈 자체가 닫힘 완료 후 사용 가능 상태로
// 돌아간다. 학습 안내: AActor를 상속하는 포탈 표현 액터. 보스가 생성/재사용하며 포탈 자체가 닫힘 완료 후 사용 가능
// 상태로 돌아간다. 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제).
#include "Enemy/Demogorgon/Portal/SynapseBurrowPortal.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"

// ==================================================
// 포탈 표시와 풀 반환
// 표시용 파트를 준비하고 열림·출현·닫힘 이후 재사용 상태로 돌린다.
// ==================================================
// 생성자: 매 프레임 열림 시간을 계산하도록 Tick을 켜고, 메시를 붙일 기준점을 만든다.
// 실제 메시와 애니메이션은 생성 직후 보스가 Initialize로 전달한다.
// 호출: Unreal의 포탈 구성. 기본 SceneComponent를 루트로 만들며 실제 메시 파트는 Initialize에서 준비한다.
ASynapseBurrowPortal::ASynapseBurrowPortal()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PortalRoot")));
}

// 임포트된 두 메시를 같은 포즈로 움직인다. 재질은 각 메시의 원본 설정을 사용한다.
// 호출: 보스 SpawnBurrowPortal. 사용 가능 상태를 해제하고 기존 파트를 재사용한다. 첫 사용만 NewObject로 메시 컴포넌트를
// 만든다. Meshes는 const 참조로 빌린 에셋 배열이다. 파트는 포탈을 Outer로 만들고 인스턴스 구성요소/UPROPERTY 배열에
// 연결한다.
void ASynapseBurrowPortal::Initialize(const TArray<TObjectPtr<USkeletalMesh>>& Meshes, UAnimSequence* Open,
                                      UAnimSequence* Idle, UAnimSequence* Exit, UAnimSequence* Close, float Scale,
                                      FRotator Rotation)
{
	IdleClip = Idle;
	ExitClip = Exit;
	CloseClip = Close;
	bAvailable = false;
	bClosing = false;
	CloseRemaining = 0.f;
	SetLifeSpan(0.f);
	SetActorHiddenInGame(false);
	SetActorTickEnabled(true);
	for (USkeletalMeshComponent* Part : Parts)
	{
		Part->SetComponentTickEnabled(true);
		Part->SetRelativeRotation(Rotation);
		Part->SetRelativeScale3D(FVector(FMath::Max(Scale, 0.01f)));
	}
	// 배열의 각 에셋으로 화면에 표시할 컴포넌트를 만든다. 빈 슬롯은 건너뛴다.
	if (Parts.IsEmpty())
	{
		for (const auto& Asset : Meshes)
		{
			if (!Asset)
				continue;
			auto* Part = NewObject<USkeletalMeshComponent>(this);
			// auto*는 USkeletalMeshComponent*. this는 포탈이며 Outer로 전달한다. Part->는 주소가 가리키는 컴포넌트에
			// 접근한다. 이 액터 소속으로 등록하고 루트에 부착한다. 액터가 이동하면 메시도 함께 움직인다.
			AddInstanceComponent(Part);
			Part->SetupAttachment(GetRootComponent());
			// 포탈은 시각 효과이므로 플레이어를 막거나 NavMesh에 장애물을 만들지 않는다.
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetCanEverAffectNavigation(false);
			Part->SetSkeletalMeshAsset(Asset);
			Part->SetRelativeRotation(Rotation);
			// 잘못된 0 또는 음수 스케일을 방지한다. 위치·회전·크기는 루트 기준 상대값이다.
			Part->SetRelativeScale3D(FVector(FMath::Max(Scale, 0.01f)));
			// 화면 밖에서도 포즈를 갱신해 다시 보였을 때 동작이 멈춰 있지 않게 한다.
			Part->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Part->RegisterComponent();
			// 첫 메시가 뼈 포즈를 계산하고 나머지는 그 포즈를 공유한다. 같은 스켈레톤이 필요하다.
			if (!Parts.IsEmpty())
				Part->SetLeaderPoseComponent(Parts[0]);
			Parts.Add(Part);
		}
	}
	// 열림 클립이 있으면 한 번 재생한다. 없으면 바로 대기 클립을 반복한다.
	OpenRemaining = Open ? Open->GetPlayLength() : 0.f;
	bOpening = Open != nullptr;
	Play(Open ? Open : Idle, !Open);
}

// 공통 재생 함수: bLoop는 반복 여부, Rate는 재생 배속(1이면 원래 속도)이다.
// 첫 메시만 재생해도 Initialize에서 연결한 나머지 메시가 같은 포즈를 따른다.
// 포탈 내부 모션 도우미. 첫 메시 파트에서 단일 애니메이션을 재생하며 다른 파트는 첫 파트의 Leader Pose를 따른다.
void ASynapseBurrowPortal::Play(UAnimSequence* Clip, bool bLoop, float Rate)
{
	if (Parts.IsEmpty() || !Clip)
		return;
	Parts[0]->PlayAnimation(Clip, bLoop);
	Parts[0]->SetPlayRate(Rate);
}

// 열림 동작이 끝나면 열린 상태를 유지한다.
// 호출: 포탈 Actor Tick. 열림 완료 시 대기로, 닫힘 완료 시 ReturnToPool로 진행한다.
void ASynapseBurrowPortal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bClosing)
	{
		CloseRemaining -= DeltaSeconds;
		if (CloseRemaining <= 0.f)
			ReturnToPool();
		return;
	}
	if (bOpening && !bClosing)
	{
		// DeltaSeconds는 직전 프레임부터 흐른 초다. 프레임 수 대신 실제 시간을 센다.
		OpenRemaining -= DeltaSeconds;
		if (OpenRemaining <= 0.f)
		{
			bOpening = false;
			Play(IdleClip, true);
		}
	}
}

// 보스 출현 클립 길이에 맞춰 포탈의 출현 동작도 재생한다.
// 호출: 보스 출현 상태. 기존 ExitClip의 속도를 요청한 지속 시간에 맞추며 사용 가능/닫힘 중이면 거절한다.
void ASynapseBurrowPortal::PlayExit(float Duration)
{
	if (bAvailable || bClosing)
		return;
	// 열림 타이머를 중단해야 Tick이 출현 도중 대기 클립으로 덮어쓰지 않는다.
	bOpening = false;
	// 원본 길이 / 목표 길이 = 배속. 예: 4초짜리를 2초에 끝내려면 2배속이다.
	if (ExitClip)
		Play(ExitClip, false, ExitClip->GetPlayLength() / FMath::Max(Duration, 0.1f));
}

// 닫힘 동작 후 풀로 반환한다. 중복 요청으로 수명이 늘어나지 않는다.
// 호출: 보스 경고/진입/퇴장 도우미 정리. 닫힘 클립과 남은 시간을 기록한다. 바로 액터를 파괴하지 않는다.
void ASynapseBurrowPortal::ClosePortal()
{
	if (bClosing || bAvailable)
		return;
	bClosing = true;
	bOpening = false;
	Play(CloseClip, false);
	// 즉시 삭제하지 않고 닫힘 동작이 끝날 시간을 준다. 클립이 없어도 잠시 뒤 제거한다.
	CloseRemaining = CloseClip ? FMath::Max(CloseClip->GetPlayLength(), 0.1f) : 0.1f;
	// 위 기존 '제거' 설명의 현재 동작은 Tick → ReturnToPool이다. 닫힘 완료 때 실제 Destroy는 하지 않는다.
}

// 호출: 사전 준비 완료 또는 닫힘 Tick 완료. 숨김·Actor/파트 Tick 중지·사용 가능 상태로 반환하며 UObject를 delete하지
// 않는다.
void ASynapseBurrowPortal::ReturnToPool()
{
	bAvailable = true;
	bOpening = false;
	bClosing = false;
	SetLifeSpan(0.f);
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
	for (USkeletalMeshComponent* Part : Parts)
	{
		Part->Stop();
		Part->SetComponentTickEnabled(false);
	}
}