// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentDebug.h"
#include "EcoAgentState.h"
#include "EcoAgentUpdate.h"
#include "GameFramework/Actor.h"
#include "Locomotion/EcoLocomotion.h"
#include "Math/UnrealMathUtility.h"
#include "Serialization/Archive.h"
#include "Targets/EcoTargetList.h"

#if WITH_ECOSIM_DEBUG

namespace
{
	/** Returns the goal's tag name, or its place in the list if it has no tag. */
	FString GetGoalName(const FEcoAgentState& State, const int32 Goal)
	{
		const FEcoGoalDefinition* const Definition = State.Definitions.Goals.IsValidIndex(Goal) ? &State.Definitions.Goals[Goal] : nullptr;
		return Definition && Definition->Tag.IsValid() ? Definition->Tag.ToString() : FString::Printf(TEXT("(goal %d, no tag)"), Goal);
	}

	/** Returns the action's name as the planner knows it, or its place in the list if there is no such action. */
	FString GetActionName(const FEcoAgentState& State, const FEcoActionIndex Action)
	{
		return State.Planning.Actions.IsValidIndex(Action) ? State.Planning.Actions[Action].DebugName.ToString() : FString::Printf(TEXT("(missing action %d)"), Action);
	}

	/** Describes an action and what it cost when the running plan was made. */
	FEcoActionCostDebugLine DescribeActionCost(const FEcoAgentState& State, const FEcoActionIndex Action)
	{
		const TArray<float>& ActionCosts = State.RunningPlan.ActionCosts;
		if (!ActionCosts.IsValidIndex(Action))
		{
			return { GetActionName(State, Action), TEXT("(missing cost)") };
		}

		const float Cost = ActionCosts[Action];
		const float OwnCost = State.Planning.Actions.IsValidIndex(Action) ? State.Planning.Actions[Action].Cost : 0.f;

		// The parts are only shown if the action added something, so the other lines stay short.
		const FString Parts = Cost != OwnCost ? FString::Printf(TEXT(" (%.2f + %.2f)"), OwnCost, Cost - OwnCost) : FString();
		return { GetActionName(State, Action), FString::Printf(TEXT("%.2f"), Cost) + Parts };
	}

	/** Returns what the whole running plan cost when it was made, finished actions included. */
	float GetPlanCost(const FEcoRunningPlan& Plan)
	{
		float Cost = 0.f;
		for (const FEcoActionIndex Action : Plan.Cursor.GetActions())
		{
			Cost += Plan.ActionCosts.IsValidIndex(Action) ? Plan.ActionCosts[Action] : 0.f;
		}

		return Cost;
	}

	/** Returns the names of the actions in order, separated by commas. */
	FString DescribeSteps(const FEcoAgentState& State, const FEcoPlanActionIndices& Actions)
	{
		return FString::JoinBy(Actions, TEXT(", "), [&State](const FEcoActionIndex Action) { return GetActionName(State, Action); });
	}

	/** Describes what the plan of a goal that lost a near tie cost, and why it lost. */
	FString DescribeTieLoss(const FEcoTiedGoal& Tied)
	{
		const TCHAR* const Why = Tied.Loss == EEcoTieLoss::CostsMore ? TEXT("which is more")
			: Tied.Loss == EEcoTieLoss::RanksLower ? TEXT("the same, and it ranks lower")
			: Tied.Loss == EEcoTieLoss::UsesFailedAction ? TEXT("but it uses an action that failed recently") : TEXT("but it uses a target that failed recently");
		return FString::Printf(TEXT("%.2f, %s"), Tied.Cost, Why);
	}

