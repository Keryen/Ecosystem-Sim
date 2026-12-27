// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanExecution.h"

#include "Algo/Compare.h"
#include "Containers/ArrayView.h"
#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoGoalSelection.h"
#include "EcoPlanCheck.h"
#include "EcoPlanSearch.h"
#include "EcoSimLog.h"
#include "EcoWorldState.h"
#include "Locomotion/EcoLocomotion.h"
#include "Math/NumericLimits.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/Optional.h"
#include "Targets/EcoTargetList.h"
#include "Targets/EcoTargetLookup.h"

namespace
{
	/**
	 * Returns a need that Action left at or above its threshold,
	 * although its effects make the need's satisfied fact true; INDEX_NONE if there is none.
	 * Such a success counts as a failure. Otherwise,
	 * the next update would make the fact false again and the agent would repeat the same action forever.
	 */
	int32 FindNeedLeftUnrelieved(const FEcoAgentState& State, const FEcoPlanAction& Action, const double Now)
	{
		// UpdateSatisfiedFacts reports arrays of different sizes. Here they are only kept in range.
		const int32 Count = FMath::Min3(State.Needs.Num(), State.Definitions.Needs.Num(), State.Planning.NeedSatisfiedFacts.Num());
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FEcoFactId Fact = State.Planning.NeedSatisfiedFacts[Index];
			const bool bMakesFactTrue = Fact != INDEX_NONE && Action.EffectsTrue.Contains(Fact);
			if (bMakesFactTrue && State.Needs[Index].State.GetValue(Now) >= State.Definitions.Needs[Index].SatisfiedThreshold)
			{
				return Index;
			}
		}

