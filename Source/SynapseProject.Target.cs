// 파일 역할: 게임 빌드 대상 설정: 게임 실행용 타깃 종류와 프로젝트 모듈을 지정한다.
// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class SynapseProjectTarget : TargetRules
{
	public SynapseProjectTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("SynapseProject");
	}
}