// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentPlanning.h"

#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoSimLog.h"

namespace
{
	/**
	 * Registers each tag as a fact and returns the ids.
	 * A tag that does not fit in the registry gets INDEX_NONE, an unknown fact that the planner can never make true.
	 * The action or goal that needs it is then unusable, while leaving the tag out would make it easier.
	 * Such a tag is reported once per build: Reported holds those already reported.
	 */
	TArray<FEcoFactId> RegisterFacts(FEcoFactRegistry& Registry, const FGameplayTagContainer& Tags, FGameplayTagContainer& Reported)
	{
		TArray<FEcoFactId> Ids;
		Ids.Reserve(Tags.Num());
		for (const FGameplayTag& Tag : Tags)
		{
			const FEcoFactId Id = Registry.Register(Tag);
			if (Id == INDEX_NONE && !Reported.HasTagExact(Tag))
			{
				Reported.AddTag(Tag);
				const FString Message = FString::Printf(TEXT("EcoSim: fact %s kept as an unknown fact; an agent's actions and goals can use at most %d facts."), *Tag.ToString(), FEcoFactRegistry::MaxFacts);
				UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
				ensureMsgf(false, TEXT("%s"), *Message);
			}

			Ids.Add(Id);
		}

		return Ids;
	}

	/**
	 * Returns the facts an agent believes when it is added: its starting facts,
	 * and the satisfied fact of each need that starts below its threshold.
	 * Ignores tags that the registry does not know, and reports two true facts of the same exclusive group.
	 */
	FEcoWorldState MakeStartingFacts(const FEcoFactRegistry& Registry, const FEcoAgentDefinitions& Definitions, const TArray<FEcoFactId>& NeedSatisfiedFacts)
	{
		FEcoWorldState Facts;
		for (const FGameplayTag& Tag : Definitions.StartingFacts)
		{
			Facts.Set(Registry.Find(Tag), true);
		}

		for (int32 Index = 0; Index < Definitions.Needs.Num(); ++Index)
		{
			const FEcoNeedDefinition& Need = Definitions.Needs[Index];
			if (Need.StartingValue < Need.SatisfiedThreshold)
			{
				Facts.Set(NeedSatisfiedFacts[Index], true);
			}
		}

		for (FEcoFactId Id = 0; Id < Registry.Num(); ++Id)
		{
			if (!Facts.Get(Id))
			{
				continue;
			}

			const bool bOtherTrue = Registry.GetExclusiveEffectsFalse(MakeArrayView(&Id, 1)).ContainsByPredicate([&Facts](const FEcoFactId Other) { return Facts.Get(Other); });
			if (bOtherTrue)
			{
				const FString Message = FString::Printf(TEXT("EcoSim: fact %s and another fact start true in one exclusive group; at most one can be true."), *Registry.GetTag(Id).ToString());
				UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
				ensureMsgf(false, TEXT("%s"), *Message);
			}
		}

		return Facts;
	}