	/** Describes how what is left of the running plan compared with other ways to its goal. */
	FString DescribeComparison(const FEcoPlanComparison& Comparison)
	{
		const FString CostLeft = FString::Printf(TEXT("cost left %.2f; "), Comparison.CostLeft);
		switch (Comparison.Outcome)
		{
		case EEcoPlanComparisonOutcome::MustFinishAction:
			return TEXT("other ways not compared: the running action must finish first");
		case EEcoPlanComparisonOutcome::NoOtherWay:
			return CostLeft + (Comparison.SearchStatus == EEcoPlanSearchStatus::NodeLimit ? TEXT("the search for another way hit its node limit")
				: Comparison.SearchStatus == EEcoPlanSearchStatus::DepthLimit ? TEXT("no other way short enough") : TEXT("no other way"));
		case EEcoPlanComparisonOutcome::StillCheapest:
			return CostLeft + TEXT("still the cheapest way");
		case EEcoPlanComparisonOutcome::NotClearlyCheaper:
			return CostLeft + FString::Printf(TEXT("another way costs %.2f, not cheaper by more than %.3g"), Comparison.OtherCost, Comparison.Margin);
		case EEcoPlanComparisonOutcome::NotStarted:
		case EEcoPlanComparisonOutcome::ChangedForCheaper:
		case EEcoPlanComparisonOutcome::ChangedForFailedTarget:
		case EEcoPlanComparisonOutcome::ChangedForFailedAction:
			break;
		}

		// The comparison is of an old plan, not of the running one.
		return TEXT("other ways not compared yet");
	}

	/** Describes how planning went for the goal at the last re-score; empty if planning did not get to it. */
	FString DescribePlanning(const FEcoGoalScore& Score, const FEcoRunningPlan& Plan, const EEcoPlanComparisonOutcome Comparison)
	{
		const bool bNothingChanged = Score.Skip == EEcoGoalSkip::NothingChanged;
		if (Score.PlanStatus == EEcoPlanSearchStatus::Found)
		{
			const FEcoTiedGoal* const Tied = Plan.TiedGoals.FindByPredicate([&Score](const FEcoTiedGoal& Goal) { return Goal.Goal == Score.Goal; });
			if (Tied)
			{
				return TEXT("tied; its plan costs ") + DescribeTieLoss(*Tied);
			}

			if (Plan.TiedGoals.IsEmpty())
			{
				return TEXT("plan found");
			}

			// A plan that lost because of what it uses can cost less than this one.
			const bool bBeatFailed = Plan.TiedGoals.ContainsByPredicate([](const FEcoTiedGoal& Goal) { return Goal.Loss == EEcoTieLoss::UsesFailedAction || Goal.Loss == EEcoTieLoss::UsesFailedTarget; });
			return FString::Printf(TEXT("tied; its plan costs %.2f, %s"), GetPlanCost(Plan), bBeatFailed ? TEXT("another lost for something that failed recently") : TEXT("none costs less"));
		}

		if (Score.PlanStatus == EEcoPlanSearchStatus::NoPlan)
		{
			return bNothingChanged ? TEXT("no plan; nothing changed, not searched again") : TEXT("no plan");
		}

		if (Score.PlanStatus == EEcoPlanSearchStatus::NodeLimit)
		{
			return bNothingChanged ? TEXT("search hit its node limit; nothing changed, not searched again") : TEXT("search hit its node limit");
		}

		if (Score.PlanStatus == EEcoPlanSearchStatus::DepthLimit)
		{
			return bNothingChanged ? TEXT("no plan short enough; nothing changed, not searched again") : TEXT("no plan short enough");
		}

		if (Score.Skip == EEcoGoalSkip::WaitingToRetry)
		{
			return TEXT("failed; waits one re-score before retrying");
		}

		if (Score.Skip == EEcoGoalSkip::HeldBackWhileBusy)
		{
			return TEXT("failed recently; may not take over from a plan that runs or just failed");
		}

		const bool bIsRunningPlansGoal = Score.Goal == Plan.Goal && Plan.Cursor.GetProgress() == EEcoPlanProgress::Running;
		if (!bIsRunningPlansGoal)
		{
			return TEXT("");
		}

		// The re-score kept the plan, but the comparison after it may have changed it.
		if (Comparison == EEcoPlanComparisonOutcome::ChangedForCheaper)
		{
			return TEXT("changed to a cheaper plan");
		}

		if (Comparison == EEcoPlanComparisonOutcome::ChangedForFailedAction)
		{
			return TEXT("changed to a plan without the failed action");
		}

		return Comparison == EEcoPlanComparisonOutcome::ChangedForFailedTarget ? TEXT("changed to a plan without the failed target") : TEXT("following its plan");
	}

