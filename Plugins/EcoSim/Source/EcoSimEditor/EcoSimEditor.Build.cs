// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class EcoSimEditor : ModuleRules
{
	public EcoSimEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"EcoSim",
				"EcoPlanner",
                "UnrealEd",
            }
			);
	}
}
