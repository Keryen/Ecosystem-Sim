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
	 * agent would plan the same action in a loop.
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

	/** Fails the agent's plan for Reason: records the failure, discourages its goal and asks for a re-score now. */
	void FailPlan(FEcoAgentState& State, const FName Reason, const double Now)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		State.GoalMemory.LastPlanFailure = { .Goal = Plan.Goal, .Action = Plan.Cursor.GetCurrentAction(), .Reason = Reason, .Time = Now };
		Plan.Cursor.Fail();
		State.GoalMemory.RecordFailure(Plan.Goal, Now);
		EcoGoals::RequestEvaluation(State, Now);
	}

	/** Drops the agent's plan and goal; its action must already have ended. */
	void DropPlan(FEcoAgentState& State)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		Plan.Goal = INDEX_NONE;
		Plan.HeldUrgency = 0.f;
		Plan.Cursor = FEcoPlanCursor();
		Plan.ActionCosts.Reset();
		Plan.LeftOutActions.Reset();
		Plan.TargetHandles.Reset();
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
		const TArray<FEcoTargetHandle>& TargetHandles = State.RunningPlan.TargetHandles;
		return TargetHandles.IsValidIndex(Set) ? TargetHandles[Set] : FEcoTargetHandle();
	}

	/** The selection that chose a target for the set of Action's kinds; null if none is chosen or it has no kinds. */
	const FEcoTargetSelection* FindChosenTarget(const FEcoAgentState& State, const FEcoActionIndex Action)
	{
		const int32 Set = State.Planning.ActionTargetKinds[Action];
		const bool bIsChosen = State.TargetSelections.IsValidIndex(Set) && State.TargetSelections[Set].Outcome == EEcoTargetSelectionOutcome::Chosen;
		return bIsChosen ? &State.TargetSelections[Set] : nullptr;
	}

	/**
	 * What the action at Index adds to its Cost now, working on Chosen (null for one with no target kinds).
	 * One below 0 is reported and counts as 0. An action the planner cannot use,
	 * with a Cost of 0 or less or an empty slot, is not asked and adds nothing.
	 */
	float AskExtraCost(const FEcoAgentState& State, const FEcoActionIndex Index, const FEcoTargetSelection* const Chosen, const double Now, const UEcoSimSubsystem* const Simulation)
	{
		const TArray<TInstancedStruct<FEcoAction>>& Actions = State.Definitions.Actions;
		const FEcoAction* const Action = Actions.IsValidIndex(Index) ? Actions[Index].GetPtr() : nullptr;
		const FEcoPlanAction& PlanAction = State.Planning.Actions[Index];
		if (!Action || PlanAction.Cost <= 0.f)
		{
			return 0.f;
		}

		const FEcoActionCostContext Context{ State, Chosen ? Chosen->TargetHandle : FEcoTargetHandle(), Chosen ? Chosen->Distance : 0.0, Simulation, Now };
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

	/**
	 * Ends the running action with How and drops its data. Returns true if the agent was aborted before or during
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

	/** Ends the agent's running action as aborted, as EndAction; returns false at once if no action has started. */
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

	/**
	 * Ends the agent's plan because its current action's target no longer exists: ends the action as aborted if it
	 * had started, and asks for a re-score now. Not a failure: nothing is discouraged, and the agent keeps its goal.
	 */
	void EndPlanForLostTarget(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation)
	{
		const FEcoLostTarget Lost{ .Goal = State.RunningPlan.Goal, .Action = State.RunningPlan.Cursor.GetCurrentAction(), .Time = Now };

		// An action that aborts its agent while ending has already dropped the plan and the goal.
		if (AbortRunningAction(State, Now, Simulation))
		{
			return;
		}

		State.GoalMemory.LastLostTarget = Lost;
		DropPlan(State);

		// Kept through the re-score, so the goal competes with its inertia for another target.
		State.GoalMemory.CurrentGoal = Lost.Goal;
		EcoGoals::RequestEvaluation(State, Now);
	}
}

