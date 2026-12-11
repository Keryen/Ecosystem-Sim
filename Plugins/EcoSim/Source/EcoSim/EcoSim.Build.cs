// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

using UnrealBuildTool;

public class EcoSim : ModuleRules
{
	public EcoSim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"AIModule",
				"Core",
				"CoreUObject",
				"EcoPlanner",
				"Engine",
				"GameplayTags",
			}
			);

		// The NavMesh locomotion queries the NavMesh for points, and its world tests build a NavMesh in code.
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"NavigationSystem",
			}
			);

		SetupGameplayDebuggerSupport(Target);
	}
}
