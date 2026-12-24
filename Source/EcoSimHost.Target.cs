// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class EcoSimHostTarget : TargetRules
{
	public EcoSimHostTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("EcoSimHost");
	}
}
