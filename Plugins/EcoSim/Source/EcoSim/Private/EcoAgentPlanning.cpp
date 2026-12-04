// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentPlanning.h"

#include "EcoAction.h"
#include "EcoAgentState.h"

namespace
{
	/** Registers each tag as a fact and returns their ids. A tag that no longer fits in the registry is reported and left out. */
	TArray<FEcoFactId> RegisterFacts(FEcoFactRegistry& Registry, const FGameplayTagContainer& Tags)
	{
		TArray<FEcoFactId> Ids;
		Ids.Reserve(Tags.Num());
		for (const FGameplayTag& Tag : Tags)
		{
			const FEcoFactId Id = Registry.Register(Tag);
			if (ensureMsgf(Id != INDEX_NONE, TEXT("EcoSim: fact %s left out; a creature's actions and goals can use at most %d facts."), *Tag.ToString(), FEcoFactRegistry::MaxFacts))
			{
				Ids.Add(Id);
			}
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
		FEcoActionDef& Def = Actions.AddDefaulted_GetRef();
		const FEcoAction* const Action = Slot.GetPtr();
		if (!Action)
		{
			continue;
		}
		Def.DebugName = Action->Label.IsNone() ? Slot.GetScriptStruct()->GetFName() : Action->Label;
		Def.PreconditionsTrue = RegisterFacts(Registry, Action->PreconditionsTrue);
		Def.PreconditionsFalse = RegisterFacts(Registry, Action->PreconditionsFalse);
		Def.EffectsTrue = RegisterFacts(Registry, Action->EffectsTrue);
		Def.EffectsFalse = RegisterFacts(Registry, Action->EffectsFalse);
		Def.Cost = Action->Cost;
	}

	Goals.Reserve(Definitions.Goals.Num());
	for (const FEcoGoalDefinition& Goal : Definitions.Goals)
	{
		Goals.Add({ RegisterFacts(Registry, Goal.RequiredFacts) });
	}
}
