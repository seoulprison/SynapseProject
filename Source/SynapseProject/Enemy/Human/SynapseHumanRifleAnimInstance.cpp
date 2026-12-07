// 파일 역할: 인간 적의 이동/소총 상태에서 보행 포즈와 반동·조준·양손 위치 보정을 구성한다.
#include "Enemy/Human/SynapseHumanRifleAnimInstance.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"
#include "Enemy/Human/SynapseMetaHumanEnemyCharacter.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNode_SequencePlayer.h"
#include "Animation/AnimNodeSpaceConversions.h"
#include "AnimNodes/AnimNode_Slot.h"
#include "AnimNodes/AnimNode_LayeredBoneBlend.h"
#include "BoneControllers/AnimNode_ModifyBone.h"
#include "BoneControllers/AnimNode_TwoBoneIK.h"
#include "AnimationRuntime.h"

// 애셋/캐릭터 접근은 GameThread의 Initialize/PreUpdate에서만 수행한다.
// 작업 스레드에서는 복사된 값과 애니메이션 노드만 평가한다.
struct FHumanRifleLocomotion : FAnimNode_Base
{
	FAnimNode_SequencePlayer_Standalone Players[9];
	float Weights[9] = {1, 0, 0, 0, 0, 0, 0, 0, 0};
	int32 PlayerCount = 5;

	virtual void Initialize_AnyThread(const FAnimationInitializeContext& Context) override
	{
		for (int32 i = 0; i < PlayerCount; ++i)
			Players[i].Initialize_AnyThread(Context);
	}

	virtual void CacheBones_AnyThread(const FAnimationCacheBonesContext& Context) override
	{
		for (int32 i = 0; i < PlayerCount; ++i)
			Players[i].CacheBones_AnyThread(Context);
	}

	virtual void Update_AnyThread(const FAnimationUpdateContext& Context) override
	{
		for (int32 i = 0; i < PlayerCount; ++i)
			Players[i].Update_AnyThread(Context.FractionalWeight(Weights[i]));
	}

	virtual void Evaluate_AnyThread(FPoseContext& Output) override
	{
		Players[0].Evaluate_AnyThread(Output);
		float Total = Weights[0];
		for (int32 i = 1; i < PlayerCount; ++i)
		{
			if (Weights[i] <= KINDA_SMALL_NUMBER)
				continue;
			FPoseContext Other(Output);
			Players[i].Evaluate_AnyThread(Other);
			FAnimationPoseData OutData(Output), OtherData(Other);
			FAnimationRuntime::BlendTwoPosesTogetherInPlace(OutData, OtherData, Total / (Total + Weights[i]));
			Total += Weights[i];
		}
		Output.Pose.NormalizeRotations();
	}
};

struct FHumanRifleProxy : FAnimInstanceProxy
{
	FHumanRifleLocomotion Locomotion;
	FAnimNode_SequencePlayer_Standalone UpperIdle;
	FAnimNode_LayeredBoneBlend UpperBodyBlend;
	FAnimNode_Slot Slot;
	FAnimNode_ConvertLocalToComponentSpace ToComponent;
	FAnimNode_ModifyBone Aim;
	FAnimNode_TwoBoneIK LeftHand;
	FAnimNode_ModifyBone LeftWrist;
	FAnimNode_ConvertComponentToLocalSpace Root;
	float MovementSpeed = 0.f;

