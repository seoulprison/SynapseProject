// 파일 역할: 얼굴 애니메이션 프록시. 몸 포즈를 복사하고 눈·턱·눈썹·입꼬리 커브를 출력하여 메타휴먼 얼굴 후처리에
// 전달한다.
#include "HanSoraFaceAnimInstance.h"
#include "Player/HanSora/HanSoraCharacter.h"
#include "Cinematics/SynapseDormSlumIntroDirector.h"
#include "Animation/AnimInstanceProxy.h"
#include "AnimNodes/AnimNode_CopyPoseFromMesh.h"
#include "EngineUtils.h"

// ==================================================
// 얼굴 포즈·커브 평가 프록시
// 부모 몸 포즈와 복사한 표정 값을 얼굴 평가 결과로 결합한다.
// ==================================================
namespace
{
	// 컷신 시간으로 계산하므로 일시정지와 시점 이동에도 눈꺼풀이 몸 모션과 함께 움직인다.
	float GetIntroBlink(double Time)
	{
		for (const double Start : {1.8, 5.3, 9.1, 12.4, 15.6, 19.7})
		{
			const double Elapsed = Time - Start;
			if (Elapsed < 0.0 || Elapsed >= 0.24)
				continue;
			if (Elapsed < 0.07)
				return FMath::SmoothStep(0.f, 0.07f, static_cast<float>(Elapsed));
			if (Elapsed < 0.10)
				return 1.f;
			return 1.f - FMath::SmoothStep(0.10f, 0.24f, static_cast<float>(Elapsed));
		}
		return 0.f;
	}

	// 얼굴 평가용 비 UObject 상태다. 아래 AnimInstance의 Create/Destroy 함수가 new/delete를 짝으로 관리한다.
	struct FHanSoraFaceProxy final : FAnimInstanceProxy
	{
		FAnimNode_CopyPoseFromMesh CopyBody;
		TWeakObjectPtr<ASynapseDormSlumIntroDirector> IntroDirector;
		float Blink = 0.f, Jaw = 0.f, BrowDown = 0.f, BrowRaise = 0.f, Frown = 0.f, Smile = 0.f;
		// 얼굴이 부착된 부모 메시에서 몸 포즈를 복사하도록 초기화한다.
		explicit FHanSoraFaceProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance)
		{
			CopyBody.bUseAttachedParent = true;
		}

		// 얼굴의 기본 뼈 포즈를 공급하는 복사 노드를 루트로 제공한다.
		virtual FAnimNode_Base* GetCustomRootNode() override
		{
			// CopyBody는 값 멤버, &CopyBody는 그 멤버를 가리키는 포인터다. 엔진에 사용할 루트 노드 주소를 준다.
			return &CopyBody;
		}

		// 엔진의 애니메이션 갱신 대상에 몸 포즈 복사 노드를 등록한다.
		virtual void GetCustomNodes(TArray<FAnimNode_Base*>& Nodes) override { Nodes.Add(&CopyBody); }

		// 게임 스레드에서 부모 또는 소유 한소라를 찾고 얼굴 제어 값을 복사한다.
		virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
		{
			// 외형 자식 액터를 소유자로 받으면 부모 한소라를 찾고, 직접 한소라에 달린 경우에는 자신을 검사한다.
			FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
			AActor* Actor = Instance->GetOwningActor();
			const AHanSoraCharacter* Owner = Cast<AHanSoraCharacter>(Actor ? Actor->GetParentActor() : nullptr);
			if (!Owner)
			{
				Owner = Cast<AHanSoraCharacter>(Actor);
			}
			// 삼항 연산자는 nullptr일 때 멤버 접근을 건너뛰고 기본값을 선택한다. 평가 전에 얼굴 숫자를 복사한다.
			Blink = Owner ? Owner->GetFaceControl(TEXT("Blink")) : 0.f;
			// Sequencer의 외형 액터는 실제 플레이어가 아니어서 기존 자동 Blink를 받지 못한다.
			if (!Owner && Actor && Actor->ActorHasTag(TEXT("SynapseIntroVisual")))
			{
				if (!IntroDirector.IsValid() || !IntroDirector->IsIntroPlaying())
				{
					IntroDirector.Reset();
					for (TActorIterator<ASynapseDormSlumIntroDirector> It(Actor->GetWorld()); It; ++It)
					{
						if (It->IsIntroPlaying())
						{
							IntroDirector = *It;
							break;
						}
					}
				}
				if (IntroDirector.IsValid())
					Blink = GetIntroBlink(IntroDirector->GetIntroTimeSeconds());
			}
			Jaw = Owner ? Owner->GetFaceControl(TEXT("JawOpen")) : 0.f;
			BrowDown = Owner ? Owner->GetFaceControl(TEXT("BrowDown")) : 0.f;
			BrowRaise = Owner ? Owner->GetFaceControl(TEXT("BrowRaise")) : 0.f;
			Frown = Owner ? Owner->GetFaceControl(TEXT("Frown")) : 0.f;
			Smile = Owner ? Owner->GetFaceControl(TEXT("Smile")) : 0.f;
		}

		// 몸 포즈를 평가한 뒤 좌우 얼굴 커브에 값을 기록한다. 이름은 RigLogic이 읽으므로 임의로 번역하지 않는다.
		virtual bool Evaluate(FPoseContext& Output) override
		{
			// Output은 호출자가 제공한 포즈 참조다. Curve 값 변경이 결과에 직접 반영된다.
			CopyBody.Evaluate_AnyThread(Output);
			Output.Curve.Set(TEXT("CTRL_expressions_eyeBlinkL"), Blink);
			Output.Curve.Set(TEXT("CTRL_expressions_eyeBlinkR"), Blink);
			Output.Curve.Set(TEXT("CTRL_expressions_jawOpen"), Jaw);
			for (const TCHAR* Side : {TEXT("L"), TEXT("R")})
			{
				Output.Curve.Set(FName(*FString::Printf(TEXT("CTRL_expressions_browDown%s"), Side)), BrowDown);
				Output.Curve.Set(FName(*FString::Printf(TEXT("CTRL_expressions_browRaiseIn%s"), Side)), BrowRaise);
				Output.Curve.Set(FName(*FString::Printf(TEXT("CTRL_expressions_mouthCornerDepress%s"), Side)), Frown);
				Output.Curve.Set(FName(*FString::Printf(TEXT("CTRL_expressions_mouthCornerPull%s"), Side)), Smile);
			}
			return true;
		}
	};
} // 익명 네임스페이스 끝: 이 파일 내부에서만 사용하는 구현이다.
// ==================================================
// 얼굴 프록시 생성과 제거
// 계산 객체의 생성과 삭제를 엔진 수명 진입점에 맞춰 짝짓는다.
// ==================================================
// 기능: 몸 포즈 복사와 얼굴 커브 출력을 담당하는 프록시를 생성한다.
FAnimInstanceProxy* UHanSoraFaceAnimInstance::CreateAnimInstanceProxy()
{
	return new FHanSoraFaceProxy(this);
}

// 기능: 생성한 얼굴 애니메이션 프록시를 삭제한다.
void UHanSoraFaceAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy)
{
	delete Proxy;
}