		return INDEX_NONE;
	}

	/**
	 * Fails the agent's plan because of Reason: records the failure, discourages the goal and asks for a re-score now.
	 * BlamedTargetHandle is the target that the action blamed, or a default handle.
	 * That target, or else the action, is remembered as failed, so it is tried last.
	 */
	void FailPlan(FEcoAgentState& State, const FName Reason, const FEcoTargetHandle& BlamedTargetHandle, const double Now)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		const FEcoActionIndex Action = Plan.Cursor.GetCurrentAction();
		if (BlamedTargetHandle.IsSet())
		{
			State.RecordFailedTarget(BlamedTargetHandle, Action, Reason, Now);
		}
		else
		{
			State.RecordFailedAction(Action, Reason, Now);
		}

		State.GoalMemory.LastPlanFailure = { .Goal = Plan.Goal, .Action = Action, .Reason = Reason, .Time = Now, .BlamedTargetHandle = BlamedTargetHandle };
		Plan.Cursor.Fail();
		State.GoalMemory.RecordFailure(Plan.Goal, Now);
		EcoGoals::RequestEvaluation(State, Now);
	}

	/** Drops the agent's plan and its goal. The running action must already have ended. */
	void DropPlan(FEcoAgentState& State)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		Plan.Goal = INDEX_NONE;
		Plan.HeldUrgency = 0.f;
		Plan.Cursor = FEcoPlanCursor();
		Plan.ActionCosts.Reset();
		Plan.LeftOutActions.Reset();
		Plan.FailedTargetActions.Reset();
		Plan.LeftOutForFailing.Reset();
		Plan.TiedGoals.Reset();
		Plan.TargetHandles.Reset();
		Plan.bAbortDeferred = false;
		State.GoalMemory.CurrentGoal = INDEX_NONE;
	}

	/** Returns the target that the plan holds for Action, or a default handle if the action needs none. */
	FEcoTargetHandle FindHeldTarget(const FEcoAgentState& State, const FEcoActionIndex Action)
	{
		const TArray<int32>& ActionSets = State.Planning.ActionTargetKinds;
		const int32 Set = ActionSets.IsValidIndex(Action) ? ActionSets[Action] : INDEX_NONE;
		const TArray<FEcoTargetHandle>& TargetHandles = State.RunningPlan.TargetHandles;
		return TargetHandles.IsValidIndex(Set) ? TargetHandles[Set] : FEcoTargetHandle();
	}

	/** The target that a search uses for one set of target kinds, and how far the agent is from it. */
	struct FSetTarget
	{
		/** The target; a default handle if there is none. */
		FEcoTargetHandle TargetHandle;

		/** Straight-line distance in centimetres; 0 with no target. */
		double Distance = 0.0;
	};

	/** One per set of the agent's target kinds, by set index. */
	using FSetTargets = TArray<FSetTarget, TInlineAllocator<8>>;

	/** Returns the target that the last selection chose for each set of the agent's target kinds. */
	FSetTargets FindChosenTargets(const FEcoAgentState& State)
	{
		FSetTargets Chosen;
		Chosen.SetNum(State.Planning.TargetKinds.Num());
		for (int32 Set = 0; Set < Chosen.Num(); ++Set)
		{
			if (State.TargetSelections.IsValidIndex(Set) && State.TargetSelections[Set].Outcome == EEcoTargetSelectionOutcome::Chosen)
			{
				Chosen[Set] = { .TargetHandle = State.TargetSelections[Set].TargetHandle, .Distance = State.TargetSelections[Set].Distance };
			}
		}

		return Chosen;
	}

	/**
	 * Returns what the action at Index adds to its Cost now, with this target.
	 * An action with no Target Kinds gets a default one.
	 * A value below 0 is reported and counts as 0. An empty slot,
	 * or an action with a Cost of 0 or less, is not asked, as the planner cannot use it.
	 */
	float AskExtraCost(const FEcoAgentState& State, const FEcoActionIndex Index, const FSetTarget& Target, const double Now, const UEcoSimSubsystem* const Simulation)
	{
		const TArray<TInstancedStruct<FEcoAction>>& Actions = State.Definitions.Actions;
		const FEcoAction* const Action = Actions.IsValidIndex(Index) ? Actions[Index].GetPtr() : nullptr;
		const FEcoPlanAction& PlanAction = State.Planning.Actions[Index];
		if (!Action || PlanAction.Cost <= 0.f)
		{
			return 0.f;
		}

		const FEcoActionCostContext Context{ State, Target.TargetHandle, Target.Distance, Simulation, Now };
		const float ExtraCost = Action->GetExtraCost(Context);
		if (ExtraCost < 0.f)
		{
			const FString Message = FString::Printf(TEXT("EcoSim: action %s returned an extra cost of %g, which counts as 0; an extra cost cannot be below 0."), *PlanAction.DebugName.ToString(), ExtraCost);
			UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
			ensureMsgf(false, TEXT("%s"), *Message);
			return 0.f;
		}

		return ExtraCost;
	}

	/** What a search is given about the agent's actions. It is filled in for one goal at a time. */
	struct FSearchInputs
	{
		/** The target that the search uses for each set of target kinds. */
		FSetTargets Targets;

		/** True for each action left out of the search. Can be empty if none is. */
		TArray<bool> LeftOutActions;

		/** True for each of those left out because its target failed recently; empty if none was. */
		TArray<bool> FailedTargetActions;

		/** True for each of those left out only because the action itself failed recently; empty if none was. */
		TArray<bool> LeftOutForFailing;

		/** What each action costs now: its Cost plus what it adds. Only its Cost if it has not been asked yet. */
		TArray<float, TInlineAllocator<32>> Costs;

		/** True for each action already asked what it adds, so each is asked once even if several goals can use it. */
		TArray<bool, TInlineAllocator<32>> AskedActions;
	};

	/** Returns the inputs before any goal: no targets, nothing left out, and only the Cost of each action. */
	FSearchInputs MakeSearchInputs(const FEcoAgentState& State)
	{
		// An agent with no target kinds has no action to leave out for its target, so its flags stay empty.
		const int32 NumActions = State.Planning.Actions.Num();
		FSearchInputs Inputs;
		Inputs.Targets.SetNum(State.Planning.TargetKinds.Num());
		Inputs.LeftOutActions.SetNumZeroed(Inputs.Targets.IsEmpty() ? 0 : NumActions);
		Inputs.AskedActions.SetNumZeroed(NumActions);
		Inputs.Costs.Reserve(NumActions);
		for (const FEcoPlanAction& Action : State.Planning.Actions)
		{
			Inputs.Costs.Add(Action.Cost);
		}

		return Inputs;
	}

	/** Leaves out the actions in Means that need a target and have none. */
	void LeaveOutWithoutTarget(const FEcoAgentState& State, const FEcoGoalMeans& Means, FSearchInputs& Inputs)
	{
		for (FEcoActionIndex Action = 0; Action < Means.Actions.Num(); ++Action)
		{
			const int32 Set = State.Planning.ActionTargetKinds[Action];
			if (Means.Actions[Action] && Set != INDEX_NONE)
			{
				Inputs.LeftOutActions[Action] = !Inputs.Targets[Set].TargetHandle.IsSet();
			}
		}
	}

	/** Adds to the costs what each action in Means adds now, except those left out or already asked. */
	void AskExtraCosts(const FEcoAgentState& State, const FEcoGoalMeans& Means, const double Now, const UEcoSimSubsystem* const Simulation, FSearchInputs& Inputs)
	{
		for (FEcoActionIndex Action = 0; Action < Means.Actions.Num(); ++Action)
		{
			const bool bIsLeftOut = Inputs.LeftOutActions.IsValidIndex(Action) && Inputs.LeftOutActions[Action];
			if (!Means.Actions[Action] || bIsLeftOut || Inputs.AskedActions[Action])
			{
				continue;
			}

			const int32 Set = State.Planning.ActionTargetKinds[Action];
			Inputs.Costs[Action] += AskExtraCost(State, Action, Set != INDEX_NONE ? Inputs.Targets[Set] : FSetTarget(), Now, Simulation);
			Inputs.AskedActions[Action] = true;
		}
	}

	/** True if the target of any set in Means failed recently. */
	bool HasFailedTarget(const FEcoAgentState& State, const FEcoGoalMeans& Means, const FSetTargets& Targets)
	{
		return Means.TargetKinds.ContainsByPredicate([&State, &Targets](const int32 Set) { return State.HasFailedRecently(Targets[Set].TargetHandle); });
	}

	/** Leaves out the actions in Means whose target failed recently. */
	void LeaveOutFailedTargets(const FEcoAgentState& State, const FEcoGoalMeans& Means, FSearchInputs& Inputs)
	{
		for (FEcoActionIndex Action = 0; Action < State.Planning.Actions.Num(); ++Action)
		{
			const int32 Set = State.Planning.ActionTargetKinds[Action];
			if (Means.Actions[Action] && Set != INDEX_NONE && State.HasFailedRecently(Inputs.Targets[Set].TargetHandle))
			{
				Inputs.LeftOutActions[Action] = true;

				// Only sized when there is one, so that the usual case allocates nothing.
				Inputs.FailedTargetActions.SetNumZeroed(State.Planning.Actions.Num());
				Inputs.FailedTargetActions[Action] = true;
			}
		}
	}

	/** The worst thing a plan uses that failed recently. Any plan is better than those with a later value. */
	enum class EFailedUse : uint8
	{
		/** Nothing that failed recently. */
		Nothing,

		/** An action that failed recently, but no such target. */
		Action,

		/** A target that failed recently. */
		Target,
	};

	/** The search for one goal. */
	struct FGoalSearch
	{
		/** The planner's answer. */
		FEcoPlanResult Result;

		/** The worst thing the search was allowed to use. A plan it found uses it, as there was none without it. */
		EFailedUse Uses = EFailedUse::Nothing;

		/** What the search was given, without the actions that it was not allowed to use. */
		FSearchInputs Inputs;
	};

	/**
	 * Searches for a plan for Goal from Facts, first with nothing that failed recently, then also with FailedActions,
	 * and then also with the targets that failed. It never allows anything worse than Worst.
	 * Returns the first search that found a plan, or the last one made.
	 */
	FGoalSearch SearchBestFirst(const FEcoAgentState& State, const int32 Goal, const FEcoWorldState& Facts, const FSearchInputs& Inputs, const TConstArrayView<FEcoActionIndex> FailedActions, const EFailedUse Worst, FEcoPlanScratch& Scratch)
	{
		const FEcoGoalMeans& Means = State.Planning.GoalMeans[Goal];
		const bool bHasFailedAction = FailedActions.ContainsByPredicate([&Means](const FEcoActionIndex Action) { return Means.Actions[Action]; });
		const bool bHasFailedTarget = HasFailedTarget(State, Means, Inputs.Targets);
		FGoalSearch Search;
		for (const EFailedUse Uses : { EFailedUse::Nothing, EFailedUse::Action, EFailedUse::Target })
		{
			// This would repeat the search before it, as it allows nothing more.
			const bool bAddsNothing = (Uses == EFailedUse::Action && !bHasFailedAction) || (Uses == EFailedUse::Target && !bHasFailedTarget);
			if (Uses > Worst || bAddsNothing)
			{
				continue;
			}

			Search.Uses = Uses;
			Search.Inputs = Inputs;
			if (Uses < EFailedUse::Target)
			{
				LeaveOutFailedTargets(State, Means, Search.Inputs);
			}

			if (Uses < EFailedUse::Action && bHasFailedAction)
			{
				Search.Inputs.LeftOutActions.SetNumZeroed(State.Planning.Actions.Num());
				Search.Inputs.LeftOutForFailing.SetNumZeroed(State.Planning.Actions.Num());
				for (const FEcoActionIndex Action : FailedActions)
				{
					// One already left out because of its target would be left out even if it had not failed itself.
					Search.Inputs.LeftOutForFailing[Action] = !Search.Inputs.LeftOutActions[Action];
					Search.Inputs.LeftOutActions[Action] = true;
				}
			}

			FEcoPlanRequest Request;
			Request.Current = Facts;
			Request.Goal = State.Planning.Goals[Goal];
			Request.Actions = State.Planning.Actions;
			Request.LeftOutActions = Search.Inputs.LeftOutActions;
			Request.Costs = Search.Inputs.Costs;
			Search.Result = EcoPlanner::Plan(Request, Scratch);
			if (Search.Result.Status == EEcoPlanSearchStatus::Found)
			{
				break;
			}
		}

		return Search;
	}

	/** Returns the actions that failed recently without blaming a target. */
	TArray<FEcoActionIndex> GetFailedActions(const FEcoAgentState& State)
	{
		TArray<FEcoActionIndex> Actions;
		for (const FEcoFailedAction& Failed : State.FailedActions)
		{
			Actions.Add(Failed.Action);
		}

		return Actions;
	}

	/** The best plan found so far, while the goals that tie with its own are still being planned. */
	struct FBestPlan
	{
		/** Its goal, as an index in the agent's goals. */
		int32 Goal = INDEX_NONE;

		/** The urgency of that goal at this re-score. */
		float Urgency = 0.f;

		/** The search that found it. */
		FGoalSearch Search;
	};

	/** A plan found for a goal that ties, with what decides which one wins. */
	struct FFoundPlan
	{
		/** Its goal, as an index in the agent's goals. */
		int32 Goal = INDEX_NONE;

		/** What its actions cost in all. */
		float Cost = 0.f;

		/** The worst thing it uses that failed recently. This counts before its cost. */
		EFailedUse Uses = EFailedUse::Nothing;
	};

	/** Makes the plan that Search found the agent's plan for Goal. The old plan's action must already have ended. */
	void FollowPlan(FEcoAgentState& State, const int32 Goal, const FGoalSearch& Search)
	{
		const FEcoPlanActionIndices& Actions = Search.Result.ActionIndices;
		const FSearchInputs& Inputs = Search.Inputs;
		FEcoRunningPlan& Plan = State.RunningPlan;
		Plan.Goal = Goal;

		// An empty plan has nothing left to do. It completes at once, without asking for a re-score.
		Plan.Cursor = FEcoPlanCursor(Actions);
		Plan.TargetChanges = 0;

		// What the search was given, kept to show later why this plan won.
		Plan.ActionCosts = Inputs.Costs;
		Plan.LeftOutActions = Inputs.LeftOutActions;
		Plan.FailedTargetActions = Inputs.FailedTargetActions;
		Plan.LeftOutForFailing = Inputs.LeftOutForFailing;
		Plan.TiedGoals.Reset();

		// The plan holds the target that the search used for each set its actions need.
		// The search leaves out actions without a target, so each of those sets has one.
		Plan.TargetHandles.Init(FEcoTargetHandle(), Inputs.Targets.Num());
		for (const FEcoActionIndex Action : Actions)
		{
			const int32 Set = State.Planning.ActionTargetKinds[Action];
			if (Set != INDEX_NONE)
			{
				Plan.TargetHandles[Set] = Inputs.Targets[Set].TargetHandle;
			}
		}
	}

	/**
	 * Ends the running action and drops its data. Returns true if the agent was aborted before or during End.
	 * The plan is then dropped, and the caller must ignore the action's result.
	 */
	bool EndAction(FEcoAgentState& State, const FEcoAction& Action, const EEcoActionEnd How, const double Now, UEcoSimSubsystem* const Simulation)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		FEcoActionContext Context{ State, Plan.InstanceData, Simulation, Now, State.Locomotion.Get(), FindHeldTarget(State, Plan.Cursor.GetCurrentAction()) };
		Plan.bInActionCall = true;
		Action.End(Context, How);
		Plan.bInActionCall = false;
		Plan.InstanceData.Reset();
		Plan.bActionStarted = false;
		if (Plan.bAbortDeferred)
		{
			DropPlan(State);
			return true;
		}

		return false;
	}

	/** Ends the running action as aborted, if one has started. Returns true as EndAction does. */
	bool AbortRunningAction(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation)
	{
		const FEcoRunningPlan& Plan = State.RunningPlan;
		if (!Plan.bActionStarted)
		{
			return false;
		}

		// Tick only starts an action that it finds in its slot, so it is there.
		const FEcoAction& Action = State.Definitions.Actions[Plan.Cursor.GetCurrentAction()].Get();
		return EndAction(State, Action, EEcoActionEnd::Aborted, Now, Simulation);
	}

	/** Returns the actions of the running plan that have not finished, in order, starting with the current one. */
	TConstArrayView<FEcoActionIndex> GetStepsLeft(const FEcoRunningPlan& Plan)
	{
		return Plan.Cursor.GetActions().RightChop(Plan.Cursor.GetStep());
	}

	/**
	 * Returns why Steps can no longer all be done, or nothing if they can.
	 * Steps are the plan's current action and any that follow it.
	 * The target that the plan holds for each action must still exist, unless Targets is null. The preconditions
	 * of each action must hold when its turn comes, except those of an action that has already started.
	 * Arrival facts are not checked. They are about the targets last chosen,
	 * not the ones the plan holds, and a walk can end slightly short of its target.
	 */
	TOptional<FEcoStoppedPlan> FindWhatStops(const FEcoAgentState& State, const TConstArrayView<FEcoActionIndex> Steps, const FEcoTargetList* const Targets, const double Now)
	{
		const FEcoRunningPlan& Plan = State.RunningPlan;
		FEcoStoppedPlan Stopped{ .Goal = Plan.Goal, .Action = Plan.Cursor.GetCurrentAction(), .Time = Now };
		for (const FEcoActionIndex Action : Steps)
		{
			const FEcoTargetHandle HeldHandle = FindHeldTarget(State, Action);
			if (Targets && HeldHandle.IsSet() && !Targets->Find(HeldHandle))
			{
				Stopped.LostTargetAction = Action;
				return Stopped;
			}
		}

		FEcoWorldState ArrivalFacts;
		for (const FEcoArrivalFact& Arrival : State.Planning.ArrivalFacts)
		{
			ArrivalFacts.Set(Arrival.Fact, true);
		}

		const EEcoFirstStep FirstStep = Plan.bActionStarted ? EEcoFirstStep::Started : EEcoFirstStep::NotStarted;
		Stopped.UnmetFact = EcoPlanner::FindUnmetFact(State.Planning.Facts, State.Planning.Actions, Steps, FirstStep, ArrivalFacts);
		return Stopped.UnmetFact.IsSet() ? Stopped : TOptional<FEcoStoppedPlan>();
	}

	/**
	 * Ends the agent's plan because of Stopped, and asks for a re-score now.
	 * An action that has started ends as aborted.
	 * This is not a failure: nothing is discouraged, and the agent keeps its goal.
	 */
	void StopPlan(FEcoAgentState& State, const FEcoStoppedPlan& Stopped, const double Now, UEcoSimSubsystem* const Simulation)
	{
		// If the action aborted its agent while ending, the plan and the goal are already dropped.
		if (AbortRunningAction(State, Now, Simulation))
		{
			return;
		}

		State.GoalMemory.LastStoppedPlan = Stopped;
		DropPlan(State);

		// DropPlan clears the goal. It is set again so that it keeps its inertia at the re-score.
		State.GoalMemory.CurrentGoal = Stopped.Goal;
		EcoGoals::RequestEvaluation(State, Now);
	}
}

