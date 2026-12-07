// 파일 역할: 모듈 빌드 설정: 사용하는 엔진 모듈과 헤더 검색 경로를 지정한다. 실행 중 게임 로직이 아니라 컴파일·링크
// 단계에 적용된다. Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SynapseProject : ModuleRules
{
	public SynapseProject(ReadOnlyTargetRules Target) : base(Target)
	{
		// 여러 소스가 공유하는 미리 컴파일된 헤더 사용 방식을 지정한다.
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// 공개 헤더에서도 필요한 모듈 의존성이다. 이름은 엔진 모듈 식별자이므로 유지한다.
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore",
			                                                "EnhancedInput", "AIModule", "StateTreeModule",
			                                                "GameplayStateTreeModule", "UMG", "Slate" });

		// 이 모듈 내부 구현에 필요한 의존성이다.
		PrivateDependencyModuleNames.AddRange(new string[] { "AnimGraphRuntime", "SlateCore", "NavigationSystem",
			                                                 "BlendStack", "IKRig", "Niagara", "LevelSequence",
			                                                 "MovieScene", "HairStrandsCore" });

		// 에디터 도구 모듈은 에디터 타깃에서만 연결한다.
		if (Target.bBuildEditor)
			// 이 모듈 내부 구현에 필요한 의존성이다.
			PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "AssetRegistry", "BlueprintGraph",
				                                                 "StateTreeEditorModule", "PropertyBindingUtils" });

		// 헤더를 찾을 추가 경로다. 실제 에셋 폴더를 등록하는 목록은 아니다.
		PublicIncludePaths.AddRange(
		    new string[] { "SynapseProject", "SynapseProject/Variant_Platforming",
			               "SynapseProject/Variant_Platforming/Animation", "SynapseProject/Variant_Combat",
			               "SynapseProject/Variant_Combat/AI", "SynapseProject/Variant_Combat/Animation",
			               "SynapseProject/Variant_Combat/Gameplay", "SynapseProject/Variant_Combat/Interfaces",
			               "SynapseProject/Variant_Combat/UI", "SynapseProject/Variant_SideScrolling",
			               "SynapseProject/Variant_SideScrolling/AI", "SynapseProject/Variant_SideScrolling/Gameplay",
			               "SynapseProject/Variant_SideScrolling/Interfaces",
			               "SynapseProject/Variant_SideScrolling/UI" });

		// Slate UI를 사용할 경우 아래 주석 처리된 의존성을 활성화한다.
		// 비활성 의존성 예시: PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// 온라인 기능을 사용할 경우 아래 의존성을 활성화한다.
		// 비활성 의존성 예시: PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// 스팀 온라인 서브시스템을 쓰려면 uproject의 플러그인 목록에서 해당 플러그인을 활성화한다.
	}
}
