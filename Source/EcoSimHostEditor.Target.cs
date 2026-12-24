// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class EcoSimHostEditorTarget : TargetRules
{
	public EcoSimHostEditorTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("EcoSimHost");
	}
}
