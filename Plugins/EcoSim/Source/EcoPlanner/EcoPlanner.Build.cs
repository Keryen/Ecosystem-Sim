// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class EcoPlanner : ModuleRules
{
	public EcoPlanner(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"GameplayTags"
			}
			);
	}
}
