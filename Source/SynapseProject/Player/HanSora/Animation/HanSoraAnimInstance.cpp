// 파일 역할: 몸 애니메이션 프록시. 기존 그래프 또는 런타임 리타깃 결과에 손가락 쥐기 회전을 더한다. 평가 전에 게임
// 스레드에서 필요한 값을 복사한다.
#include "HanSoraAnimInstance.h"
#include "Player/HanSora/HanSoraCharacter.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "AnimNodes/AnimNode_RetargetPoseFromMesh.h"
#include "Retargeter/IKRetargeter.h"
#include "UObject/ConstructorHelpers.h"

// ==================================================
// 몸 포즈 평가 프록시
// 기본 그래프 또는 리타깃 포즈에 복사한 손 쥐기 값으로 뼈 회전을 더한다.
// ==================================================
namespace
{
	// 익명 네임스페이스의 구현 전용 타입이다. final은 추가 상속을 막으며 UCLASS/GC 관리 대상이 아니다.
	struct FHanSoraProxy final : FAnimInstanceProxy
	{
		FAnimNode_RetargetPoseFromMesh Retarget;
		bool bRuntimeRetarget = false;
		// 프록시 생성: 리타기터가 있으면 런타임 변환을, 없으면 제작된 그래프를 사용한다.
		explicit FHanSoraProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance)
		{
			if (const UHanSoraAnimInstance* Han = Cast<UHanSoraAnimInstance>(Instance))
			{
				Retarget.IKRetargeterAsset = Han->RuntimeRetargeter;
				bRuntimeRetarget = Retarget.IKRetargeterAsset != nullptr;
			}
		}

		// 런타임 리타깃을 사용하는 경우에만 사용자 정의 루트 노드를 반환한다.
		virtual FAnimNode_Base* GetCustomRootNode() override
		{
			// &Retarget은 프록시 안에 있는 노드 값의 주소다. 이 반환에서 노드를 새로 만들지 않는다.
			return bRuntimeRetarget ? &Retarget : nullptr;
		}

		// 리타깃이 켜져 있을 때 엔진 갱신 대상에 해당 노드를 등록한다.
		virtual void GetCustomNodes(TArray<FAnimNode_Base*>& Nodes) override
		{
			// Nodes는 호출자가 제공한 배열의 참조다. 노드 주소를 추가하면 호출자의 원본 배열이 갱신된다.
			if (bRuntimeRetarget)
			{
				Nodes.Add(&Retarget);
			}
		}

		float Speed = 0.f, Grip = 0.f;
		int32 EvaluationCount = 0;
		// 게임 스레드에서 속도와 손 쥐기 값을 복사한다. 포즈 평가에서는 복사한 값을 사용한다.
		virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
		{
			FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
			// 게임 스레드 조회 결과에서 필요한 숫자만 복사한다. 평가에서는 Owner 포인터를 계속 보관/조회하지 않는다.
			const AHanSoraCharacter* Owner = Cast<AHanSoraCharacter>(Instance->TryGetPawnOwner());
			Speed = Owner ? Owner->GetVelocity().Size2D() : 0.f;
			Grip = Owner ? Owner->HandGrip : 0.f;
		}

