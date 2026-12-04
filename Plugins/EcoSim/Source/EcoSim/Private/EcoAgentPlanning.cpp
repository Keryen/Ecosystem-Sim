// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentPlanning.h"

#include "EcoAction.h"
#include "EcoAgentState.h"

namespace
{
	/**
	 * Registers each tag as a fact and returns their ids. A tag that no longer fits in the registry is reported and kept
	 * as INDEX_NONE, an unknown fact: the planner can never make it true, so an action or goal needing it is unusable,
	 * where dropping it would make that action or goal easier.
	 */
	TArray<FEcoFactId> RegisterFacts(FEcoFactRegistry& Registry, const FGameplayTagContainer& Tags)
	{
		TArray<FEcoFactId> Ids;
		Ids.Reserve(Tags.Num());
		for (const FGameplayTag& Tag : Tags)
		{
			const FEcoFactId Id = Registry.Register(Tag);
			ensureMsgf(Id != INDEX_NONE, TEXT("EcoSim: fact %s kept as an unknown fact; a creature's actions and goals can use at most %d facts."), *Tag.ToString(), FEcoFactRegistry::MaxFacts);
			Ids.Add(Id);
		}
		return Ids;
	}
}

void FEcoAgentPlanning::Build(const FEcoAgentDefinitions& Definitions)
{
	*this = FEcoAgentPlanning();

	Actions.Reserve(Definitions.Actions.Num());
	for (const TInstancedStruct<FEcoAction>& Slot : Definitions.Actions)
	{
		FEcoPlanAction& PlanAction = Actions.AddDefaulted_GetRef();
		const FEcoAction* const Action = Slot.GetPtr();
		if (!Action)
		{
			continue;
		}
		PlanAction.DebugName = Action->Label.IsNone() ? Slot.GetScriptStruct()->GetFName() : Action->Label;
		PlanAction.PreconditionsTrue = RegisterFacts(Registry, Action->PreconditionsTrue);
		PlanAction.PreconditionsFalse = RegisterFacts(Registry, Action->PreconditionsFalse);
		PlanAction.EffectsTrue = RegisterFacts(Registry, Action->EffectsTrue);
		PlanAction.EffectsFalse = RegisterFacts(Registry, Action->EffectsFalse);
		PlanAction.Cost = Action->Cost;
	}

	Goals.Reserve(Definitions.Goals.Num());
	for (const FEcoGoalDefinition& Goal : Definitions.Goals)
	{
		Goals.Add({ RegisterFacts(Registry, Goal.RequiredFacts) });
	}

	// Groups only after every fact is registered: the registry leaves out members it does not know yet.
	for (const FGameplayTag& Parent : Definitions.ExclusiveFactGroups)
	{
		TArray<FEcoFactId> Members;
		for (FEcoFactId Id = 0; Id < Registry.Num(); ++Id)
		{
			const FGameplayTag Fact = Registry.GetTag(Id);
			if (Fact.MatchesTag(Parent))
			{
				Members.Add(Id);
			}
		}
		Registry.AddExclusiveGroup(Members);
	}

	for (FEcoPlanAction& PlanAction : Actions)
	{
		for (const FEcoFactId Other : Registry.GetExclusiveEffectsFalse(PlanAction.EffectsTrue))
		{
			PlanAction.EffectsFalse.AddUnique(Other);
		}
	}
}