void EcoPlanExecution::Tick(FEcoAgentState& State, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets)
{
	if (State.RefuseOutsideHold(TEXT("EcoPlanExecution::Tick")))
	{
		return;
	}

	FEcoRunningPlan& Plan = State.RunningPlan;

	// Repeats only while actions finish in this frame, so at most once per action of the plan.
	while (Plan.Cursor.GetProgress() == EEcoPlanProgress::Running)
	{
		const FEcoActionIndex Index = Plan.Cursor.GetCurrentAction();
		const TArray<TInstancedStruct<FEcoAction>>& Actions = State.Definitions.Actions;
		const FEcoAction* const Action = Actions.IsValidIndex(Index) ? Actions[Index].GetPtr() : nullptr;
		if (!Action)
		{
			const FString Message = FString::Printf(TEXT("EcoSim: a plan reached action slot %d, which is empty or missing; the planner should never choose it."), Index);
			UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
			ensureMsgf(false, TEXT("%s"), *Message);
			FailPlan(State, TEXT("MissingAction"), FEcoTargetHandle(), Now);
			return;
		}

		// Before an action starts, all the actions left are checked,
		// so that none starts for nothing. Once it runs, it only needs its own target.
		const TConstArrayView<FEcoActionIndex> StepsLeft = GetStepsLeft(Plan);
		if (const TOptional<FEcoStoppedPlan> Stopped = FindWhatStops(State, Plan.bActionStarted ? StepsLeft.Left(1) : StepsLeft, Targets, Now))
		{
			StopPlan(State, *Stopped, Now, Simulation);
			return;
		}

		const FEcoTargetHandle TargetHandle = FindHeldTarget(State, Index);
		FEcoActionContext Context{ State, Plan.InstanceData, Simulation, Now, State.Locomotion.Get(), TargetHandle };
		FEcoActionResult Result;
		Plan.bInActionCall = true;
		if (Plan.bActionStarted)
		{
			Result = Action->Tick(Context, DeltaSeconds);
		}
		else
		{
			Plan.InstanceData.InitializeAs(Action->GetInstanceDataType());
			Plan.bActionStarted = true;
			Result = Action->Start(Context);
		}

		Plan.bInActionCall = false;

		// The action aborted its own agent, so its result no longer counts.
		if (Plan.bAbortDeferred)
		{
			EndAction(State, *Action, EEcoActionEnd::Aborted, Now, Simulation);
			return;
		}

		if (Result.Status == EEcoActionStatus::Running)
		{
			return;
		}

		// Checked before End, so that End is told that the action failed.
		const FEcoPlanAction& PlanAction = State.Planning.Actions[Index];
		const int32 Unrelieved = Result.Status == EEcoActionStatus::Succeeded ? FindNeedLeftUnrelieved(State, PlanAction, Now) : INDEX_NONE;
		if (Unrelieved != INDEX_NONE)
		{
			const FEcoNeedDefinition& Need = State.Definitions.Needs[Unrelieved];
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s succeeded but left %s at %.2f, at or above its threshold %.2f, so it counts as failed. An action that makes %s true must bring the need below the threshold."),
				*PlanAction.DebugName.ToString(), *Need.Tag.ToString(), State.Needs[Unrelieved].State.GetValue(Now), Need.SatisfiedThreshold, *Need.SatisfiedFact.ToString());
			Result = FEcoActionResult::Failed(TEXT("NeedNotRelieved"));
		}

		// FEcoActionResult::Failed cannot name the action, and its ensure only fires once. This names it every time.
		if (Result.Status == EEcoActionStatus::Failed && Result.Reason.IsNone())
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s failed without a reason, so the debugger shows none; give Failed a reason."), *PlanAction.DebugName.ToString());
		}

		const bool bSucceeded = Result.Status == EEcoActionStatus::Succeeded;
		if (EndAction(State, *Action, bSucceeded ? EEcoActionEnd::Succeeded : EEcoActionEnd::Failed, Now, Simulation))
		{
			return;
		}

		if (!bSucceeded)
		{
			// Only if the action blames its target. Any other failure would also happen with the next target.
			FailPlan(State, Result.Reason, Result.bTargetFailed ? TargetHandle : FEcoTargetHandle(), Now);
			return;
		}

		State.ForgetFailedAction(Index);
		EcoPlanner::ApplyEffects(State.Planning.Facts, PlanAction);
		Plan.Cursor.Advance();
		Plan.TargetChanges = 0;
		if (Plan.Cursor.GetProgress() == EEcoPlanProgress::Completed)
		{
			EcoGoals::RequestEvaluation(State, Now);
		}
	}
}