void EcoPlanExecution::Tick(FEcoAgentState& State, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets)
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

		const FEcoTargetHandle TargetHandle = FindRunningActionTarget(State);
		if (Targets && TargetHandle.IsSet() && !Targets->Find(TargetHandle))
		{
			EndPlanForLostTarget(State, Now, Simulation);
			return;
		}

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
			Plan.TargetChanges = 0;
			Result = Action->Start(Context);
		}

		Plan.bInActionCall = false;

		// The action aborted its own agent, so its result no longer counts: it only ends, as aborted.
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
			// Only when the action blames its target: any other failure would happen at the next target too.
			if (Result.bTargetFailed && TargetHandle.IsSet())
			{
				State.RecordFailedTarget(TargetHandle, Index, Result.Reason, Now);
			}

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

	// An action that needs a target is left out unless the last selection for its kinds chose one. An agent with no
	// target kinds leaves nothing out, so its flags stay empty and allocate nothing.
	// The costs are asked once, here, and serve every goal searched.
	const int32 NumActions = State.Planning.Actions.Num();
	const bool bNeedsTargets = !State.Planning.TargetKinds.IsEmpty();
	TArray<bool> LeftOutActions;
	LeftOutActions.Reserve(bNeedsTargets ? NumActions : 0);
	TArray<float, TInlineAllocator<32>> Costs;
	for (FEcoActionIndex Action = 0; Action < NumActions; ++Action)
	{
		const FEcoTargetSelection* const Chosen = FindChosenTarget(State, Action);
		const bool bIsLeftOut = State.Planning.ActionTargetKinds[Action] != INDEX_NONE && !Chosen;
		if (bNeedsTargets)
		{
			LeftOutActions.Add(bIsLeftOut);
		}

		Costs.Add(State.Planning.Actions[Action].Cost + (bIsLeftOut ? 0.f : AskExtraCost(State, Action, Chosen, Now, Simulation)));
	}

	Request.LeftOutActions = LeftOutActions;
	Request.Costs = Costs;

	// Ranked best first, so the first goal with a plan is the best one the agent can pursue.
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

		// A goal that failed recently may take over a free agent but not interrupt its plan,
		// so a goal that keeps failing cannot restart another forever.
		if (bPlanRunning && State.GoalMemory.IsDiscouraged(Score.Goal, Now, Settings))
		{
			Score.Skip = EEcoGoalSkip::HeldBackWhileBusy;
			continue;
		}

		// Not searched again while nothing that ended its last search without a plan has changed;
		// once something has it is, and a plan found may interrupt.
		const TOptional<EEcoPlanSearchStatus> NoPlan = State.GoalMemory.FindNoPlan(Score.Goal, Request.Current, LeftOutActions, Costs);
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
			// An action that aborts its agent while ending leaves it without a plan, not with the new one.
			if (AbortRunningAction(State, Now, Simulation))
			{
				return;
			}

			Plan.Goal = Score.Goal;
			Plan.HeldUrgency = Score.Urgency;
			Plan.Cursor = FEcoPlanCursor(Result.ActionIndices);

			// What the search used, so a later look at the plan sees why it won.
			Plan.ActionCosts = Costs;
			Plan.LeftOutActions = LeftOutActions;

			// Each set the plan's actions use holds the target chosen for it now;
			// after a later selection, only EcoAgentUpdate::Tick can change it.
			// The plan holds no left-out action, so every set it uses has a chosen target.
			Plan.TargetHandles.Init(FEcoTargetHandle(), State.Planning.TargetKinds.Num());
			for (const FEcoActionIndex Action : Result.ActionIndices)
			{
				const int32 Set = State.Planning.ActionTargetKinds[Action];
				if (Set != INDEX_NONE)
				{
					Plan.TargetHandles[Set] = State.TargetSelections[Set].TargetHandle;
				}
			}

			State.GoalMemory.CurrentGoal = Score.Goal;
			return;
		}

		// Not a failure: the facts, the chosen targets or the costs explain it,
		// so the goal is not discouraged and comes back once they change.
		State.GoalMemory.RecordNoPlan(Score.Goal, Request.Current, LeftOutActions, Costs, Result.Status);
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
