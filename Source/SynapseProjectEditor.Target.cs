// 파일 역할: 에디터 빌드 대상 설정: 에디터 실행용 타깃 종류와 프로젝트 모듈을 지정한다.
// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class SynapseProjectEditorTarget : TargetRules
{
	public SynapseProjectEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("SynapseProject");
	}
}