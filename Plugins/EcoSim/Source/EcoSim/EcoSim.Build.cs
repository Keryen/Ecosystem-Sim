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
				"GameplayAbilities",
				"GameplayTags",
			}
			);

		// The NavMesh locomotion uses it to find points and paths, and its tests to build a NavMesh in code.
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"NavigationSystem",
			}
			);

		SetupGameplayDebuggerSupport(Target);

		// The debug descriptions (EcoAgentDebug.h) are compiled in every build but Shipping,
		// and in Shipping if the project turns the Gameplay Debugger on.
		bool bWithDebug = Target.Configuration != UnrealTargetConfiguration.Shipping || Target.bUseGameplayDebugger;
		PublicDefinitions.Add("WITH_ECOSIM_DEBUG=" + (bWithDebug ? "1" : "0"));
	}
}