	explicit FHumanRifleProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance)
	{
		Slot.SlotName = TEXT("DefaultSlot");
		Slot.bAlwaysUpdateSourcePose = true;
		Slot.Source.SetLinkNode(&Locomotion);
		UpperBodyBlend.BasePose.SetLinkNode(&Locomotion);
		UpperBodyBlend.BlendPoses.SetNum(1);
		UpperBodyBlend.BlendPoses[0].SetLinkNode(&Slot);
		UpperBodyBlend.BlendWeights.Init(1.f, 1);
		UpperBodyBlend.LayerSetup.SetNum(1);
		auto& UpperFilter = UpperBodyBlend.LayerSetup[0].BranchFilters.AddDefaulted_GetRef();
		UpperFilter.BoneName = TEXT("spine_01");
		UpperFilter.BlendDepth = 3;
		UpperBodyBlend.bMeshSpaceRotationBlend = true;
		ToComponent.LocalPose.SetLinkNode(&Slot);
		Aim.ComponentPose.SetLinkNode(&ToComponent);
		Aim.BoneToModify.BoneName = TEXT("spine_03");
		Aim.RotationMode = BMM_Additive;
		Aim.RotationSpace = BCS_ComponentSpace;
		LeftHand.ComponentPose.SetLinkNode(&Aim);
		LeftHand.IKBone.BoneName = TEXT("hand_l");
		LeftHand.EffectorLocationSpace = BCS_BoneSpace;
		LeftHand.EffectorTarget.BoneReference.BoneName = TEXT("hand_r");
		LeftHand.JointTargetLocationSpace = BCS_ComponentSpace;
		LeftHand.JointTargetLocation = FVector(-55, 10, 95);
		LeftHand.bMaintainEffectorRelRot = true;
		LeftWrist.ComponentPose.SetLinkNode(&LeftHand);
		LeftWrist.BoneToModify.BoneName = TEXT("hand_l");
		LeftWrist.RotationMode = BMM_Additive;
		LeftWrist.RotationSpace = BCS_BoneSpace;
		Root.ComponentPose.SetLinkNode(&LeftWrist);
	}

	virtual void Initialize(UAnimInstance* Instance) override
	{
		FAnimInstanceProxy::Initialize(Instance);
		Locomotion.PlayerCount = 5;
		Slot.Source.SetLinkNode(&Locomotion);
		ToComponent.LocalPose.SetLinkNode(&Slot);
		if (const auto* Guard = Cast<ASynapseHumanEnemyCharacter>(Instance->GetOwningActor()))
		{
			// 리타깃 대상의 실제 뼈 이름을 이용한다. 기본 Manny 이름은 기존 적에 그대로 쓴다.
			Aim.BoneToModify.BoneName = Guard->RifleAimBoneName;
			LeftHand.IKBone.BoneName = Guard->RifleLeftHandBoneName;
			LeftHand.EffectorTarget.BoneReference.BoneName = Guard->RifleRightHandBoneName;
			LeftWrist.BoneToModify.BoneName = Guard->RifleLeftHandBoneName;
			for (int32 i = 0; i < 5; ++i)
			{
				const int32 Index = FMath::Max(0, i - 1);
				if (Guard->RifleWalkAnimations.IsValidIndex(Index))
					Locomotion.Players[i].SetSequence(Guard->RifleWalkAnimations[Index]);
				Locomotion.Players[i].SetLoopAnimation(true);
				Locomotion.Players[i].SetPlayRate(i == 0 ? 0.0f : 1.0f);
			}
			if (const auto* MetaHuman = Cast<ASynapseMetaHumanEnemyCharacter>(Guard))
			{
				if (MetaHuman->RifleIdleAnimation)
				{
					Locomotion.Players[0].SetSequence(MetaHuman->RifleIdleAnimation);
					Locomotion.Players[0].SetPlayRate(1.0f);
				}
				if (MetaHuman->RifleIdleAnimation && Guard->RifleWalkAnimations.Num() >= 4 &&
				    MetaHuman->RifleRunAnimations.Num() >= 4 && MetaHuman->RifleLocomotionReferenceSpeeds.Num() >= 8)
				{
					Locomotion.PlayerCount = 9;
					for (int32 i = 1; i < 9; ++i)
					{
						if (i >= 5)
							Locomotion.Players[i].SetSequence(MetaHuman->RifleRunAnimations[i - 5]);
						Locomotion.Players[i].SetLoopAnimation(true);
						Locomotion.Players[i].SetPlayRate(1.f);
						Locomotion.Players[i].SetGroupName(TEXT("HumanLowerBodyLocomotion"));
						Locomotion.Players[i].SetGroupRole(EAnimGroupRole::CanBeLeader);
						Locomotion.Players[i].SetGroupMethod(EAnimSyncMethod::SyncGroup);
					}
					// Rifle slots affect the spine/arms while the GAS legs keep walking or running.
					UpperIdle.SetSequence(MetaHuman->RifleIdleAnimation);
					UpperIdle.SetLoopAnimation(true);
					UpperIdle.SetPlayRate(1.f);
					Slot.Source.SetLinkNode(&UpperIdle);
					ToComponent.LocalPose.SetLinkNode(&UpperBodyBlend);
				}
			}
		}
		Root.Initialize_AnyThread(FAnimationInitializeContext(this));
	}

	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
		if (const auto* Guard = Cast<ASynapseHumanEnemyCharacter>(Instance->GetOwningActor()))
		{
			const FVector Velocity = Guard->GetActorTransform().InverseTransformVectorNoScale(Guard->GetVelocity());
			const float Speed = Velocity.Size2D();
			MovementSpeed = Speed;
			const auto* MetaHuman = Cast<ASynapseMetaHumanEnemyCharacter>(Guard);
			const bool bGASLocomotion = Locomotion.PlayerCount == 9;
			const float Move = FMath::Clamp(Speed / 80.0f, 0.0f, 1.0f);
			const float Sum = FMath::Max(1.0f, FMath::Abs(Velocity.X) + FMath::Abs(Velocity.Y));
			const float RunStart = Guard->GetPatrolSpeed() + 20.f;
			const float RunEnd = FMath::Max(RunStart + 40.f, Guard->GetChaseSpeed() - 40.f);
			const float Run = bGASLocomotion ? FMath::SmoothStep(RunStart, RunEnd, Speed) : 0.f;
			const float Directions[4] = {static_cast<float>(FMath::Max(0.0, Velocity.X) / Sum),
			                             static_cast<float>(FMath::Max(0.0, -Velocity.X) / Sum),
			                             static_cast<float>(FMath::Max(0.0, -Velocity.Y) / Sum),
			                             static_cast<float>(FMath::Max(0.0, Velocity.Y) / Sum)};
			float Desired[9] = {1 - Move};
			for (int32 i = 0; i < 4; ++i)
			{
				Desired[i + 1] = Move * (1 - Run) * Directions[i];
				Desired[i + 5] = Move * Run * Directions[i];
			}
			for (int32 i = 0; i < Locomotion.PlayerCount; ++i)
			{
				Locomotion.Weights[i] = FMath::FInterpTo(Locomotion.Weights[i], Desired[i], DeltaSeconds, 10.0f);
				if (i > 0)
				{
					const float ReferenceSpeed =
					    bGASLocomotion ? FMath::Max(1.f, MetaHuman->RifleLocomotionReferenceSpeeds[i - 1]) : 150.f;
					Locomotion.Players[i].SetPlayRate(FMath::Clamp(Speed / ReferenceSpeed, bGASLocomotion ? 0.2f : 0.5f,
					                                               bGASLocomotion ? 2.0f : 2.5f));
				}
			}
			// 메시의 전방은 component +Y다. 양의 roll은 총구를 내리고 음의 roll은 올린다.
			const float Hit = Guard->GetRifleHitReaction();
			const bool bTemplateRifle = MetaHuman != nullptr;
			const bool bAuthoredHandAction = MetaHuman && MetaHuman->IsTemplateRifleHandActionActive();
			Aim.Rotation = FRotator(Hit * 6.0f, 0,
			                        -Guard->GetRifleAimPitch() - Guard->GetRifleRecoil() +
			                            (bTemplateRifle ? 0.0f : Guard->GetRifleLoweringAngle()) - Hit * 5.0f);
			Aim.Alpha = Guard->IsHumanDead() ? 0.0f : 1.0f;
			LeftHand.EffectorLocation = Guard->GetLeftGripInHandSpace();
			LeftHand.JointTargetLocation = bTemplateRifle ? FVector(45, 10, 110) : FVector(-55, 10, 95);
			LeftHand.Alpha = Guard->IsHumanDead() || bAuthoredHandAction ? 0.0f : 1.0f;
			LeftWrist.Rotation = Guard->GetRifleLeftWristRotation();
			LeftWrist.Alpha = Guard->IsHumanDead() || bAuthoredHandAction ? 0.0f : 1.0f;
		}
	}

	virtual void UpdateAnimationNode(const FAnimationUpdateContext& Context) override
	{
		Root.CacheBones_AnyThread(FAnimationCacheBonesContext(this));
		Root.Update_AnyThread(Context);
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		Root.Evaluate_AnyThread(Output);
		return true;
	}
};

FAnimInstanceProxy* USynapseHumanRifleAnimInstance::CreateAnimInstanceProxy()
{
	return new FHumanRifleProxy(this);
}
void USynapseHumanRifleAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy)
{
	delete Proxy;
}

FString USynapseHumanRifleAnimInstance::GetLocomotionDiagnostics()
{
	const FHumanRifleProxy& Proxy = GetProxyOnGameThread<FHumanRifleProxy>();
	float Walk = 0.f, Run = 0.f;
	for (int32 i = 1; i < 5; ++i)
		Walk += Proxy.Locomotion.Weights[i];
	for (int32 i = 5; i < 9; ++i)
		Run += Proxy.Locomotion.Weights[i];
	return FString::Printf(TEXT("Players=%d Speed=%.2f Idle=%.3f Walk=%.3f Run=%.3f UpperBodyLayer=%d"),
	                       Proxy.Locomotion.PlayerCount, Proxy.MovementSpeed, Proxy.Locomotion.Weights[0], Walk, Run,
	                       Proxy.Locomotion.PlayerCount == 9);
}