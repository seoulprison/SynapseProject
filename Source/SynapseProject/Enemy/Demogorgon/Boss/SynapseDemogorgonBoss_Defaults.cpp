// 파일 역할: ASynapseDemogorgonBoss 생성자 구현. Defaults라는 별도 클래스가 아니라 기존 보스의 컴포넌트/기본 에셋
// 구성이다. 학습 안내: ASynapseDemogorgonBoss 생성자 구현. Defaults라는 별도 클래스가 아니라 기존 보스의 컴포넌트/기본
// 에셋 구성이다. 함께 읽기: Docs/Study/08_Boss_Attacks_Pooling_KO.md (실제 호출 흐름과 확인 문제). Responsibility:
// native component and presentation defaults. Existing boss class and method signatures are preserved. 학습 순서: Tick
// → SetState → BeginCharge → TickCharge → TryChargeHit → Landed. 기본 흐름: 대기 → 추적 → 준비 → 도약 → 회복 → 추적.
// 가까운 대상은 근접 공격으로 분기한다. 전투 상태와 물리 이동 모드는 별개다. 명중 후 Recovering 상태여도 Falling 이동
// 모드로 착지까지 내려온다. 헤더(.h)는 사용할 변수·함수의 선언, 이 파일(.cpp)은 그 함수가 실제로 하는 일을 담는다.
#include "Enemy/Demogorgon/Boss/SynapseDemogorgonBoss.h"

#include "AIController.h"
#include "Audio/AudioManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SynapseHealthComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Enemy/Demogorgon/Portal/SynapseBurrowPortal.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Components/DecalComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/StateTreeComponent.h"
#include "StateTree.h"

