// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

using UnrealBuildTool;

public class EcoSimHost : ModuleRules
{
	public EcoSimHost(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });
	}
}
