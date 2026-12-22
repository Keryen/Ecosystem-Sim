// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanExecution.h"

#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoGoalSelection.h"
#include "EcoPlanSearch.h"
#include "EcoSimLog.h"

namespace
{
	/**
	 * The need that Action leaves at or above its threshold although its true effects include that need's satisfied
	 * fact, or INDEX_NONE. Such a success counts as failed: the next update would turn the fact false again and the
	 * creature would plan the same action in a loop.
	 */
	int32 FindNeedLeftUnrelieved(const FEcoAgentState& State, const FEcoPlanAction& Action, const double Now)
	{
		// UpdateSatisfiedFacts reports needs that do not line up; here they are only kept in range.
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

	/** Makes the action's false effects false, then its true effects true, so a fact in both ends up true. */
	void ApplyEffects(FEcoWorldState& Facts, const FEcoPlanAction& Action)
	{
		for (const FEcoFactId Fact : Action.EffectsFalse)
		{
			Facts.Set(Fact, false);
		}

		for (const FEcoFactId Fact : Action.EffectsTrue)
		{
			Facts.Set(Fact, true);
		}
	}

	/** Fails the creature's plan for Reason: records the failure, discourages its goal and asks for a re-score now. */
	void FailPlan(FEcoAgentState& State, const FName Reason, const double Now)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		State.GoalMemory.LastPlanFailure = { .Goal = Plan.Goal, .Action = Plan.Cursor.GetCurrentAction(), .Reason = Reason, .Time = Now };
		Plan.Cursor.Fail();
		State.GoalMemory.RecordFailure(Plan.Goal, Now);
		EcoGoals::RequestEvaluation(State, Now);
	}

	/** Drops the creature's plan and goal; its action must already have ended. */
	void DropPlan(FEcoAgentState& State)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		Plan.Goal = INDEX_NONE;
		Plan.HeldUrgency = 0.f;
		Plan.Cursor = FEcoPlanCursor();
		Plan.Targets.Reset();
		Plan.bAbortDeferred = false;
		State.GoalMemory.CurrentGoal = INDEX_NONE;
	}

	/**
	 * The target the plan holds for the set of the running action's kinds; a default handle for an action with no set.
	 */
	FEcoTargetHandle FindRunningActionTarget(const FEcoAgentState& State)
	{
		const FEcoActionIndex Action = State.RunningPlan.Cursor.GetCurrentAction();
		const TArray<int32>& ActionSets = State.Planning.ActionTargetKinds;
		const int32 Set = ActionSets.IsValidIndex(Action) ? ActionSets[Action] : INDEX_NONE;
		const TArray<FEcoTargetHandle>& Targets = State.RunningPlan.Targets;
		return Targets.IsValidIndex(Set) ? Targets[Set] : FEcoTargetHandle();
	}

	/**
	 * Ends the running action with How and drops its data. Returns true if the creature was aborted before or during
	 * End; its plan is then dropped and the caller must ignore the action's result.
	 */
	bool EndAction(FEcoAgentState& State, const FEcoAction& Action, const EEcoActionEnd How, const double Now, UEcoSimSubsystem* const Simulation)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		FEcoActionContext Context{ State, Plan.InstanceData, Simulation, Now, State.Locomotion.Get(), FindRunningActionTarget(State) };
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

	/** Ends the creature's running action as aborted, as EndAction; returns false at once if no action has started. */
	bool AbortRunningAction(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation)
	{
		const FEcoRunningPlan& Plan = State.RunningPlan;
		if (!Plan.bActionStarted)
		{
			return false;
		}

		// An action only starts once Tick found it in its slot, so it is there to end.
		const FEcoAction& Action = State.Definitions.Actions[Plan.Cursor.GetCurrentAction()].Get();
		return EndAction(State, Action, EEcoActionEnd::Aborted, Now, Simulation);
	}
}

void EcoPlanExecution::Tick(FEcoAgentState& State, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation)
{
	FEcoRunningPlan& Plan = State.RunningPlan;

	// Loops only while actions finish in this frame, so at most once per action of the plan.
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
			FailPlan(State, TEXT("MissingAction"), Now);
			return;
		}

		FEcoActionContext Context{ State, Plan.InstanceData, Simulation, Now, State.Locomotion.Get(), FindRunningActionTarget(State) };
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

		// The action aborted its own creature, so its result no longer counts: it only ends, as aborted.
		if (Plan.bAbortDeferred)
		{
			EndAction(State, *Action, EEcoActionEnd::Aborted, Now, Simulation);
			return;
		}

		if (Result.Status == EEcoActionStatus::Running)
		{
			return;
		}

		// Checked before End, so End learns the action failed.
		const FEcoPlanAction& PlanAction = State.Planning.Actions[Index];
		const int32 Unrelieved = Result.Status == EEcoActionStatus::Succeeded ? FindNeedLeftUnrelieved(State, PlanAction, Now) : INDEX_NONE;
		if (Unrelieved != INDEX_NONE)
		{
			const FEcoNeedDefinition& Need = State.Definitions.Needs[Unrelieved];
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s succeeded but left %s at %.2f, at or above its threshold %.2f, so it counts as failed. An action that makes %s true must bring the need below the threshold."),
				*PlanAction.DebugName.ToString(), *Need.Tag.ToString(), State.Needs[Unrelieved].State.GetValue(Now), Need.SatisfiedThreshold, *Need.SatisfiedFact.ToString());
			Result = FEcoActionResult::Failed(TEXT("NeedNotRelieved"));
		}

		// FEcoActionResult::Failed raises an ensure once per session
		// and cannot name the action; this names it every time.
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
			FailPlan(State, Result.Reason, Now);
			return;
		}

		ApplyEffects(State.Planning.Facts, PlanAction);
		Plan.Cursor.Advance();
		if (Plan.Cursor.GetProgress() == EEcoPlanProgress::Completed)
		{
			EcoGoals::RequestEvaluation(State, Now);
		}
	}
}

