// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentPlanning.h"

#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoSimLog.h"

namespace
{
	/**
	 * Registers each tag as a fact and returns their ids. A tag that no longer fits in the registry is kept
	 * as INDEX_NONE, an unknown fact: the planner can never make it true, so an action or goal needing it is unusable,
	 * where dropping it would make that action or goal easier. It is reported unless Reported already holds it,
	 * then added to Reported, so a tag named in several lists is reported once per build.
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
				const FString Message = FString::Printf(TEXT("EcoSim: fact %s kept as an unknown fact; a creature's actions and goals can use at most %d facts."), *Tag.ToString(), FEcoFactRegistry::MaxFacts);
				UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
				ensureMsgf(false, TEXT("%s"), *Message);
			}

			Ids.Add(Id);
		}

		return Ids;
	}

	/**
	 * Sets what an agent believes when it is added: its starting facts, and each need's satisfied fact (from
	 * NeedSatisfiedFacts, one per need) while the need starts below its threshold. Tags the registry does not know are
	 * ignored. Reports two true facts in one exclusive group.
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
	 * Gives every set of target kinds that some action is done at a fact, true while the agent is at the target chosen
	 * for that set. The actions done there need it; one that goes there makes it true, and the facts of the other sets
	 * false. Reports an action done at a target that no action goes to, and a fact that no longer fits.
	 * Planning must have its actions and target kinds, and every tag registered: the tags get their place first.
	 */
	void AddAtTargetFacts(FEcoAgentPlanning& Planning, const FEcoAgentDefinitions& Definitions)
	{
		// Per set: whether an action goes there, and its fact, INDEX_NONE while no action needs one.
		TArray<bool> IsGoneTo;
		IsGoneTo.SetNumZeroed(Planning.TargetKinds.Num());
		TArray<FEcoFactId> SetFacts;
		SetFacts.Init(INDEX_NONE, Planning.TargetKinds.Num());

		// Calls Function with every action that has target kinds and their set. An empty slot has none.
		const auto ForEachWithSet = [&](const TFunctionRef<void(const FEcoAction&, FEcoPlanAction&, int32)> Function)
		{
			for (FEcoActionIndex Index = 0; Index < Planning.Actions.Num(); ++Index)
			{
				if (Planning.ActionTargetKinds[Index] != INDEX_NONE)
				{
					Function(Definitions.Actions[Index].Get(), Planning.Actions[Index], Planning.ActionTargetKinds[Index]);
				}
			}
		};

		ForEachWithSet([&](const FEcoAction& Action, FEcoPlanAction&, const int32 Set) { IsGoneTo[Set] |= Action.GoesToTarget(); });

		ForEachWithSet([&](const FEcoAction& Action, FEcoPlanAction& PlanAction, const int32 Set)
		{
			if (Action.GoesToTarget() || Action.WorksFromAfar())
			{
				return;
			}

			const FString Kinds = Planning.TargetKinds[Set].ToStringSimple();
			if (!IsGoneTo[Set])
			{
				UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s is done at its target, but no action goes to %s, so the creature can use it only where it already stands; add a Move To Target with the same Target Kinds."), *PlanAction.DebugName.ToString(), *Kinds);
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
					const FString Message = FString::Printf(TEXT("EcoSim: no room for the fact of being at %s, so action %s is never used; a creature's actions and goals can use at most %d facts."), *Kinds, *PlanAction.DebugName.ToString(), FEcoFactRegistry::MaxFacts);
					UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
					ensureMsgf(false, TEXT("%s"), *Message);
				}
			}

			// Unknown when it did not fit, as in RegisterFacts: the action is then unusable instead of done from afar.
			PlanAction.PreconditionsTrue.Add(SetFacts[Set]);
		});

