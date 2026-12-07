// 파일 역할: MetaHuman 전투 외형의 얼굴 뼈가 몸 애니메이션을 따라가도록 포즈 프록시를 제공한다.
#include "Enemy/Human/SynapseMetaHumanFaceAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "AnimNodes/AnimNode_CopyPoseFromMesh.h"
#include "Enemy/Human/SynapseHumanEnemyCharacter.h"

struct FMetaHumanCombatFaceProxy : FAnimInstanceProxy
{
	FAnimNode_CopyPoseFromMesh CopyBody;

	explicit FMetaHumanCombatFaceProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance)
	{
		CopyBody.bUseAttachedParent = true;
		CopyBody.bUseMeshPose = true;
		CopyBody.bCopyCurves = true;
	}

	virtual void Initialize(UAnimInstance* Instance) override
	{
		FAnimInstanceProxy::Initialize(Instance);
		CopyBody.Initialize_AnyThread(FAnimationInitializeContext(this));
	}

	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
		if (const AActor* Appearance = Instance->GetOwningActor())
		{
			if (const auto* CombatActor = Cast<ASynapseHumanEnemyCharacter>(Appearance->GetAttachParentActor()))
			{
				CopyBody.SourceMeshComponent = CombatActor->GetMesh();
			}
		}
		// This native graph has no generated Blueprint PreUpdate node list.
		CopyBody.PreUpdate(Instance);
	}

	virtual void UpdateAnimationNode(const FAnimationUpdateContext& Context) override
	{
		CopyBody.CacheBones_AnyThread(FAnimationCacheBonesContext(this));
		CopyBody.Update_AnyThread(Context);
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		CopyBody.Evaluate_AnyThread(Output);
		return true;
	}
};

FAnimInstanceProxy* USynapseMetaHumanFaceAnimInstance::CreateAnimInstanceProxy()
{
	return new FMetaHumanCombatFaceProxy(this);
}

void USynapseMetaHumanFaceAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy)
{
	delete Proxy;
}