	/** Describes why an agent has no running plan. */
	FString DescribeNoPlan(const FEcoAgentState& State)
	{
		if (State.Definitions.Goals.IsEmpty())
		{
			return TEXT("the creature has no goals");
		}

		// Every re-score ranks every goal, so an empty ranking means that the first one has not come yet.
		const TArray<FEcoGoalScore>& Ranked = State.LastEvaluation.Ranked;
		if (Ranked.IsEmpty())
		{
			return TEXT("goals not scored yet");
		}

		// Stopping a plan makes a re-score due at that time. If it is still due then, it has not come yet.
		const FEcoStoppedPlan& Stopped = State.GoalMemory.LastStoppedPlan;
		if (Stopped.Goal != INDEX_NONE && State.NextEvaluationTime <= Stopped.Time)
		{
			return TEXT("its plan was stopped; it chooses again at the next update");
		}

		// A goal with no Required Facts gets an empty plan, so the agent does nothing.
		const FEcoRunningPlan& Plan = State.RunningPlan;
		if (Plan.Goal != INDEX_NONE && Plan.Cursor.GetActions().IsEmpty())
		{
			return FString::Printf(TEXT("%s needs no action; it chooses again at the next re-score"), *GetGoalName(State, Plan.Goal));
		}

		const bool bAnyGoalScores = Ranked.ContainsByPredicate([](const FEcoGoalScore& Score) { return Score.Score > 0.f; });
		return bAnyGoalScores ? TEXT("no goal above 0 has a plan") : TEXT("no goal scores above 0");
	}

	/** Describes why a plan was stopped: the action whose target is gone, or the fact that an action needs. */
	FString DescribeStop(const FEcoAgentState& State, const FEcoStoppedPlan& Stopped)
	{
		if (!Stopped.UnmetFact.IsSet())
		{
			return FString::Printf(TEXT("the target of %s no longer exists"), *GetActionName(State, Stopped.LostTargetAction));
		}

		const FEcoUnmetFact& Unmet = *Stopped.UnmetFact;
		return FString::Printf(TEXT("%s needs %s to be %s"), *GetActionName(State, Unmet.Action), *State.Planning.Registry.GetTag(Unmet.Fact).ToString(), Unmet.bNeededValue ? TEXT("true") : TEXT("false"));
	}

	/**
	 * Returns the name of the target's actor, "(no actor)" or "(removed)". If the actor is 1 cm
	 * or more from where the target is stored, adds that distance, as agents go to the stored location.
	 */
	FString DescribeTarget(const FEcoTargetList& Targets, const FEcoTargetHandle& Handle)
	{
		const FEcoTarget* const Target = Targets.Find(Handle);
		if (!Target)
		{
			return TEXT("(removed)");
		}

		const AActor* const Actor = Target->Actor.Get();
		if (!Actor)
		{
			return TEXT("(no actor)");
		}

		// A distance below 1 cm would show as 0.00 m.
		const double Drift = FVector::Dist(Actor->GetActorLocation(), Target->Location);
		return Drift >= 1.0 ? FString::Printf(TEXT("%s (actor %.2f m from its stored location)"), *Actor->GetActorNameOrLabel(), Drift / 100.0) : Actor->GetActorNameOrLabel();
	}

	/** Describes why the last re-score looked for no target for the set, from the best goal that can use it. */
	FString DescribeNotLookedFor(const FEcoAgentState& State, const int32 Set)
	{
		const FEcoGoalScore* const Best = State.LastEvaluation.Ranked.FindByPredicate([&State, Set](const FEcoGoalScore& Score)
		{
			return State.Planning.GoalMeans.IsValidIndex(Score.Goal) && State.Planning.GoalMeans[Score.Goal].TargetKinds.Contains(Set);
		});
		if (!Best)
		{
			return TEXT("not looked for: no goal can use it");
		}

		const FString GoalName = GetGoalName(State, Best->Goal);
		if (Best->bIsMet)
		{
			return FString::Printf(TEXT("not looked for: %s is met"), *GoalName);
		}

		if (Best->Score <= 0.f)
		{
			return FString::Printf(TEXT("not looked for: %s scores 0"), *GoalName);
		}

		if (Best->Skip == EEcoGoalSkip::WaitingToRetry)
		{
			return FString::Printf(TEXT("not looked for: %s failed and waits to retry"), *GoalName);
		}

		return Best->Skip == EEcoGoalSkip::HeldBackWhileBusy
			? FString::Printf(TEXT("not looked for: %s failed recently and may not take over from a plan that runs or just failed"), *GoalName)
			: FString::Printf(TEXT("not looked for: a goal ranked above %s had a plan"), *GoalName);
	}