void EcoPlanExecution::ForgiveFailedPlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets)
{
	// The failed plan is still here only in the update of its failure, until UpdatePlan replaces or drops it.
	const FEcoRunningPlan& Plan = State.RunningPlan;
	if (Plan.Cursor.GetProgress() != EEcoPlanProgress::Failed)
	{
		return;
	}

	// With no memory, what failed counts as untried at once, so a goal would never be held back.
	const double MemorySeconds = State.Definitions.FailureMemorySeconds;
	if (MemorySeconds <= 0.0)
	{
		return;
	}

	const FEcoGoalMeans& Means = State.Planning.GoalMeans[Plan.Goal];
	EcoTargetLookup::LookFor(State, Means.TargetKinds, Targets, Now, Simulation);

	// While the locomotion cannot tell what is in reach, there may be another target.
	// The time limit stops a goal that keeps failing from interrupting every other plan for as long as that lasts.
	if (Means.TargetKinds.ContainsByPredicate([&State](const int32 Set) { return State.TargetSelections[Set].Outcome == EEcoTargetSelectionOutcome::CannotTell; }))
	{
		if (State.GoalMemory.GetSecondsFailing(Plan.Goal, Now) < MemorySeconds)
		{
			State.GoalMemory.LiftDiscouragement(Plan.Goal);
		}

		return;
	}

	// Only whether there is a plan matters here, not its cost, so no action is asked what it adds.
	FSearchInputs Inputs = MakeSearchInputs(State);
	Inputs.Targets = FindChosenTargets(State);
	LeaveOutWithoutTarget(State, Means, Inputs);

	// After a failure that blames a target, a plan with another target will do, even if it uses an action that failed.
	// After any other failure, only a plan with nothing that failed is worth trying at once.
	const EFailedUse Worst = State.GoalMemory.LastPlanFailure.BlamedTargetHandle.IsSet() ? EFailedUse::Action : EFailedUse::Nothing;
	const FGoalSearch Search = SearchBestFirst(State, Plan.Goal, State.Planning.Facts, Inputs, GetFailedActions(State), Worst, Scratch);
	if (Search.Result.Status == EEcoPlanSearchStatus::Found)
	{
		// Nothing that failed is forgotten on the way, so the goal still tries each way only once.
		State.GoalMemory.LiftDiscouragement(Plan.Goal);
		State.GoalMemory.EndFailureRow(Plan.Goal);
	}
}