		ForEachWithSet([&](const FEcoAction& Action, FEcoPlanAction& PlanAction, const int32 OwnSet)
		{
			if (!Action.GoesToTarget())
			{
				return;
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
	 * Follows Goal back through every action that can bring about something it needs, then what those actions need,
	 * until no action is added. An action the planner cannot use, with a Cost of 0 or less, is left out.
	 * Planning must have its actions with all their effects, its target kinds and its arrival facts.
	 */
	FEcoGoalMeans FindGoalMeans(const FEcoAgentPlanning& Planning, const FEcoPlanGoal& Goal)
	{
		FEcoGoalMeans Means;

		// A fact can be in both: one action needs it true and another needs it false.
		FEcoWorldState NeededTrue;
		FEcoWorldState NeededFalse;
		const auto AddFacts = [&Means](FEcoWorldState& Needed, const TArray<FEcoFactId>& Facts)
		{
			for (const FEcoFactId Fact : Facts)
			{
				Needed.Set(Fact, true);
				Means.Facts.Set(Fact, true);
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

		// Whether the agent stands at a target is known only once that target is chosen, even if no action of the goal
		// goes there: one may need the agent not to be there.
		for (const FEcoArrivalFact& Arrival : Planning.ArrivalFacts)
		{
			if (Means.Facts.Get(Arrival.Fact))
			{
				Means.TargetKinds.AddUnique(Arrival.TargetKinds);
			}
		}

		return Means;
	}
}

void FEcoAgentPlanning::Build(const FEcoAgentDefinitions& Definitions)
{
	*this = FEcoAgentPlanning();

	// Facts past the limit already reported during this build, so one named in several lists is reported once.
	FGameplayTagContainer ReportedUnknown;

	Actions.Reserve(Definitions.Actions.Num());
	ActionTargetKinds.Reserve(Definitions.Actions.Num());
	for (int32 Index = 0; Index < Definitions.Actions.Num(); ++Index)
	{
		const TInstancedStruct<FEcoAction>& Slot = Definitions.Actions[Index];

		// Added before the check, so an empty slot keeps its place and planner indices match the agent's actions.
		FEcoPlanAction& PlanAction = Actions.AddDefaulted_GetRef();
		int32& ActionTargetKind = ActionTargetKinds.Add_GetRef(INDEX_NONE);
		const FEcoAction* const Action = Slot.GetPtr();
		if (!Action)
		{
			// Designer data rather than a code error, so a warning without an ensure.
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %d in the list is empty, so the creature cannot use it; pick an action type or remove the entry."), Index);
			continue;
		}

		PlanAction.DebugName = Action->Label.IsNone() ? Slot.GetScriptStruct()->GetFName() : Action->Label;
		if (Action->Cost <= 0.f)
		{
			// The planner also warns at every search it skips the action in;
			// this one gives the cost, when the agent is set up.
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

		// Copied through AddTag, which drops repeated and empty tags:
		// the engine's set equality holds both ways only for sets without repeats.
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

		const FGameplayTag ArrivalTag = Action->GetArrivalFact();
		if (ArrivalTag.IsValid())
		{
			const FEcoFactId Fact = RegisterFacts(Registry, FGameplayTagContainer(ArrivalTag), ReportedUnknown)[0];
			PlanAction.EffectsTrue.AddUnique(Fact);

			// An action type that needs a target was already warned about its missing kinds above.
			if (Kinds.IsEmpty() && !Action->NeedsTarget())
			{
				UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s has the arrival fact %s but no Target Kinds, so once the action makes the fact true, nothing makes it false when the creature leaves; name the kinds of target it works on."), *PlanAction.DebugName.ToString(), *ArrivalTag.ToString());
			}

			// Without target kinds there is no selection to follow, and an unknown fact can never be set.
			if (ActionTargetKind != INDEX_NONE && Fact != INDEX_NONE)
			{
				const FEcoArrivalFact* const Known = ArrivalFacts.FindByPredicate([Fact](const FEcoArrivalFact& Arrival) { return Arrival.Fact == Fact; });
				if (!Known)
				{
					ArrivalFacts.Add({ .Fact = Fact, .TargetKinds = ActionTargetKind });
				}
				else if (Known->TargetKinds != ActionTargetKind)
				{
					UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s gives other Target Kinds the arrival fact %s, which already follows %s; it keeps following only those. Give each different set of Target Kinds a fact of its own."), *PlanAction.DebugName.ToString(), *ArrivalTag.ToString(), *TargetKinds[Known->TargetKinds].ToStringSimple());
				}
			}
		}

		// The arrival fact is a true effect too. The false effects the exclusive groups add below need no check:
		// they never include a true effect.
		FGameplayTagContainer MadeTrue = Action->EffectsTrue;
		MadeTrue.AddTag(ArrivalTag);
		const FGameplayTagContainer MadeBothWays = MadeTrue.FilterExact(Action->EffectsFalse);
		if (!MadeBothWays.IsEmpty())
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s makes %s both true and false; true wins, so listing it in Effects False does nothing. Remove it from there, or from what makes it true."), *PlanAction.DebugName.ToString(), *MadeBothWays.ToStringSimple());
		}
	}

	// A range below 0 senses nothing, as 0 does; set from C++, it may have been meant as no limit.
	if (Definitions.SenseRange < 0.f)
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: Sense Range is %.0f cm, below 0, so the creature senses nothing; there is no unlimited range."), Definitions.SenseRange);
	}

	Goals.Reserve(Definitions.Goals.Num());
	for (int32 Index = 0; Index < Definitions.Goals.Num(); ++Index)
	{
		const FEcoGoalDefinition& Goal = Definitions.Goals[Index];

		// A goal with no tag is named by its place in the list, as an empty action entry is.
		const FString Name = Goal.Tag.IsValid() ? Goal.Tag.ToString() : FString::Printf(TEXT("%d in the list"), Index);
		const bool bHasNeed = !Goal.Need.IsValid() || Definitions.Needs.ContainsByPredicate([&Goal](const FEcoNeedDefinition& Need) { return Need.Tag == Goal.Need; });
		if (!bHasNeed)
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: goal %s is driven by %s, a need the creature does not have, so it is never urgent; fix the Need tag to match one of the creature's needs, or add the need. Clearing Need makes it a fallback goal, scored by its weight alone."), *Name, *Goal.Need.ToString());
		}

		// The details panel clamps both, so only code can set these.
		if (Goal.TargetInertia < 1.f)
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: goal %s has a Target Inertia of %g, below 1, so the creature can leave a target for a worse one; set it to 1 or more."), *Name, Goal.TargetInertia);
		}

		if (Goal.CheaperPlanMargin <= 0.f)
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: goal %s has a Cheaper Plan Margin of %g, which does not grow with each change, so the creature can keep turning between two ways; set it above 0."), *Name, Goal.CheaperPlanMargin);
		}

		Goals.Add({ RegisterFacts(Registry, Goal.RequiredFacts, ReportedUnknown) });
	}

	// Groups only after every fact is registered: the registry leaves out members it does not know yet.
	for (const FGameplayTag& Parent : Definitions.ExclusiveFactGroups)
	{
		// Registered only when an action or goal uses it.
		if (Registry.Find(Parent) != INDEX_NONE)
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: an action or goal uses %s as a fact, but it names an exclusive fact group; it does not change with the facts under it, so use one of those instead."), *Parent.ToString());
		}

		TArray<FEcoFactId> Members;
		for (FEcoFactId Id = 0; Id < Registry.Num(); ++Id)
		{
			// The parent only names the group, so it is no member, even when used as a fact.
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

	// After the groups and the facts above, which also change what an action makes false.
	GoalMeans.Reserve(Goals.Num());
	for (const FEcoPlanGoal& Goal : Goals)
	{
		GoalMeans.Add(FindGoalMeans(*this, Goal));
	}

	// Looked up once here so the per-frame threshold check never searches the registry.
	NeedSatisfiedFacts.Reserve(Definitions.Needs.Num());
	for (const FEcoNeedDefinition& Need : Definitions.Needs)
	{
		const FEcoFactId Fact = NeedSatisfiedFacts.Add_GetRef(Registry.Find(Need.SatisfiedFact));
		if (ArrivalFacts.ContainsByPredicate([Fact](const FEcoArrivalFact& Arrival) { return Arrival.Fact == Fact; }))
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: need %s has the Satisfied Fact %s, which is also an action's arrival fact, so the need and the creature's position keep overwriting it; give each a fact of its own."), *Need.Tag.ToString(), *Need.SatisfiedFact.ToString());
		}
	}

	Facts = MakeStartingFacts(Registry, Definitions, NeedSatisfiedFacts);
}