	/**
	 * Describes the selection for a set: the target chosen, its priority and the nearest one skipped
	 * as out of reach, or why none was chosen, with the numbers behind it.
	 */
	FString DescribeSelection(const FEcoAgentState& State, const int32 Set, const FEcoTargetList& Targets)
	{
		const FEcoTargetSelection& Selection = State.TargetSelections[Set];
		const FString Reason = Selection.FailureReason.ToString();
		switch (Selection.Outcome)
		{
		case EEcoTargetSelectionOutcome::NotLookedFor:
			return DescribeNotLookedFor(State, Set);
		case EEcoTargetSelectionOutcome::Chosen:
		{
			// Targets are tested best first, so any that was out of reach ranked above the one chosen.
			const FString PassedOver = Selection.NearestUnreachableHandle.IsSet()
				? FString::Printf(TEXT("; out of reach: %s, %s"), *DescribeTarget(Targets, Selection.NearestUnreachableHandle), *Selection.NearestUnreachableReason.ToString())
				: FString();
			return FString::Printf(TEXT("%s, %.1f m, priority %.3g%s%s"), *DescribeTarget(Targets, Selection.TargetHandle), Selection.Distance / 100.0, Selection.Priority,
				Selection.bFailedRecently ? TEXT(", failed recently") : TEXT(""), *PassedOver);
		}
		case EEcoTargetSelectionOutcome::NoneInRange:
			return FString::Printf(TEXT("%s, nearest %s, %.1f m"), *Reason, *DescribeTarget(Targets, Selection.NearestOutOfRangeHandle), Selection.NearestOutOfRange / 100.0);
		case EEcoTargetSelectionOutcome::NoneReachable:
			return FString::Printf(TEXT("%s, nearest %s: %s, %d tested"), *Reason, *DescribeTarget(Targets, Selection.NearestUnreachableHandle), *Selection.NearestUnreachableReason.ToString(), Selection.ReachTests);
		case EEcoTargetSelectionOutcome::CannotTell:
			return FString::Printf(TEXT("CannotTell, %s"), *Reason);
		case EEcoTargetSelectionOutcome::NoLocomotion:
		case EEcoTargetSelectionOutcome::NoLocation:
		case EEcoTargetSelectionOutcome::NoneOfKind:
			break;
		}

		return Reason;
	}

	/** Describes why a running plan changed one of its targets. */
	FString DescribeSwitchReason(const FEcoTargetSwitch& Switch)
	{
		switch (Switch.Reason)
		{
		case EEcoTargetSwitchReason::Better:
			return FString::Printf(TEXT("more than %.3g times as good"), Switch.Inertia);
		case EEcoTargetSwitchReason::OldFailedRecently:
			return TEXT("the old one failed recently");
		case EEcoTargetSwitchReason::OldOutOfReach:
			return TEXT("the old one is out of reach");
		case EEcoTargetSwitchReason::NotStarted:
			break;
		}

		return TEXT("not on its way yet");
	}
}