void EcoPlanExecution::UpdatePlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets)
{
	if (State.RefuseOutsideHold(TEXT("EcoPlanExecution::UpdatePlan")))
	{
		return;
	}

	// Once a goal is met, its earlier failures no longer count as in a row with later ones.
	FEcoRunningPlan& Plan = State.RunningPlan;
	bool bIsPlansGoalMet = false;
	for (const FEcoGoalScore& Score : State.LastEvaluation.Ranked)
	{
		if (Score.bIsMet)
		{
			State.GoalMemory.EndFailureRow(Score.Goal);
			bIsPlansGoalMet |= Score.Goal == Plan.Goal;
		}
	}

	// A plan whose goal is already met has nothing left to reach, so it does not hold back any goal.
	const bool bPlanRunning = Plan.Cursor.GetProgress() == EEcoPlanProgress::Running && !bIsPlansGoalMet;
	const bool bPlanJustFailed = Plan.Cursor.GetProgress() == EEcoPlanProgress::Failed;

	// Shared by all the goals, so an action that several can use is asked its cost once.
	FSearchInputs Inputs = MakeSearchInputs(State);
	const TArray<FEcoActionIndex> FailedActions = GetFailedActions(State);

	// Best goal first. Once a goal has a plan, only the goals that score at least TiedScore are still planned.
	// Among their plans, what they use that failed recently decides first (EFailedUse), and then their cost.
	TOptional<FBestPlan> BestPlan;
	TArray<FFoundPlan, TInlineAllocator<4>> FoundPlans;
	float TiedScore = 0.f;
	for (FEcoGoalScore& Score : State.LastEvaluation.Ranked)
	{
		if (Score.Score <= 0.f || Score.Score < TiedScore)
		{
			break;
		}

		// The goal of the plan that the agent already follows. If a better goal has a plan,
		// that one is followed instead. If not, this plan stays as it is, with its action untouched.
		// Its targets are still looked for, as the caller may change the plan to better ones.
		const FEcoGoalMeans& Means = State.Planning.GoalMeans[Score.Goal];
		if (bPlanRunning && Score.Goal == Plan.Goal)
		{
			if (BestPlan.IsSet())
			{
				break;
			}

			EcoTargetLookup::LookFor(State, Means.TargetKinds, Targets, Now, Simulation);

			// Score.Urgency is at least the held one, so this never lowers it.
			Plan.HeldUrgency = Score.Urgency;
			State.GoalMemory.CurrentGoal = Score.Goal;
			return;
		}

		const FEcoGoalSelectionSettings& Settings = State.Definitions.GoalSelection;
		if (State.GoalMemory.IsWaitingToRetry(Score.Goal, Now, Settings))
		{
			Score.Skip = EEcoGoalSkip::WaitingToRetry;
			continue;
		}

		// A goal that failed recently must not interrupt a plan, or a goal
		// that keeps failing could restart another forever. Nor may it follow a plan that has just failed,
		// or two goals that keep failing could take turns forever and leave no turn to the goals below them.
		if ((bPlanRunning || bPlanJustFailed) && State.GoalMemory.IsDiscouraged(Score.Goal, Now, Settings))
		{
			Score.Skip = EEcoGoalSkip::HeldBackWhileBusy;
			continue;
		}

		// Targets are looked for only now, so that a goal that planning does not get to has none looked for.
		// An action that needs a target is left out unless one was chosen.
		EcoTargetLookup::LookFor(State, Means.TargetKinds, Targets, Now, Simulation);
		Inputs.Targets = FindChosenTargets(State);
		LeaveOutWithoutTarget(State, Means, Inputs);
		AskExtraCosts(State, Means, Now, Simulation, Inputs);

		// Nothing that the goal can use has changed since its last search without a plan, so it is not searched again.
		const TOptional<EEcoPlanSearchStatus> NoPlan = State.GoalMemory.FindNoPlan(Score.Goal, Means, State.Planning.Facts, Inputs.LeftOutActions, Inputs.Costs);
		if (NoPlan.IsSet())
		{
			Score.PlanStatus = NoPlan;
			Score.Skip = EEcoGoalSkip::NothingChanged;
			continue;
		}

		FGoalSearch Search = SearchBestFirst(State, Score.Goal, State.Planning.Facts, Inputs, FailedActions, EFailedUse::Target, Scratch);
		Score.PlanStatus = Search.Result.Status;

		// Not a failure. The goal is not discouraged, and is planned again once the facts, targets or costs change.
		if (Search.Result.Status != EEcoPlanSearchStatus::Found)
		{
			State.GoalMemory.RecordNoPlan(Score.Goal, State.Planning.Facts, Inputs.LeftOutActions, Inputs.Costs, Search.Result.Status);
			continue;
		}

		// With a margin of 0 nothing ties, not even an equal score.
		if (!BestPlan.IsSet())
		{
			TiedScore = Settings.NearTieMargin > 0.f ? Score.Score * (1.f - Settings.NearTieMargin) : TNumericLimits<float>::Max();
		}

		const float Cost = Search.Result.TotalCost;
		FoundPlans.Add({ .Goal = Score.Goal, .Cost = Cost, .Uses = Search.Uses });

		// If two plans are equal, the one of the better goal stays.
		if (!BestPlan.IsSet() || Search.Uses < BestPlan->Search.Uses || (Search.Uses == BestPlan->Search.Uses && Cost < BestPlan->Search.Result.TotalCost))
		{
			BestPlan = FBestPlan{ .Goal = Score.Goal, .Urgency = Score.Urgency, .Search = MoveTemp(Search) };
		}
	}

	// An action that aborts its agent while ending leaves it without a plan, even if there is a new one.
	// If there is no new plan and one is still running, its goal is met:
	// only then does it score 0, as the plan holds its urgency.
	if (AbortRunningAction(State, Now, Simulation) || !BestPlan.IsSet())
	{
		DropPlan(State);
		return;
	}

	FollowPlan(State, BestPlan->Goal, BestPlan->Search);
	Plan.HeldUrgency = BestPlan->Urgency;
	State.GoalMemory.CurrentGoal = BestPlan->Goal;

	// Once a goal has a plan, only the goals that tie with it are planned, so every other plan found here lost a tie.
	for (const FFoundPlan& Found : FoundPlans)
	{
		if (Found.Goal != BestPlan->Goal)
		{
			const EEcoTieLoss Loss = Found.Uses != BestPlan->Search.Uses ? (Found.Uses == EFailedUse::Target ? EEcoTieLoss::UsesFailedTarget : EEcoTieLoss::UsesFailedAction)
				: Found.Cost > BestPlan->Search.Result.TotalCost ? EEcoTieLoss::CostsMore : EEcoTieLoss::RanksLower;
			Plan.TiedGoals.Add({ .Goal = Found.Goal, .Cost = Found.Cost, .Loss = Loss });
		}
	}
}