	/**
	 * Adds an arrival fact for each set of target kinds that some action is done at. The actions done there need it.
	 * An action that goes there makes it true, and the arrival facts of the other sets false.
	 * Reports an action done at a target that no action goes to, an action that goes
	 * where nothing is done and has no effect of its own, and a fact that does not fit in the registry.
	 * Call it once Planning has its actions and target kinds and every tag is registered,
	 * so that tags get their place in the registry first.
	 */
	void AddAtTargetFacts(FEcoAgentPlanning& Planning, const FEcoAgentDefinitions& Definitions)
	{
		// For each set: whether an action goes there, whether one is done there, and its arrival fact or INDEX_NONE.
		TArray<bool> IsGoneTo;
		IsGoneTo.SetNumZeroed(Planning.TargetKinds.Num());
		TArray<bool> IsUsed;
		IsUsed.SetNumZeroed(Planning.TargetKinds.Num());
		TArray<FEcoFactId> SetFacts;
		SetFacts.Init(INDEX_NONE, Planning.TargetKinds.Num());

		// Calls Function for every action that has target kinds, with the index of its set.
		const auto ForEachWithSet = [&Definitions, &Planning](const TFunctionRef<void(const FEcoAction&, FEcoPlanAction&, int32)> Function)
		{
			for (FEcoActionIndex Index = 0; Index < Planning.Actions.Num(); ++Index)
			{
				if (Planning.ActionTargetKinds[Index] != INDEX_NONE)
				{
					Function(Definitions.Actions[Index].Get(), Planning.Actions[Index], Planning.ActionTargetKinds[Index]);
				}
			}
		};

		ForEachWithSet([&IsGoneTo](const FEcoAction& Action, FEcoPlanAction&, const int32 Set) { IsGoneTo[Set] |= Action.GoesToTarget(); });

		ForEachWithSet([&Planning, &IsGoneTo, &IsUsed, &SetFacts](const FEcoAction& Action, FEcoPlanAction& PlanAction, const int32 Set)
		{
			if (Action.GoesToTarget() || Action.WorksFromAfar())
			{
				return;
			}

			IsUsed[Set] = true;
			const FString Kinds = Planning.TargetKinds[Set].ToStringSimple();
			if (!IsGoneTo[Set])
			{
				UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s is done at its target, but no action goes to %s, so the agent can use it only where it already stands; add a Move To Target with the same Target Kinds."), *PlanAction.DebugName.ToString(), *Kinds);
			}

			if (SetFacts[Set] == INDEX_NONE)
			{
				SetFacts[Set] = Planning.Registry.AddUntagged();
				if (SetFacts[Set] != INDEX_NONE)
				{
					Planning.ArrivalFacts.Add({ .Fact = SetFacts[Set], .TargetKinds = Set });
				}
				else
				{
					const FString Message = FString::Printf(TEXT("EcoSim: no room for the fact of being at %s, so action %s is never used; an agent's actions and goals can use at most %d facts."), *Kinds, *PlanAction.DebugName.ToString(), FEcoFactRegistry::MaxFacts);
					UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
					ensureMsgf(false, TEXT("%s"), *Message);
				}
			}

			// If the fact did not fit, it is unknown, so the action is unusable instead of being done from afar.
			PlanAction.PreconditionsTrue.Add(SetFacts[Set]);
		});

		ForEachWithSet([&Planning, &IsUsed, &SetFacts](const FEcoAction& Action, FEcoPlanAction& PlanAction, const int32 OwnSet)
		{
			if (!Action.GoesToTarget())
			{
				return;
			}

			// Checked before the effects below are added, so these are the action's own.
			if (!IsUsed[OwnSet] && PlanAction.EffectsTrue.IsEmpty() && PlanAction.EffectsFalse.IsEmpty())
			{
				UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s goes to %s, but no action is done there, so the agent never uses it; give the action to do there the same Target Kinds."), *PlanAction.DebugName.ToString(), *Planning.TargetKinds[OwnSet].ToStringSimple());
			}

			for (int32 Set = 0; Set < SetFacts.Num(); ++Set)
			{
				if (SetFacts[Set] != INDEX_NONE)
				{
					(Set == OwnSet ? PlanAction.EffectsTrue : PlanAction.EffectsFalse).Add(SetFacts[Set]);
				}
			}
		});
	}