FEcoAgentDebugInfo EcoDebug::DescribeAgent(const FEcoAgentState& State, const double Now, const FEcoTargetList& Targets)
{
	FEcoAgentDebugInfo Info;

	Info.Needs.Reserve(State.Definitions.Needs.Num());
	for (const FEcoNeedDefinition& Definition : State.Definitions.Needs)
	{
		const FEcoNeedState* const Need = State.FindNeed(Definition.Tag);
		const float Value = Need ? Need->GetValue(Now) : 0.f;
		Info.Needs.Add({ Definition.Tag.ToString(), Value, Definition.GetUrgency(Value) });
	}

	Info.Goals.Reserve(State.LastEvaluation.Ranked.Num());
	for (const FEcoGoalScore& Score : State.LastEvaluation.Ranked)
	{
		FEcoGoalDebugLine& Line = Info.Goals.AddDefaulted_GetRef();
		const FEcoGoalDefinition* const Goal = State.Definitions.Goals.IsValidIndex(Score.Goal) ? &State.Definitions.Goals[Score.Goal] : nullptr;
		Line.Name = GetGoalName(State, Score.Goal);
		Line.NeedName = Goal && Goal->Need.IsValid() ? Goal->Need.ToString() : FString(TEXT("(fallback)"));
		Line.Urgency = Score.Urgency;
		Line.Weight = Score.Weight;
		Line.Inertia = Score.Inertia;
		Line.Discouragement = Score.Discouragement;
		Line.Score = Score.Score;
		Line.bIsUrgencyHeld = Score.bIsUrgencyHeld;
		Line.bIsCurrent = Score.Goal == State.GoalMemory.CurrentGoal;
		Line.bIsMet = Score.bIsMet;
		Line.Planning = DescribePlanning(Score, State.RunningPlan, State.LastPlanComparison.Outcome);
	}

	Info.SecondsToNextEvaluation = FMath::Max(State.NextEvaluationTime - Now, 0.0);

	const FEcoRunningPlan& Plan = State.RunningPlan;
	if (Plan.Cursor.GetProgress() == EEcoPlanProgress::Running)
	{
		Info.PlanGoal = GetGoalName(State, Plan.Goal);
		const TConstArrayView<FEcoActionIndex> Actions = Plan.Cursor.GetActions();
		for (const FEcoActionIndex Action : Actions)
		{
			Info.PlanSteps.Add(DescribeActionCost(State, Action));
		}

		Info.PlanCost = GetPlanCost(Plan);
		Info.TiedGoals = FString::JoinBy(Plan.TiedGoals, TEXT("; "), [&State](const FEcoTiedGoal& Tied)
		{
			return GetGoalName(State, Tied.Goal) + TEXT(", cost ") + DescribeTieLoss(Tied);
		});
		Info.CurrentStep = Plan.Cursor.GetStep();
		Info.PlanComparison = DescribeComparison(State.LastPlanComparison);
		if (State.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::NotClearlyCheaper)
		{
			Info.OtherPlan = DescribeSteps(State, State.LastPlanComparison.OtherSteps);
		}

		// The search only asked the actions that the plan's goal can use, so it says nothing about the others.
		const TConstArrayView<bool> GoalActions = State.Planning.GoalMeans.IsValidIndex(Plan.Goal) ? State.Planning.GoalMeans[Plan.Goal].Actions : TConstArrayView<bool>();
		for (FEcoActionIndex Action = 0; Action < GoalActions.Num(); ++Action)
		{
			if (!GoalActions[Action] || Actions.Contains(Action))
			{
				continue;
			}

			const bool bIsLeftOut = Plan.LeftOutActions.IsValidIndex(Action) && Plan.LeftOutActions[Action];
			const bool bTargetFailed = Plan.FailedTargetActions.IsValidIndex(Action) && Plan.FailedTargetActions[Action];
			const bool bFailed = Plan.LeftOutForFailing.IsValidIndex(Action) && Plan.LeftOutForFailing[Action];
			const TCHAR* const Why = bTargetFailed ? TEXT("target failed recently") : bFailed ? TEXT("failed recently") : TEXT("no target");
			Info.OtherActions.Add(bIsLeftOut ? FEcoActionCostDebugLine{ GetActionName(State, Action), Why } : DescribeActionCost(State, Action));
		}
	}
	else
	{
		Info.NoPlanReason = DescribeNoPlan(State);
	}

	Info.SenseRange = State.Definitions.SenseRange;
	Info.bRetryingSelection = EcoAgentUpdate::IsRetryingSelection(State);
	const TArray<FGameplayTagContainer>& Sets = State.Planning.TargetKinds;
	const bool bPlanRunning = Plan.Cursor.GetProgress() == EEcoPlanProgress::Running;
	Info.Targets.Reserve(Sets.Num());
	for (int32 Set = 0; Set < Sets.Num(); ++Set)
	{
		FEcoTargetDebugLine& Line = Info.Targets.AddDefaulted_GetRef();
		Line.Kinds = Sets[Set].ToStringSimple();
		const FEcoTargetSelection* const Selection = State.TargetSelections.IsValidIndex(Set) ? &State.TargetSelections[Set] : nullptr;
		Line.bLookedFor = Selection && Selection->Outcome != EEcoTargetSelectionOutcome::NotLookedFor;
		Line.bChosen = Selection && Selection->Outcome == EEcoTargetSelectionOutcome::Chosen;
		Line.Selection = Selection ? DescribeSelection(State, Set, Targets) : FString(TEXT("not selected yet"));

		// Read from the fact, not from the selection, as a walk that succeeds makes it true before the next selection.
		Line.bIsAtTarget = State.Planning.ArrivalFacts.ContainsByPredicate([&State, Set](const FEcoArrivalFact& Arrival)
		{
			return Arrival.TargetKinds == Set && State.Planning.Facts.Get(Arrival.Fact);
		});

		// Actions use the target that the running plan holds.
		// A later selection does not always change it, so it is shown if it is another one.
		const FEcoTargetHandle HeldTargetHandle = bPlanRunning && Plan.TargetHandles.IsValidIndex(Set) ? Plan.TargetHandles[Set] : FEcoTargetHandle();
		Line.bPlanHoldsSelection = HeldTargetHandle.IsSet() && Line.bChosen && HeldTargetHandle == Selection->TargetHandle;
		if (HeldTargetHandle.IsSet() && !Line.bPlanHoldsSelection)
		{
			Line.PlanTarget = DescribeTarget(Targets, HeldTargetHandle);
		}

		const FEcoTargetSwitch Switch = State.LastTargetSwitches.IsValidIndex(Set) ? State.LastTargetSwitches[Set] : FEcoTargetSwitch();
		if (Switch.OldTargetHandle.IsSet())
		{
			Line.SwitchedFrom = FString::Printf(TEXT("%s (priority %.3g)"), *DescribeTarget(Targets, Switch.OldTargetHandle), Switch.OldPriority);
			Line.SwitchedTo = FString::Printf(TEXT("%s (priority %.3g)"), *DescribeTarget(Targets, Switch.NewTargetHandle), Switch.NewPriority);
			Line.SwitchReason = DescribeSwitchReason(Switch);
			Line.SecondsSinceSwitch = FMath::Max(Now - Switch.Time, 0.0);
		}
	}

	Info.FailureMemorySeconds = State.Definitions.FailureMemorySeconds;
	Info.FailedTargets.Reserve(State.FailedTargets.Num());
	for (const FEcoFailedTarget& Failed : State.FailedTargets)
	{
		Info.FailedTargets.Add({ DescribeTarget(Targets, Failed.TargetHandle), GetActionName(State, Failed.Action), Failed.Reason.ToString(), FMath::Max(Now - Failed.Time, 0.0) });
	}

	Info.FailedActions.Reserve(State.FailedActions.Num());
	for (const FEcoFailedAction& Failed : State.FailedActions)
	{
		Info.FailedActions.Add({ GetActionName(State, Failed.Action), Failed.Reason.ToString(), FMath::Max(Now - Failed.Time, 0.0) });
	}

	const IEcoLocomotion* const Locomotion = State.Locomotion.Get();
	const FEcoMoveId MoveId = Locomotion ? Locomotion->GetLatestMove() : FEcoMoveId();
	Info.MoveId = MoveId.Value;
	if (!Locomotion)
	{
		Info.MoveStatus = TEXT("no locomotion");
	}
	else if (!MoveId.IsValid())
	{
		Info.MoveStatus = TEXT("none yet");
	}
	else
	{
		const FEcoMoveStatus Status = Locomotion->GetStatus(MoveId);
		switch (Status.State)
		{
		case EEcoMoveState::Moving:
			Info.MoveStatus = TEXT("Moving");
			break;
		case EEcoMoveState::Arrived:
			Info.MoveStatus = TEXT("Arrived");
			break;
		case EEcoMoveState::Failed:
			Info.MoveStatus = FString::Printf(TEXT("Failed, %s"), *Status.FailureReason.ToString());
			break;
		}
	}

	const FEcoPlanFailure& Failure = State.GoalMemory.LastPlanFailure;
	if (Failure.Goal != INDEX_NONE)
	{
		Info.FailedGoal = GetGoalName(State, Failure.Goal);
		Info.FailedAction = GetActionName(State, Failure.Action);
		Info.FailureReason = Failure.Reason.ToString();
		Info.SecondsSinceFailure = FMath::Max(Now - Failure.Time, 0.0);
	}

	const FEcoStoppedPlan& Stopped = State.GoalMemory.LastStoppedPlan;
	if (Stopped.Goal != INDEX_NONE)
	{
		Info.StoppedGoal = GetGoalName(State, Stopped.Goal);
		Info.StoppedAction = GetActionName(State, Stopped.Action);
		Info.StopReason = DescribeStop(State, Stopped);
		Info.SecondsSinceStopped = FMath::Max(Now - Stopped.Time, 0.0);
	}

	const FEcoPlanComparison& Changed = State.LastCheaperPlan;
	if (Changed.Goal != INDEX_NONE)
	{
		Info.ChangedPlanGoal = GetGoalName(State, Changed.Goal);
		Info.ChangedPlanFrom = FString::Printf(TEXT("%s (cost left %.2f)"), *DescribeSteps(State, Changed.StepsLeft), Changed.CostLeft);
		Info.ChangedPlanTo = FString::Printf(TEXT("%s (cost %.2f)"), *DescribeSteps(State, Changed.OtherSteps), Changed.OtherCost);
		Info.ChangedPlanReason = Changed.Outcome == EEcoPlanComparisonOutcome::ChangedForFailedTarget
			? FString(TEXT("the old one used a target that failed recently"))
			: Changed.Outcome == EEcoPlanComparisonOutcome::ChangedForFailedAction ? FString(TEXT("the old one used an action that failed recently"))
			: FString::Printf(TEXT("cheaper by more than %.3g"), Changed.Margin);
		Info.SecondsSinceChangedPlan = FMath::Max(Now - Changed.Time, 0.0);
	}

	return Info;
}

