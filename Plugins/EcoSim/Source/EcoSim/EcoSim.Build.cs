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

		// The NavMesh locomotion queries the NavMesh for points, and its world tests build a NavMesh in code.
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"NavigationSystem",
			}
			);

		SetupGameplayDebuggerSupport(Target);

		// The debug descriptions (EcoAgentDebug.h) compile only where something can read them:
		// every build but Shipping, and Shipping when the project turns the Gameplay Debugger on.
		bool bWithDebug = Target.Configuration != UnrealTargetConfiguration.Shipping || Target.bUseGameplayDebugger;
		PublicDefinitions.Add("WITH_ECOSIM_DEBUG=" + (bWithDebug ? "1" : "0"));
	}
}
