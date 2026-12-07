// 파일 역할: 기준 스켈레톤 포즈에 맞춰 애니메이션 트랙의 바인드 크기를 복원하는 에디터 도구.
// 학습 안내: 애니메이션·블루프린트·내비·시험 입력 보조 함수들을 제공하는 정적 함수 모음이다.
// 연결해서 읽기: 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// 구분할 점: WITH_EDITOR 구간과 런타임 함수를 구분한다. MarkPackageDirty는 변경 표시이며 디스크 저장이 아니다.
// 구현 읽기: 리타깃 전용 cpp: 참조 포즈와 트랙을 읽고 바인드 스케일·골반 이동을 보정하여 애니메이션 데이터 컨트롤러로
// 기록한다. 구현 읽기: const TArray<FTransform>&는 원본 참조 포즈를 읽고, RefGlobal/Tracks는 이 함수의 값 배열이다.

#include "SynapseAnimationAssetTools.h"
#if WITH_EDITOR
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Engine/SkeletalMesh.h"
#endif

// ==================================================
// 참조 포즈·리타깃 트랙 보정
// 외부 에디터 작업이나 자동 테스트가 함수를 호출한다. 이 타입은 자체 NPC 행동 상태를 보관하지 않는다.
// ==================================================
// 기능: 에디터 보정: 기준 뼈 포즈의 크기를 애니메이션 트랙에 복원하고 골반 이동을 부모 크기로 보정한다. 원본 트랙
// 데이터를 바꾸므로 별도 검증·저장이 필요하다.
bool USynapseAnimationAssetTools::RestoreRetargetBindScales(UAnimSequence* Sequence, USkeletalMesh* Mesh,
                                                            FName PelvisBone)
{
#if WITH_EDITOR
	if (!Sequence || !Mesh || Sequence->GetSkeleton() != Mesh->GetSkeleton())
	{
		return false;
	}
	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	// 학습 포인트: 원본/복사: &로 참조 포즈 원본을 읽고 아래 RefGlobal은 별도 값 배열로 복사하여 계산한다.
	const TArray<FTransform>& RefLocal = Ref.GetRefBonePose();
	const int32 NumBones = Ref.GetNum();
	const IAnimationDataModel* Model = Sequence->GetDataModel();
	const int32 NumKeys = Model->GetNumberOfKeys();
	TArray<FTransform> RefGlobal = RefLocal;
	TArray<TArray<FTransform>> Tracks;
	Tracks.SetNum(NumBones);
	for (int32 B = 0; B < NumBones; ++B)
	{
		int32 Parent = Ref.GetParentIndex(B);
		if (Parent != INDEX_NONE)
		{
			RefGlobal[B] = RefLocal[B] * RefGlobal[Parent];
		}
		if (Model->IsValidBoneTrackName(Ref.GetBoneName(B)))
		{
			Model->GetBoneTrackTransforms(Ref.GetBoneName(B), Tracks[B]);
		}
		else
		{
			Tracks[B].Init(RefLocal[B], NumKeys);
		}
	}
	for (int32 B = 0; B < NumBones; ++B)
	{
		const int32 Parent = Ref.GetParentIndex(B);
		const FVector ParentScale = Parent == INDEX_NONE ? FVector::OneVector : RefGlobal[Parent].GetScale3D();
		for (FTransform& T : Tracks[B])
		{
			T.SetScale3D(RefLocal[B].GetScale3D());
			if (Ref.GetBoneName(B) == PelvisBone)
			{
				T.SetTranslation(T.GetTranslation() / ParentScale);
			}
		}
	}
	// 학습 포인트: 인터페이스 참조: Sequence가 제공한 데이터 컨트롤러를 &로 받아 기록을 요청한다. UObject를 새로
	// 생성하는 선언이 아니다.
	IAnimationDataController& Controller = Sequence->GetController();
	Controller.OpenBracket(FText::FromString(TEXT("Preserve target bind scale in retargeted poses")), false);
	for (int32 B = 0; B < NumBones; ++B)
	{
		TArray<FVector> Pos, Scale;
		TArray<FQuat> Rot;
		for (const FTransform& T : Tracks[B])
		{
			Pos.Add(T.GetTranslation());
			Rot.Add(T.GetRotation().GetNormalized());
			Scale.Add(T.GetScale3D());
		}
		Controller.AddBoneCurve(Ref.GetBoneName(B), false);
		Controller.SetBoneTrackKeys(Ref.GetBoneName(B), Pos, Rot, Scale, false);
	}
	Controller.CloseBracket(false);
	Sequence->MarkPackageDirty();
	return true;
#else
	return false;
#endif
}