		// 먼저 기본 몸 포즈를 얻고, 그 위에 각 손가락 관절의 쥐기 회전을 더한다.
		virtual bool Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode) override
		{
			// 제작된 이동 애니메이션 그래프와 전환·동기화 그룹을 유지한다.
			if (bRuntimeRetarget)
			{
				Retarget.Evaluate_AnyThread(Output);
			}
			else
			{
				EvaluateAnimationNode_WithRoot(Output, InRootNode);
			}
			++EvaluationCount;
			if (Grip <= KINDA_SMALL_NUMBER)
			{
				return true;
			}
			// 참조 뼈 계층으로 손가락 회전축을 구하고 현재 평가에 포함된 뼈 인덱스로 변환한다.
			// const &는 이미 있는 뼈/포즈 데이터를 복사하지 않고 읽기 위한 참조다.
			const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
			const FReferenceSkeleton& Ref = Bones.GetReferenceSkeleton();
			const TArray<FTransform>& Local = Ref.GetRefBonePose();
			TArray<FTransform> Component;
			Component.SetNum(Local.Num());
			for (int32 I = 0; I < Local.Num(); ++I)
			{
				Component[I] =
				    Ref.GetParentIndex(I) == INDEX_NONE ? Local[I] : Local[I] * Component[Ref.GetParentIndex(I)];
			}
			for (const TCHAR* Side : {TEXT("l"), TEXT("r")})
			{
				const int32 IndexBase = Ref.FindBoneIndex(FName(*FString::Printf(TEXT("index_01_%s"), Side)));
				const int32 PinkyBase = Ref.FindBoneIndex(FName(*FString::Printf(TEXT("pinky_01_%s"), Side)));
				if (IndexBase == INDEX_NONE || PinkyBase == INDEX_NONE)
				{
					continue;
				}
				FVector Axis =
				    (Component[PinkyBase].GetLocation() - Component[IndexBase].GetLocation()).GetSafeNormal();
				if (Side[0] == 'r')
				{
					Axis *= -1.f;
				}
				for (const TCHAR* Finger : {TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky"), TEXT("thumb")})
				{
					for (int32 Joint = 1; Joint <= 3; ++Joint)
					{
						const int32 Index =
						    Ref.FindBoneIndex(FName(*FString::Printf(TEXT("%s_%02d_%s"), Finger, Joint, Side)));
						if (Index == INDEX_NONE)
						{
							continue;
						}
						const FCompactPoseBoneIndex Compact = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
						if (Compact == INDEX_NONE)
						{
							continue;
						}
						// 엄지·두 번째 관절·나머지 관절에 서로 다른 굽힘 각도를 적용한다. 손 쥐기 0~1이 강도를
						// 조절한다.
						const float Degrees = (Finger[0] == 't' ? 25.f : (Joint == 2 ? 70.f : 48.f)) * Grip;
						const FVector LocalAxis = Component[Index].InverseTransformVectorNoScale(Axis).GetSafeNormal();
						// 여기의 &는 수정 가능한 원소 참조다. T.SetRotation은 Output 원본 포즈의 해당 뼈를 바꾼다.
						FTransform& T = Output.Pose[Compact];
						T.SetRotation(
						    (T.GetRotation() * FQuat(LocalAxis, FMath::DegreesToRadians(Degrees))).GetNormalized());
					}
				}
			}
			return true;
		}
	};
} // 익명 네임스페이스 끝: 이 파일 내부에서만 사용하는 구현이다.
// ==================================================
// 프록시 생성과 제거
// 엔진 수명 규약에 맞춰 일반 C++ 계산 객체를 만들고 삭제한다.
// ==================================================
// 기능: 몸 포즈를 계산하는 사용자 정의 프록시를 생성한다.
FAnimInstanceProxy* UHanSoraAnimInstance::CreateAnimInstanceProxy()
{
	// 일반 C++ 객체를 생성해 엔진 프록시 수명 규약에 맡긴다. 아래 Destroy 함수가 같은 포인터를 삭제한다.
	return new FHanSoraProxy(this);
}

// 기능: 생성한 몸 애니메이션 프록시를 삭제한다.
void UHanSoraAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy)
{
	delete Proxy;
}

// ==================================================
// 몸 평가 상태 진단
// 게임 스레드 프록시의 속도·쥐기·평가 횟수·뼈 준비 상태를 읽는다.
// ==================================================
// 기능: 진단: 속도·손 쥐기·평가 횟수·뼈 데이터 상태를 문자열로 반환한다. 게임 스레드의 프록시를 조회한다.
FString UHanSoraAnimInstance::GetPlaybackDiagnostics()
{
	// &는 게임 스레드에서 접근한 기존 프록시의 읽기 전용 참조다. UObject 소유권을 얻는 동작이 아니다.
	const FHanSoraProxy& Proxy = GetProxyOnGameThread<FHanSoraProxy>();
	return FString::Printf(TEXT("AuthoredGraph Speed=%.3f Grip=%.3f Evaluations=%d RequiredBones=%d"), Proxy.Speed,
	                       Proxy.Grip, Proxy.EvaluationCount, Proxy.GetRequiredBones().IsValid());
}

// ==================================================
// 리타게터 기본 에셋
// 파생 AnimInstance의 기본 런타임 포즈 변환 에셋을 지정한다.
// ==================================================
// 기능: 생성자: 지정된 런타임 리타기터 에셋을 찾아 포즈 변환에 사용하도록 저장한다.
UHanSoraRetargetAnimInstance::UHanSoraRetargetAnimInstance()
{
	static ConstructorHelpers::FObjectFinder<UIKRetargeter> RetargetAsset(
	    TEXT("/Game/_Assets/Synapse/Characters/HanSora/GAS/Rigs/RTG_UEFN_to_HanSora"));
	RuntimeRetargeter = RetargetAsset.Object;
}