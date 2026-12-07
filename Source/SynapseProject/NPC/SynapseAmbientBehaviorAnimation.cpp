// 파일 역할: 주변 NPC의 애니메이션 프록시와 블렌드 스택 포즈 평가.
// 학습 안내: 주변 NPC의 대기·배회 컴포넌트, 애니메이션 인스턴스, NPC 액터를 함께 선언하는 계열이다.
// 연결해서 읽기: NPC가 행동 컴포넌트를 생성하고 일반 AIController로 이동한다. 애니메이션 프록시는 행동 결과를 읽어
// 포즈를 만든다. 구분할 점: 이 행동은 Tick와 시각 값으로 결정하며 StateTree나 FTimerManager로 예약하지 않는다. 구현
// 읽기: 애니메이션 전용 cpp: PreUpdate가 게임 스레드에서 행동 값과 속도를 읽고 Evaluate가 BlendStack의 최종 포즈를
// 평가한다. 구현 읽기: 익명 namespace의 FAmbientProxy는 일반 C++ struct다. UAnimInstance의 Create/Destroy 쌍에서
// new/delete로 수명을 관리한다.

#include "SynapseAmbientBehavior.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "BlendStack/AnimNode_BlendStack.h"

// ==================================================
// 주변 NPC 포즈 프록시 구성
// NPC가 행동 컴포넌트를 생성하고 일반 AIController로 이동한다. 애니메이션 프록시는 행동 결과를 읽어 포즈를 만든다.
// ==================================================
namespace
{
	// Native proxies have no AnimBP-generated NodeData in cooked builds. Use the
	// standalone node's explicit API instead of folded Blueprint input getters.
	struct FNativeAmbientBlendStack final : FAnimNode_BlendStack_Standalone
	{
		UAnimationAsset* AnimationAsset = nullptr;
		float AnimationTime = 0.f;
		float BlendTime = .35f;
		float WantedPlayRate = 1.f;
		bool bLoop = true;
		bool bForceBlendTo = false;

		virtual void UpdateAssetPlayer(const FAnimationUpdateContext& Context) override
		{
			if (!AnimationAsset)
			{
				Reset();
				return;
			}
			if (bForceBlendTo || GetAnimAsset() != AnimationAsset)
			{
				BlendTo(Context, AnimationAsset, FMath::Max(0.f, AnimationTime), bLoop,
				        false, nullptr, BlendTime, nullptr, UE::Anim::DefaultBlendOption,
				        false, NAME_None, FVector::ZeroVector, WantedPlayRate);
				bForceBlendTo = false;
			}
			UpdatePlayRate(WantedPlayRate);
			FAnimNode_BlendStack_Standalone::UpdateAssetPlayer(Context);
		}
	};

	// 학습 포인트: 일반 C++ 수명: 이 struct에는 UCLASS/GENERATED_BODY가 없으며 UObject GC의 직접 관리 대상이 아니다.
	struct FAmbientProxy final : FAnimInstanceProxy
	{
		FNativeAmbientBlendStack Stack;
		int32 PreviousRevision = -1;
		// 학습 포인트: 참조 캐시: 직전 클립의 주소를 비교하는 raw pointer다. UPROPERTY 소유 필드가 아니며 행동
		// 컴포넌트의 자산 참조와 구별한다.
		UAnimationAsset* PreviousAsset = nullptr;

		// 프록시 생성: 대기와 걷기 포즈를 섞는 블렌드 스택의 기본 전환 시간을 지정한다.

		explicit FAmbientProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) { Stack.BlendTime = .35f; }

		// 이 프록시가 평가할 루트 노드로 블렌드 스택을 제공한다.

		virtual FAnimNode_Base* GetCustomRootNode() override
		{
			// 학습 포인트: 주소/수명: &는 멤버 Stack의 주소를 반환한다. 지역 임시 노드가 아니라 살아 있는 프록시의
			// 멤버를 가리킨다.
			return &Stack;
		}

		// 엔진이 초기화·갱신할 사용자 정의 애니메이션 노드를 등록한다.

		// 학습 포인트: 참조의 두 층: Nodes의 &는 호출자의 배열 원본이며, 배열 요소 FAnimNode_Base*는 프록시 멤버 노드의
		// 주소다.
		virtual void GetCustomNodes(TArray<FAnimNode_Base*>& Nodes) override { Nodes.Add(&Stack); }

		// 게임 스레드에서 행동 컴포넌트와 실제 속도를 읽어 평가용 값을 준비한다.

		// ==================================================
		// 행동 값 읽기와 포즈 평가
		// 게임 스레드에서 클립·속도를 준비하고 BlendStack의 최종 포즈를 평가한다.
		// ==================================================
		virtual void PreUpdate(UAnimInstance* Instance, float Delta) override
		{
			FAnimInstanceProxy::PreUpdate(Instance, Delta);

			AActor* Owner = Instance->GetOwningActor();
			USynapseAmbientBehavior* Behavior =
			    Owner ? Owner->FindComponentByClass<USynapseAmbientBehavior>() : nullptr;

			if (!Behavior)
			{
				return;
			}

			const float Speed = Owner->GetVelocity().Size2D();
			const bool Moving = Speed > 8.f && Behavior->WalkAnimation;
			UAnimationAsset* Asset = Moving ? Behavior->WalkAnimation.Get() : Behavior->CurrentIdle.Get();
			// 클립 또는 대기 선택 번호가 바뀔 때만 새 전환을 시작한다. 매 프레임 처음부터 재생하지 않는다.
			const bool Changed = Asset != PreviousAsset || (!Moving && PreviousRevision != Behavior->AnimationRevision);

			Stack.AnimationAsset = Asset;
			Stack.bLoop = true;
			Stack.BlendTime = Behavior->TransitionSeconds;
			Stack.WantedPlayRate = Moving ? FMath::Clamp(Speed / FMath::Max(Behavior->WalkSpeed, 1.f), .5f, 1.35f)
			                              : Behavior->CurrentPlayRate;
			Stack.bForceBlendTo = Changed;
			Stack.AnimationTime = Changed ? (Moving ? 0.f : Behavior->StartPosition) : -1.f;

			PreviousAsset = Asset;
			PreviousRevision = Behavior->AnimationRevision;
		}

		// 준비한 블렌드 스택을 평가하여 최종 뼈 포즈를 출력한다.

		virtual bool Evaluate(FPoseContext& Output) override
		{
			Stack.Evaluate_AnyThread(Output);
			return true;
		}
	};
} // 익명 네임스페이스 끝: 이 파일 내부에서만 사용하는 구현이다.

// ==================================================
// 프록시 생성과 해제
// 일반 C++ 프록시의 new/delete를 UAnimInstance 수명 콜백에 연결한다.
// ==================================================
// 기능: 애니메이션 계산용 프록시를 생성한다. 실제 포즈 평가와 전환은 프록시의 블렌드 스택에서 수행한다.
FAnimInstanceProxy* USynapseAmbientAnimInstance::CreateAnimInstanceProxy()
{
	// 학습 포인트: 생성/this: this는 현재 UAnimInstance 주소다. new는 프록시를 생성하며 아래 DestroyAnimInstanceProxy가
	// 해제한다.
	return new FAmbientProxy(this);
}

// 기능: 생성한 애니메이션 프록시를 삭제하여 수명을 마무리한다.
void USynapseAmbientAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy)
{
	// 학습 포인트: 해제 경계: 이 delete는 위에서 new한 일반 C++ 프록시에 대응한다. UObject 컴포넌트/자산 포인터에
	// 적용하는 규칙이 아니다.
	delete Proxy;
}