FArchive& operator<<(FArchive& Ar, FEcoNeedDebugLine& Line)
{
	return Ar << Line.Name << Line.Value << Line.Urgency;
}

FArchive& operator<<(FArchive& Ar, FEcoGoalDebugLine& Line)
{
	return Ar << Line.Name << Line.NeedName << Line.Urgency << Line.Weight << Line.Inertia << Line.Discouragement << Line.Score << Line.bIsUrgencyHeld << Line.bIsCurrent << Line.bIsMet << Line.Planning;
}

FArchive& operator<<(FArchive& Ar, FEcoActionCostDebugLine& Line)
{
	return Ar << Line.Name << Line.Cost;
}

FArchive& operator<<(FArchive& Ar, FEcoTargetDebugLine& Line)
{
	Ar << Line.Kinds << Line.bLookedFor << Line.bChosen << Line.Selection << Line.bPlanHoldsSelection << Line.PlanTarget << Line.bIsAtTarget;
	return Ar << Line.SwitchedFrom << Line.SwitchedTo << Line.SwitchReason << Line.SecondsSinceSwitch;
}

FArchive& operator<<(FArchive& Ar, FEcoFailedTargetDebugLine& Line)
{
	return Ar << Line.Target << Line.Action << Line.Reason << Line.SecondsSinceFailure;
}

