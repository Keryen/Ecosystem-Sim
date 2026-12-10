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

		SetupGameplayDebuggerSupport(Target);
	}
}