	/**
	 * Returns what a plan for Goal could use. It starts from the facts the goal needs, adds every action
	 * that brings one of them about and the facts those actions need, and repeats until there is nothing to add.
	 * Leaves out actions with a Cost of 0 or less, as the planner cannot use them.
	 * Call it once Planning has its target kinds and its actions have all their preconditions and effects.
	 */
	FEcoGoalMeans FindGoalMeans(const FEcoAgentPlanning& Planning, const FEcoPlanGoal& Goal)
	{
		FEcoGoalMeans Means;

		// A fact can be in both, if one action needs it true and another needs it false.
		FEcoWorldState NeededTrue;
		FEcoWorldState NeededFalse;
		const auto AddFacts = [](FEcoWorldState& Needed, const TArray<FEcoFactId>& Facts)
		{
			for (const FEcoFactId Fact : Facts)
			{
				Needed.Set(Fact, true);
			}
		};
		AddFacts(NeededTrue, Goal.RequiredTrue);

		Means.Actions.SetNumZeroed(Planning.Actions.Num());
		bool bAddedAction = true;
		while (bAddedAction)
		{
			bAddedAction = false;
			for (FEcoActionIndex Index = 0; Index < Planning.Actions.Num(); ++Index)
			{
				const FEcoPlanAction& Action = Planning.Actions[Index];
				const bool bHelps = Action.EffectsTrue.ContainsByPredicate([&NeededTrue](const FEcoFactId Fact) { return NeededTrue.Get(Fact); })
					|| Action.EffectsFalse.ContainsByPredicate([&NeededFalse](const FEcoFactId Fact) { return NeededFalse.Get(Fact); });
				if (Means.Actions[Index] || Action.Cost <= 0.f || !bHelps)
				{
					continue;
				}

				Means.Actions[Index] = true;
				bAddedAction = true;
				AddFacts(NeededTrue, Action.PreconditionsTrue);
				AddFacts(NeededFalse, Action.PreconditionsFalse);
				if (Planning.ActionTargetKinds[Index] != INDEX_NONE)
				{
					Means.TargetKinds.AddUnique(Planning.ActionTargetKinds[Index]);
				}
			}
		}

		return Means;
	}

	bool HasNeed(const FEcoAgentDefinitions& Definitions, const FGameplayTag& NeedTag)
	{
		return Definitions.Needs.ContainsByPredicate([&NeedTag](const FEcoNeedDefinition& Need) { return Need.Tag == NeedTag; });
	}

	/** The goal's tag, or its place in the list if it has none. */
	FString GetGoalName(const FEcoAgentDefinitions& Definitions, const int32 Index)
	{
		const FGameplayTag& Tag = Definitions.Goals[Index].Tag;
		return Tag.IsValid() ? Tag.ToString() : FString::Printf(TEXT("%d in the list"), Index);
	}

	/**
	 * Reports each goal that no plan can reach, as no action makes one of its facts true,
	 * and each goal that its need cannot bring back, as nothing makes its facts false once it is met.
	 * Call it once Planning has its starting facts, and its actions all their effects.
	 */
	void ReportGoalsThatCannotWork(const FEcoAgentPlanning& Planning, const FEcoAgentDefinitions& Definitions)
	{
		// What can change while the agent lives. The planner cannot use an action with a Cost of 0 or less.
		FEcoWorldState CanTurnTrue;
		FEcoWorldState CanTurnFalse;
		for (const FEcoPlanAction& Action : Planning.Actions)
		{
			if (Action.Cost > 0.f)
			{
				for (const FEcoFactId Fact : Action.EffectsTrue)
				{
					CanTurnTrue.Set(Fact, true);
				}

				for (const FEcoFactId Fact : Action.EffectsFalse)
				{
					CanTurnFalse.Set(Fact, true);
				}
			}
		}

		for (const FEcoFactId Fact : Planning.NeedSatisfiedFacts)
		{
			CanTurnFalse.Set(Fact, true);
		}

		for (int32 Index = 0; Index < Planning.Goals.Num(); ++Index)
		{
			// A fact that did not fit in the registry is already reported.
			const TArray<FEcoFactId>& Required = Planning.Goals[Index].RequiredTrue;
			if (Required.IsEmpty() || Required.Contains(INDEX_NONE))
			{
				continue;
			}

			const FEcoFactId* const Unreachable = Required.FindByPredicate([&Planning, &CanTurnTrue, &CanTurnFalse](const FEcoFactId Fact)
			{
				const bool bStaysTrue = Planning.Facts.Get(Fact) && !CanTurnFalse.Get(Fact);
				return !CanTurnTrue.Get(Fact) && !bStaysTrue;
			});
			if (Unreachable)
			{
				UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: goal %s requires %s, but no action the agent can use makes it true, so no plan can reach the goal; add the fact to the Effects True of an action, or fix the tag."),
					*GetGoalName(Definitions, Index), *Planning.Registry.GetTag(*Unreachable).ToString());
				continue;
			}

			// A need that the agent does not have is already reported.
			const FGameplayTag& Need = Definitions.Goals[Index].Need;
			const bool bCanComeBack = Required.ContainsByPredicate([&CanTurnFalse](const FEcoFactId Fact) { return CanTurnFalse.Get(Fact); });
			if (HasNeed(Definitions, Need) && !bCanComeBack)
			{
				UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: nothing makes the Required Facts of goal %s false, so once it is met the agent never pursues it again, however high %s is; require the Satisfied Fact of that need, and fill it in if it is empty."),
					*GetGoalName(Definitions, Index), *Need.ToString());
			}
		}
	}
}

