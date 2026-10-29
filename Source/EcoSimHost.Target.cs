// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class EcoSimHostTarget : TargetRules
{
	public EcoSimHostTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("EcoSimHost");
	}
}