void EcoPlanExecution::UpdatePlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, UEcoSimSubsystem* const Simulation)
{
	FEcoRunningPlan& Plan = State.RunningPlan;
	const bool bPlanRunning = Plan.Cursor.GetProgress() == EEcoPlanProgress::Running;

	FEcoPlanRequest Request;
	Request.Current = State.Planning.Facts;
	Request.Actions = State.Planning.Actions;

	// An action that needs a target is left out unless the last selection for its kinds chose one. A creature with no
	// target kinds leaves nothing out, so its flags stay empty and allocate nothing. The costs stay empty too unless
	// distances change them, and the search then uses the actions' own.
	const bool bHasDistanceCosts = State.Planning.bHasDistanceCosts;
	TArray<bool> LeftOutActions;
	TArray<float, TInlineAllocator<32>> Costs;
	if (!State.Planning.TargetKinds.IsEmpty())
	{
		LeftOutActions.Reserve(State.Planning.ActionTargetKinds.Num());
		for (FEcoActionIndex Action = 0; Action < State.Planning.ActionTargetKinds.Num(); ++Action)
		{
			const int32 Set = State.Planning.ActionTargetKinds[Action];
			const bool bIsChosen = State.TargetSelections.IsValidIndex(Set) && State.TargetSelections[Set].Outcome == EEcoTargetSelectionOutcome::Chosen;
			LeftOutActions.Add(Set != INDEX_NONE && !bIsChosen);
			if (bHasDistanceCosts)
			{
				Costs.Add(State.Planning.GetActionCost(Action, bIsChosen ? State.TargetSelections[Set].Distance : 0.0));
			}
		}
	}

	Request.LeftOutActions = LeftOutActions;
	Request.Costs = Costs;

	// Ranked best first, so the first goal with a plan is the best one the creature can pursue.
	for (FEcoGoalScore& Score : State.LastEvaluation.Ranked)
	{
		if (Score.Score <= 0.f)
		{
			break;
		}

		// No better goal had a plan, so the plan already followed stays, without re-planning or restarting its action.
		if (bPlanRunning && Score.Goal == Plan.Goal)
		{
			// Never below what the plan held already, so the hold only rises.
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

		// A goal that failed recently may take over a free creature but not interrupt its plan,
		// so a goal that keeps failing cannot restart another forever.
		if (bPlanRunning && State.GoalMemory.IsDiscouraged(Score.Goal, Now, Settings))
		{
			Score.Skip = EEcoGoalSkip::HeldBackWhileBusy;
			continue;
		}

		// Not searched again while its facts and left-out actions are those it had no plan with;
		// once either changes it is, and a plan found may interrupt.
		const TOptional<EEcoPlanSearchStatus> NoPlan = State.GoalMemory.FindNoPlan(Score.Goal, Request.Current, LeftOutActions);
		if (NoPlan.IsSet())
		{
			Score.PlanStatus = NoPlan;
			Score.Skip = EEcoGoalSkip::NothingChanged;
			continue;
		}

		Request.Goal = State.Planning.Goals[Score.Goal];
		const FEcoPlanResult Result = EcoPlanner::Plan(Request, Scratch);
		Score.PlanStatus = Result.Status;
		if (Result.Status == EEcoPlanSearchStatus::Found)
		{
			// An action that aborts its creature while ending leaves it without a plan, not with the new one.
			if (AbortRunningAction(State, Now, Simulation))
			{
				return;
			}

			Plan.Goal = Score.Goal;
			Plan.HeldUrgency = Score.Urgency;
			Plan.Cursor = FEcoPlanCursor(Result.ActionIndices);

			// Each set the plan's actions use keeps the target chosen for it now; a later selection does not change it.
			// The plan holds no left-out action, so every set it uses has a chosen target.
			Plan.Targets.Init(FEcoTargetHandle(), State.Planning.TargetKinds.Num());
			for (const FEcoActionIndex Action : Result.ActionIndices)
			{
				const int32 Set = State.Planning.ActionTargetKinds[Action];
				if (Set != INDEX_NONE)
				{
					Plan.Targets[Set] = State.TargetSelections[Set].Target;
				}
			}

			State.GoalMemory.CurrentGoal = Score.Goal;
			return;
		}

		// Not a failure: the facts and the chosen targets explain it,
		// so the goal is not discouraged and comes back once either changes.
		// The memory does not hold the distances, and other ones might let a search that ran out of nodes find a plan,
		// so with distance costs that ending is not remembered. The others are the same whatever the costs.
		if (!bHasDistanceCosts || Result.Status != EEcoPlanSearchStatus::NodeLimit)
		{
			State.GoalMemory.RecordNoPlan(Score.Goal, Request.Current, LeftOutActions, Result.Status);
		}
	}

	// No goal above 0 had a plan. A running plan's goal scores 0 only when it is met, as the plan holds its urgency,
	// so a plan still running here has nothing left to reach.
	AbortRunningAction(State, Now, Simulation);
	DropPlan(State);
}

void EcoPlanExecution::Abort(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation)
{
	// Ending the action now would run End inside its own Start, Tick or End;
	// Tick carries the abort out when the call returns.
	if (State.RunningPlan.bInActionCall)
	{
		State.RunningPlan.bAbortDeferred = true;
		return;
	}

	AbortRunningAction(State, Now, Simulation);
	DropPlan(State);
}