void FEcoAgentPlanning::Build(const FEcoAgentDefinitions& Definitions)
{
	*this = FEcoAgentPlanning();

	// The tags already reported because they did not fit, so that each is reported only once.
	FGameplayTagContainer ReportedUnknown;

	Actions.Reserve(Definitions.Actions.Num());
	ActionTargetKinds.Reserve(Definitions.Actions.Num());
	for (int32 Index = 0; Index < Definitions.Actions.Num(); ++Index)
	{
		const TInstancedStruct<FEcoAction>& Slot = Definitions.Actions[Index];

		// Added even for an empty slot, so that the indices match the agent's actions.
		FEcoPlanAction& PlanAction = Actions.AddDefaulted_GetRef();
		int32& ActionTargetKind = ActionTargetKinds.Add_GetRef(INDEX_NONE);
		const FEcoAction* const Action = Slot.GetPtr();
		if (!Action)
		{
			// A mistake in designer data, not in code, so it warns without an ensure.
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %d in the list is empty, so the agent cannot use it; pick an action type or remove the entry."), Index);
			continue;
		}

		PlanAction.DebugName = Action->Label.IsNone() ? Slot.GetScriptStruct()->GetFName() : Action->Label;
		if (Action->Cost <= 0.f)
		{
			// The planner also warns, but only when it searches. This warns when the agent is set up.
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s costs %.2f, so the planner never uses it; an action must cost more than 0."), *PlanAction.DebugName.ToString(), Action->Cost);
		}

		PlanAction.PreconditionsTrue = RegisterFacts(Registry, Action->PreconditionsTrue, ReportedUnknown);
		PlanAction.PreconditionsFalse = RegisterFacts(Registry, Action->PreconditionsFalse, ReportedUnknown);
		PlanAction.EffectsTrue = RegisterFacts(Registry, Action->EffectsTrue, ReportedUnknown);
		PlanAction.EffectsFalse = RegisterFacts(Registry, Action->EffectsFalse, ReportedUnknown);
		PlanAction.Cost = Action->Cost;

		const FGameplayTagContainer NeededBothWays = Action->PreconditionsTrue.FilterExact(Action->PreconditionsFalse);
		if (!NeededBothWays.IsEmpty())
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s needs %s to be both true and false, so the planner never uses it; leave each fact in only one of Preconditions True and Preconditions False."), *PlanAction.DebugName.ToString(), *NeededBothWays.ToStringSimple());
		}

		// AddTag drops repeated and empty tags, as the engine only compares sets correctly if no tag is repeated.
		FGameplayTagContainer Kinds;
		for (const FGameplayTag& Kind : Action->TargetKinds)
		{
			Kinds.AddTag(Kind);
		}

		if (!Kinds.IsEmpty())
		{
			ActionTargetKind = TargetKinds.AddUnique(Kinds);
		}
		else if (Action->NeedsTarget())
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s needs a target but has no Target Kinds, so it never gets one; name the kinds of target it works on."), *PlanAction.DebugName.ToString());
		}

		// The false effects that the exclusive groups add below never include a true effect, so they need no check.
		const FGameplayTagContainer MadeBothWays = Action->EffectsTrue.FilterExact(Action->EffectsFalse);
		if (!MadeBothWays.IsEmpty())
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s makes %s both true and false; true wins, so listing it in Effects False does nothing. Leave it in only one of them."), *PlanAction.DebugName.ToString(), *MadeBothWays.ToStringSimple());
		}
	}

	// Code can set a range below 0, maybe meaning no limit, but it senses nothing, as 0 does.
	if (Definitions.SenseRange < 0.f)
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: Sense Range is %.0f cm, below 0, so the agent senses nothing; there is no unlimited range."), Definitions.SenseRange);
	}

	// The goal chosen in a near tie can score this much less than the best one,
	// so the inertia must make up for it to keep the goal at the next re-score.
	const FEcoGoalSelectionSettings& Selection = Definitions.GoalSelection;
	if (Selection.NearTieMargin > 0.f && Selection.CurrentGoalInertia * (1.f - Selection.NearTieMargin) <= 1.f)
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: Near Tie Margin is %g, too wide for a Current Goal Inertia of %g, so the agent can leave the goal it chose in a near tie at the next re-score; lower the margin or raise the inertia. A margin of 0 turns near ties off."),
			Selection.NearTieMargin, Selection.CurrentGoalInertia);
	}

	Goals.Reserve(Definitions.Goals.Num());
	for (int32 Index = 0; Index < Definitions.Goals.Num(); ++Index)
	{
		const FEcoGoalDefinition& Goal = Definitions.Goals[Index];

		const FString Name = GetGoalName(Definitions, Index);
		const bool bHasNeed = !Goal.Need.IsValid() || HasNeed(Definitions, Goal.Need);
		if (!bHasNeed)
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: goal %s is driven by %s, a need the agent does not have, so it is never urgent; fix the Need tag to match one of the agent's needs, or add the need. Clearing Need makes it a fallback goal, scored by its weight alone."), *Name, *Goal.Need.ToString());
		}

		// The editor clamps both, so only code can set these.
		if (Goal.TargetInertia < 1.f)
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: goal %s has a Target Inertia of %g, below 1, so the agent can leave a target for a worse one; set it to 1 or more."), *Name, Goal.TargetInertia);
		}

		if (Goal.CheaperPlanMargin <= 0.f)
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: goal %s has a Cheaper Plan Margin of %g, which does not grow with each change, so the agent can keep turning between two ways; set it above 0."), *Name, Goal.CheaperPlanMargin);
		}

		Goals.Add({ RegisterFacts(Registry, Goal.RequiredFacts, ReportedUnknown) });
	}

	// Groups come after every fact is registered, as the registry leaves out members it does not know yet.
	for (const FGameplayTag& Parent : Definitions.ExclusiveFactGroups)
	{
		// Only registered if an action or goal uses it.
		if (Registry.Find(Parent) != INDEX_NONE)
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: an action or goal uses %s as a fact, but it names an exclusive fact group; it does not change with the facts under it, so use one of those instead."), *Parent.ToString());
		}

		TArray<FEcoFactId> Members;
		for (FEcoFactId Id = 0; Id < Registry.Num(); ++Id)
		{
			// The parent only names the group, so it is not a member, even if it is used as a fact.
			const FGameplayTag Fact = Registry.GetTag(Id);
			if (Fact != Parent && Fact.MatchesTag(Parent))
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

	AddAtTargetFacts(*this, Definitions);

	// After the groups and the arrival facts, which also change the effects of the actions.
	GoalMeans.Reserve(Goals.Num());
	for (const FEcoPlanGoal& Goal : Goals)
	{
		GoalMeans.Add(FindGoalMeans(*this, Goal));
	}

	// Looked up once here, as the thresholds are checked every frame.
	NeedSatisfiedFacts.Reserve(Definitions.Needs.Num());
	for (const FEcoNeedDefinition& Need : Definitions.Needs)
	{
		NeedSatisfiedFacts.Add(Registry.Find(Need.SatisfiedFact));
	}

	Facts = MakeStartingFacts(Registry, Definitions, NeedSatisfiedFacts);
	ReportGoalsThatCannotWork(*this, Definitions);
}