FArchive& operator<<(FArchive& Ar, FEcoFailedActionDebugLine& Line)
{
	return Ar << Line.Action << Line.Reason << Line.SecondsSinceFailure;
}

FArchive& operator<<(FArchive& Ar, FEcoAgentDebugInfo& Info)
{
	Ar << Info.Needs << Info.Goals << Info.SecondsToNextEvaluation;
	Ar << Info.PlanGoal << Info.PlanCost << Info.TiedGoals << Info.PlanSteps << Info.CurrentStep << Info.PlanComparison << Info.OtherPlan << Info.OtherActions << Info.NoPlanReason;
	Ar << Info.SenseRange << Info.Targets << Info.bRetryingSelection;
	Ar << Info.FailureMemorySeconds << Info.FailedTargets << Info.FailedActions;
	Ar << Info.MoveId << Info.MoveStatus;
	Ar << Info.FailedGoal << Info.FailedAction << Info.FailureReason << Info.SecondsSinceFailure;
	Ar << Info.StoppedGoal << Info.StoppedAction << Info.StopReason << Info.SecondsSinceStopped;
	return Ar << Info.ChangedPlanGoal << Info.ChangedPlanFrom << Info.ChangedPlanTo << Info.ChangedPlanReason << Info.SecondsSinceChangedPlan;
}

#endif