void EcoPlanExecution::StopPlanOnTheWay(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList& Targets)
{
	if (State.RefuseOutsideHold(TEXT("EcoPlanExecution::StopPlanOnTheWay")))
	{
		return;
	}

	// Tick checks a new plan before its first action starts, so it is not checked here.
	// Ending the old action may also have changed what the new plan needs.
	const FEcoRunningPlan& Plan = State.RunningPlan;
	if (!Plan.bActionStarted || !State.Definitions.Actions[Plan.Cursor.GetCurrentAction()].Get().AcceptsNewTarget())
	{
		return;
	}

	if (const TOptional<FEcoStoppedPlan> Stopped = FindWhatStops(State, GetStepsLeft(Plan), &Targets, Now))
	{
		StopPlan(State, *Stopped, Now, Simulation);
	}
}

void EcoPlanExecution::ChangeToCheaperPlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList& Targets)
{
	if (State.RefuseOutsideHold(TEXT("EcoPlanExecution::ChangeToCheaperPlan")))
	{
		return;
	}

	FEcoRunningPlan& Plan = State.RunningPlan;
	FEcoPlanComparison& Comparison = State.LastPlanComparison;
	Comparison = { .Outcome = EEcoPlanComparisonOutcome::NotStarted, .Goal = Plan.Goal, .Time = Now };

	// A plan just made has not started any action, so it is not compared.
	if (!Plan.bActionStarted)
	{
		return;
	}

	if (!State.Definitions.Actions[Plan.Cursor.GetCurrentAction()].Get().AcceptsNewTarget())
	{
		Comparison.Outcome = EEcoPlanComparisonOutcome::MustFinishAction;
		return;
	}

	FSetTargets SetTargets = FindChosenTargets(State);
	const TArray<FEcoActionIndex> FailedActions = GetFailedActions(State);
	EFailedUse RestUses = EFailedUse::Nothing;

	// The search uses the targets that the plan holds, so another target of the same kinds cannot win here.
	// SwitchTargets decides about those, by priority. For other kinds, the search uses the targets last chosen.
	// The agent's arrival facts are about the targets last chosen,
	// so the search gets its own copy, about the targets held.
	FEcoWorldState Facts = State.Planning.Facts;
	const IEcoLocomotion* const Locomotion = State.Locomotion.Get();
	const FEcoPlanAction& RunningAction = State.Planning.Actions[Plan.Cursor.GetCurrentAction()];
	const TConstArrayView<FEcoActionIndex> StepsLeft = GetStepsLeft(Plan);
	for (const FEcoActionIndex Action : StepsLeft)
	{
		if (FailedActions.Contains(Action))
		{
			RestUses = FMath::Max(RestUses, EFailedUse::Action);
		}

		const int32 Set = State.Planning.ActionTargetKinds[Action];
		if (Set == INDEX_NONE)
		{
			continue;
		}

		const FEcoTargetHandle& HeldHandle = Plan.TargetHandles[Set];
		const TOptional<double> Distance = Targets.Measure(HeldHandle, *State.Location);
		if (!Distance.IsSet())
		{
			const FString Message = FString::Printf(TEXT("EcoSim: compared a plan whose target no longer exists, for %s; call StopPlanOnTheWay first."), *State.Planning.Actions[Action].DebugName.ToString());
			UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
			ensureMsgf(false, TEXT("%s"), *Message);
			return;
		}

		SetTargets[Set] = { .TargetHandle = HeldHandle, .Distance = *Distance };
		if (State.HasFailedRecently(HeldHandle))
		{
			RestUses = EFailedUse::Target;
		}

		for (const FEcoArrivalFact& Arrival : State.Planning.ArrivalFacts)
		{
			if (Arrival.TargetKinds == Set)
			{
				// The running action has not arrived until it finishes.
				const bool bIsStillGoing = RunningAction.EffectsTrue.Contains(Arrival.Fact);
				Facts.Set(Arrival.Fact, !bIsStillGoing && Locomotion && Locomotion->IsAt(Targets.Find(HeldHandle)->Location));
			}
		}
	}

	const FEcoGoalMeans& Means = State.Planning.GoalMeans[Plan.Goal];
	FSearchInputs Inputs = MakeSearchInputs(State);
	Inputs.Targets = SetTargets;
	LeaveOutWithoutTarget(State, Means, Inputs);
	AskExtraCosts(State, Means, Now, Simulation, Inputs);
	float CostLeft = 0.f;
	for (const FEcoActionIndex Action : StepsLeft)
	{
		CostLeft += Inputs.Costs[Action];
	}

	// The search never allows anything worse than what is left of the plan uses.
	const FGoalSearch Search = SearchBestFirst(State, Plan.Goal, Facts, Inputs, FailedActions, RestUses, Scratch);
	const FEcoPlanResult& Result = Search.Result;

	// The margin also covers rounding: the search adds costs in another order, so equal steps can cost slightly less.
	const float Margin = State.Definitions.Goals[Plan.Goal].CheaperPlanMargin * (1 + Plan.TargetChanges);
	Comparison.StepsLeft = FEcoPlanActionIndices(StepsLeft);
	Comparison.CostLeft = CostLeft;
	Comparison.SearchStatus = Result.Status;
	Comparison.OtherSteps = Result.ActionIndices;
	Comparison.OtherCost = Result.TotalCost;
	Comparison.Margin = Margin;
	if (Result.Status != EEcoPlanSearchStatus::Found)
	{
		Comparison.Outcome = EEcoPlanComparisonOutcome::NoOtherWay;
		return;
	}

	if (Algo::Compare(Result.ActionIndices, StepsLeft))
	{
		Comparison.Outcome = EEcoPlanComparisonOutcome::StillCheapest;
		return;
	}

	// The cost only decides between plans that use the same kind of thing that failed.
	const bool bUsesBetter = Search.Uses < RestUses;
	if (!bUsesBetter && Result.TotalCost >= CostLeft - Margin)
	{
		Comparison.Outcome = EEcoPlanComparisonOutcome::NotClearlyCheaper;
		return;
	}

	// An action that aborts its agent while ending leaves it without a plan, even if there is a new one.
	if (AbortRunningAction(State, Now, Simulation))
	{
		return;
	}

	// The goal stays the same, so its held urgency stays too, and nothing is discouraged.
	const int32 Changes = Plan.TargetChanges + 1;
	FollowPlan(State, Plan.Goal, Search);
	Plan.TargetChanges = Changes;
	Comparison.Outcome = !bUsesBetter ? EEcoPlanComparisonOutcome::ChangedForCheaper
		: RestUses == EFailedUse::Target ? EEcoPlanComparisonOutcome::ChangedForFailedTarget : EEcoPlanComparisonOutcome::ChangedForFailedAction;
	State.LastCheaperPlan = Comparison;
}

void EcoPlanExecution::Abort(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation)
{
	if (State.RefuseOutsideHold(TEXT("EcoPlanExecution::Abort")))
	{
		return;
	}

	// Ending the action now would run End inside its own Start, Tick or End. Tick does it when the call returns.
	if (State.RunningPlan.bInActionCall)
	{
		State.RunningPlan.bAbortDeferred = true;
		return;
	}

	AbortRunningAction(State, Now, Simulation);
	DropPlan(State);
}