// ==================================================
// 보스 기본 객체 구성
// 같은 보스 클래스의 생성자에서 컴포넌트와 기본 에셋을 구성한다.
// ==================================================
// 생성자: 보스가 가질 체력·충돌·외형·이동 컴포넌트의 기본값을 만든다. 아직 전투가 시작되는 시점은 아니다.
// 호출: Unreal이 보스 객체/기본 객체를 구성할 때. StateTree/체력/외형 컴포넌트와 에셋 기본 참조를 준비한다.
// AIControllerClass는 엔진 AAIController다. 일반 적의 ASynapseEnemyAIController와 다른 연결이다.
ASynapseDemogorgonBoss::ASynapseDemogorgonBoss()
{
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> BloodImpact(
	    TEXT("/Game/_Assets/Blood_VFX_Pack/Particles/Parts/P_E_Blood_Hit.P_E_Blood_Hit"));
	BloodHitEffect = BloodImpact.Object;
	PrimaryActorTick.bCanEverTick = true;
	BossStateTree = CreateDefaultSubobject<UStateTreeComponent>(TEXT("BossStateTree"));
	BossStateTree->SetStartLogicAutomatically(false);
	CombatStateTree = TSoftObjectPtr<UStateTree>(
	    FSoftObjectPath(TEXT("/Game/_Assets/Synapse/Bosses/Demogorgon/AI/ST_Demogorgon.ST_Demogorgon")));
	GroundSlamAttenuation = CreateDefaultSubobject<USoundAttenuation>(TEXT("GroundSlamAttenuation"));
	GroundSlamAttenuation->Attenuation.bAttenuate = true;
	GroundSlamAttenuation->Attenuation.bSpatialize = true;
	GroundSlamAttenuation->Attenuation.AttenuationShapeExtents = FVector(300.f);
	GroundSlamAttenuation->Attenuation.FalloffDistance = 2500.f;
	static ConstructorHelpers::FObjectFinder<USoundBase> SlamEffectFinder(
	    TEXT("/Game/_Assets/Audio/Demogorgon/GroundSlam/SW_Demogorgon_GroundSlam_0099.SW_Demogorgon_GroundSlam_0099"));
	static ConstructorHelpers::FObjectFinder<USoundBase> SlamVoiceFinder(
	    TEXT("/Game/_Assets/Audio/Demogorgon/GroundSlam/SW_Demogorgon_GroundSlam_0100.SW_Demogorgon_GroundSlam_0100"));
	GroundSlamEffectSound = SlamEffectFinder.Object;
	GroundSlamVoice = SlamVoiceFinder.Object;
	static ConstructorHelpers::FObjectFinder<USoundBase> Burst52(
	    TEXT("/Game/_Assets/Audio/Demogorgon/GroundBurst/SW_Demogorgon_GroundBurst_0052.SW_Demogorgon_GroundBurst_0052"));
	static ConstructorHelpers::FObjectFinder<USoundBase> Burst51(
	    TEXT("/Game/_Assets/Audio/Demogorgon/GroundBurst/SW_Demogorgon_GroundBurst_0051.SW_Demogorgon_GroundBurst_0051"));
	static ConstructorHelpers::FObjectFinder<USoundBase> Burst92(
	    TEXT("/Game/_Assets/Audio/Demogorgon/GroundBurst/SW_Demogorgon_GroundBurst_0092.SW_Demogorgon_GroundBurst_0092"));
	for (USoundBase* Sound : {Burst52.Object, Burst51.Object, Burst92.Object})
		if (Sound)
			GroundBurstRiseSounds.Add(Sound);
	static ConstructorHelpers::FObjectFinder<USoundBase> Burst54(
	    TEXT("/Game/_Assets/Audio/Demogorgon/AttackSuccess/SW_Demogorgon_AttackSuccess_0054.SW_Demogorgon_AttackSuccess_0054"));
	GroundBurstExplosionSound = Burst54.Object;
	static ConstructorHelpers::FObjectFinder<USoundBase> DefeatSoundFinder(
	    TEXT("/Game/_Assets/Audio/Demogorgon/Defeat/SW_Demogorgon_Defeat_0079.SW_Demogorgon_Defeat_0079"));
	DefeatSound = DefeatSoundFinder.Object;
	static ConstructorHelpers::FObjectFinder<USoundBase> CrackExplosionFinder(TEXT(
	    "/Game/_Assets/Audio/Demogorgon/GroundCrack/SW_Demogorgon_GroundCrack_Explosion.SW_Demogorgon_GroundCrack_Explosion"));
	GroundCrackExplosionSound = CrackExplosionFinder.Object;
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	for (const int32 Number : {88, 84, 86, 44, 85, 48})
	{
		const FString Name = FString::Printf(TEXT("SW_Demogorgon_Stalking_%04d"), Number);
		const FString Path = FString::Printf(TEXT("/Game/_Assets/Audio/Demogorgon/Stalking/%s.%s"), *Name, *Name);
		ConstructorHelpers::FObjectFinder<USoundBase> VoiceFinder(*Path);
		if (VoiceFinder.Succeeded())
		{
			StalkingVoices.Add(VoiceFinder.Object);
		}
	}
	for (int32 Index = 1; Index <= 13; ++Index)
	{
		const FString SoundName = FString::Printf(TEXT("SW_Demogorgon_Attack_%04d"), Index);
		const FString SoundPath = FString::Printf(TEXT("/Game/_Assets/Audio/Demogorgon/Attack/%s.%s"), *SoundName, *SoundName);
		ConstructorHelpers::FObjectFinder<USoundBase> AttackSoundFinder(*SoundPath);
		if (AttackSoundFinder.Succeeded())
		{
			AttackSounds.Add(AttackSoundFinder.Object);
		}
	}
	static ConstructorHelpers::FObjectFinder<USoundBase> SuccessRoar0054(
	    TEXT("/Game/_Assets/Audio/Demogorgon/AttackSuccess/SW_Demogorgon_AttackSuccess_0054.SW_Demogorgon_AttackSuccess_0054"));
	static ConstructorHelpers::FObjectFinder<USoundBase> SuccessRoar0078(
	    TEXT("/Game/_Assets/Audio/Demogorgon/AttackSuccess/SW_Demogorgon_AttackSuccess_0078.SW_Demogorgon_AttackSuccess_0078"));
	static ConstructorHelpers::FObjectFinder<USoundBase> SuccessRoar0037(
	    TEXT("/Game/_Assets/Audio/Demogorgon/AttackSuccess/SW_Demogorgon_AttackSuccess_0037.SW_Demogorgon_AttackSuccess_0037"));
	for (USoundBase* Sound : {SuccessRoar0054.Object, SuccessRoar0078.Object, SuccessRoar0037.Object})
	{
		if (Sound)
		{
			AttackSuccessRoars.Add(Sound);
		}
	}
	static ConstructorHelpers::FObjectFinder<USoundBase> PortalTravelSoundFinder(
	    TEXT("/Game/_Assets/Audio/Demogorgon/Portal/SW_Demogorgon_PortalTravel_0074.SW_Demogorgon_PortalTravel_0074"));
	static ConstructorHelpers::FObjectFinder<USoundBase> ChargeMissSoundFinder(
	    TEXT("/Game/_Assets/Audio/Demogorgon/ChargeMiss/SW_Demogorgon_ChargeMiss_0082.SW_Demogorgon_ChargeMiss_0082"));
	if (ChargeMissSoundFinder.Succeeded())
	{
		ChargeMissSound = ChargeMissSoundFinder.Object;
	}
	static ConstructorHelpers::FObjectFinder<USoundBase> ChargeWindupSoundFinder(
	    TEXT("/Game/_Assets/Audio/Demogorgon/ChargeWindup/SW_Demogorgon_ChargeWindup_0094.SW_Demogorgon_ChargeWindup_0094"));
	if (ChargeWindupSoundFinder.Succeeded())
	{
		ChargeWindupSound = ChargeWindupSoundFinder.Object;
	}
	if (PortalTravelSoundFinder.Succeeded())
	{
		PortalTravelSound = PortalTravelSoundFinder.Object;
	}
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> GroundCrackDustEffectFinder(
	    TEXT("/Game/_Assets/Synapse/VFX/Niagara/NS_GroundCrack_Dust.NS_GroundCrack_Dust"));
	if (GroundCrackDustEffectFinder.Succeeded())
	{
		GroundCrackDustEffect = GroundCrackDustEffectFinder.Object;
	}
	static ConstructorHelpers::FObjectFinder<UAnimSequence> DefeatAnimationFinder(
	    TEXT("/Game/_Assets/Synapse/Bosses/Demogorgon/demogorgon_with_dbd_animations/SkeletalMeshes/"
	         "demogorgon_with_dbd_animationsDemo_QK_Stun_Drop_IN."
	         "demogorgon_with_dbd_animationsDemo_QK_Stun_Drop_IN"));
	if (DefeatAnimationFinder.Succeeded())
	{
		DeathAnimation = DefeatAnimationFinder.Object;
	}
	// 기본 하위 객체는 이 액터가 소유한다. 생성자는 기본 구성, BeginPlay는 실행 시 연결을 담당한다.
	HealthComponent = CreateDefaultSubobject<USynapseHealthComponent>(TEXT("HealthComponent"));
	// 캡슐은 이동 충돌을 맡고, 메시들은 외형만 표현한다. 값의 단위는 cm다.
	GetCapsuleComponent()->InitCapsuleSize(65.f, 140.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (const FName PartName : {FName(TEXT("BodyPart139")), FName(TEXT("BodyPart142")), FName(TEXT("BodyPart145"))})
	{
		auto* Part = CreateDefaultSubobject<USkeletalMeshComponent>(PartName);
		BodyParts.Add(Part);
		Part->SetupAttachment(GetMesh());
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		// 분리된 신체 메시들도 주 메시와 같은 뼈 포즈를 사용한다.
		Part->SetLeaderPoseComponent(GetMesh());
	}
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = StalkSpeed;
}