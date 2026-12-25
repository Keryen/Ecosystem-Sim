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

	/**
	 * Fails the agent's plan for Reason: records the failure, discourages its goal and asks for a re-score now.
	 * BlamedTargetHandle is the target the action blamed, or a default handle.
	 */
	void FailPlan(FEcoAgentState& State, const FName Reason, const FEcoTargetHandle& BlamedTargetHandle, const double Now)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		State.GoalMemory.LastPlanFailure = { .Goal = Plan.Goal, .Action = Plan.Cursor.GetCurrentAction(), .Reason = Reason, .Time = Now, .BlamedTargetHandle = BlamedTargetHandle };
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
		Plan.FailedTargetActions.Reset();
		Plan.TiedGoals.Reset();
		Plan.TargetHandles.Reset();
		Plan.bAbortDeferred = false;
		State.GoalMemory.CurrentGoal = INDEX_NONE;
	}

	/** The target the plan holds for the set of Action's kinds; a default handle for an action with no set. */
	FEcoTargetHandle FindHeldTarget(const FEcoAgentState& State, const FEcoActionIndex Action)
	{
		const TArray<int32>& ActionSets = State.Planning.ActionTargetKinds;
		const int32 Set = ActionSets.IsValidIndex(Action) ? ActionSets[Action] : INDEX_NONE;
		const TArray<FEcoTargetHandle>& TargetHandles = State.RunningPlan.TargetHandles;
		return TargetHandles.IsValidIndex(Set) ? TargetHandles[Set] : FEcoTargetHandle();
	}

	/** The target a search plans with for one set of target kinds, and how far the agent is from it. */
	struct FSetTarget
	{
		/** A default handle with no target. */
		FEcoTargetHandle TargetHandle;

		/** In centimetres, in a straight line; 0 with no target. */
		double Distance = 0.0;
	};

	/** One per set of the agent's target kinds, at the same index. */
	using FSetTargets = TArray<FSetTarget, TInlineAllocator<8>>;

	/** The target the last selection chose for each set of the agent's target kinds. */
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
	 * What the action at Index adds to its Cost now, working on Target (a default one for an action with no kinds).
	 * One below 0 is reported and counts as 0. An action the planner cannot use,
	 * with a Cost of 0 or less or an empty slot, is not asked and adds nothing.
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

	/** What a search is given about the agent's actions. Filled in for one goal at a time, before its search. */
	struct FSearchInputs
	{
		/** The target each set of target kinds is planned with. */
		FSetTargets Targets;

		/** True for each action left out for want of a target; empty for an agent with no target kinds. */
		TArray<bool> LeftOutActions;

		/** True for each of those left out because its target failed recently; empty if none was. */
		TArray<bool> FailedTargetActions;

		/** What each action costs now: its Cost plus what it adds; the Cost alone for one not asked. */
		TArray<float, TInlineAllocator<32>> Costs;

		/** True for each action asked what it adds, so two goals that use it ask once. */
		TArray<bool, TInlineAllocator<32>> AskedActions;
	};

	/** Inputs before any goal: no targets, nothing left out, and each action costs its Cost. */
	FSearchInputs MakeSearchInputs(const FEcoAgentState& State)
	{
		// An agent with no target kinds leaves nothing out, so its flags stay empty and allocate nothing.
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

	/** Leaves out each action of Means that needs a target and has none in Inputs. */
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

	/** Adds to Inputs what each action of Means adds to its Cost now; one left out or asked before is not asked. */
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

	/** Whether the target of any set Means can use failed recently. */
	bool HasFailedTarget(const FEcoAgentState& State, const FEcoGoalMeans& Means, const FSetTargets& Targets)
	{
		return Means.TargetKinds.ContainsByPredicate([&State, &Targets](const int32 Set) { return State.HasFailedRecently(Targets[Set].TargetHandle); });
	}

	/** Inputs without the targets that failed recently: the actions of Means that would work on one are left out. */
	FSearchInputs LeaveOutFailedTargets(const FEcoAgentState& State, const FEcoGoalMeans& Means, FSearchInputs Inputs)
	{
		for (FEcoActionIndex Action = 0; Action < State.Planning.Actions.Num(); ++Action)
		{
			const int32 Set = State.Planning.ActionTargetKinds[Action];
			if (Means.Actions[Action] && Set != INDEX_NONE && State.HasFailedRecently(Inputs.Targets[Set].TargetHandle))
			{
				Inputs.LeftOutActions[Action] = true;

				// Sized at the first one, so the usual case, with none, allocates nothing.
				Inputs.FailedTargetActions.SetNumZeroed(State.Planning.Actions.Num());
				Inputs.FailedTargetActions[Action] = true;
			}
		}

		return Inputs;
	}

	/** A search from the agent's facts now, without its goal. Inputs must outlive the request. */
	FEcoPlanRequest MakeRequest(const FEcoAgentState& State, const FSearchInputs& Inputs)
	{
		FEcoPlanRequest Request;
		Request.Current = State.Planning.Facts;
		Request.Actions = State.Planning.Actions;
		Request.LeftOutActions = Inputs.LeftOutActions;
		Request.Costs = Inputs.Costs;
		return Request;
	}

	/** The best plan found so far, while the goals tied with its own are still searched. */
	struct FBestPlan
	{
		/** The goal it serves, as an index into the agent's goal definitions. */
		int32 Goal = INDEX_NONE;

		/** That goal's urgency at this re-score. */
		float Urgency = 0.f;

		/** Its actions, in order. */
		FEcoPlanActionIndices Actions;

		/** What they cost in all. */
		float Cost = 0.f;

		/** What its search was given. A copy, as the next goal's search changes the one it was made with. */
		FSearchInputs Inputs;
	};

	/** Makes Actions, found with Inputs, the agent's plan for Goal. Its old action must already have ended. */
	void FollowPlan(FEcoAgentState& State, const int32 Goal, const FEcoPlanActionIndices& Actions, const FSearchInputs& Inputs)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		Plan.Goal = Goal;
		Plan.Cursor = FEcoPlanCursor(Actions);
		Plan.TargetChanges = 0;

		// What the search used, so a later look at the plan sees why it won.
		Plan.ActionCosts = Inputs.Costs;
		Plan.LeftOutActions = Inputs.LeftOutActions;
		Plan.FailedTargetActions = Inputs.FailedTargetActions;
		Plan.TiedGoals.Reset();

		// Each set the plan's actions use holds the target it was planned with;
		// after a later selection, only EcoAgentUpdate::Tick can change it.
		// The plan holds no left-out action, so every set it uses has a target.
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
	 * Ends the running action with How and drops its data. Returns true if the agent was aborted before or during
	 * End; its plan is then dropped and the caller must ignore the action's result.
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

	/** The running plan's actions that have not finished, in order, the current one first. */
	TConstArrayView<FEcoActionIndex> GetStepsLeft(const FEcoRunningPlan& Plan)
	{
		return Plan.Cursor.GetActions().RightChop(Plan.Cursor.GetStep());
	}

	/**
	 * Why Steps can no longer all be done; unset if they can.
	 * They are the running plan's current action and any that follow it. Each needs the target the plan holds for it
	 * to exist, and its preconditions to hold when its turn comes.
	 * An action already started is not asked for its preconditions again. Arrival facts are asked of none:
	 * they are about the targets last chosen, not the ones held, and a walk can end slightly short of its target.
	 * With no Targets, no target is looked up.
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
	 * Ends the agent's plan because of Stopped: ends its action as aborted if it had started, and asks for a re-score
	 * now. Not a failure: nothing is discouraged, and the agent keeps its goal. A target that is gone also ends the
	 * goal's row of failures.
	 */
	void StopPlan(FEcoAgentState& State, const FEcoStoppedPlan& Stopped, const double Now, UEcoSimSubsystem* const Simulation)
	{
		// An action that aborts its agent while ending has already dropped the plan and the goal.
		if (AbortRunningAction(State, Now, Simulation))
		{
			return;
		}

		State.GoalMemory.LastStoppedPlan = Stopped;
		if (Stopped.LostTargetAction != INDEX_NONE)
		{
			// An agent that uses its targets up one after another has not been failing since its first failure.
			State.GoalMemory.EndFailureRow(Stopped.Goal);
		}

		DropPlan(State);

		// Kept through the re-score, so the goal competes with its inertia for another plan.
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
			FailPlan(State, TEXT("MissingAction"), FEcoTargetHandle(), Now);
			return;
		}

		// Before an action starts, everything left is checked, so none starts that leads nowhere.
		// Once it runs, it only needs its own target and finishes whatever else changes.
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
			const FEcoTargetHandle BlamedTargetHandle = Result.bTargetFailed ? TargetHandle : FEcoTargetHandle();
			if (BlamedTargetHandle.IsSet())
			{
				State.RecordFailedTarget(BlamedTargetHandle, Index, Result.Reason, Now);
			}

			FailPlan(State, Result.Reason, BlamedTargetHandle, Now);
			return;
		}

		EcoPlanner::ApplyEffects(State.Planning.Facts, PlanAction);
		Plan.Cursor.Advance();
		Plan.TargetChanges = 0;
		if (Plan.Cursor.GetProgress() == EEcoPlanProgress::Completed)
		{
			EcoGoals::RequestEvaluation(State, Now);
		}
	}
}

void EcoPlanExecution::ForgiveFailedTarget(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets)
{
	// The failed plan is still the agent's only in the update of its failure, until UpdatePlan replaces or drops it.
	const FEcoRunningPlan& Plan = State.RunningPlan;
	if (Plan.Cursor.GetProgress() != EEcoPlanProgress::Failed || !State.GoalMemory.LastPlanFailure.BlamedTargetHandle.IsSet())
	{
		return;
	}

	// Once the first target of the row is forgotten it counts as untried again,
	// so without this limit a goal whose targets are all blocked would interrupt every other plan forever.
	if (State.GoalMemory.GetSecondsFailing(Plan.Goal, Now) >= State.Definitions.FailedTargetSeconds)
	{
		return;
	}

	const FEcoGoalMeans& Means = State.Planning.GoalMeans[Plan.Goal];
	EcoTargetLookup::LookFor(State, Means.TargetKinds, Targets, Now, Simulation);

	// While the locomotion cannot tell what is within reach, there may be another target.
	if (Means.TargetKinds.ContainsByPredicate([&State](const int32 Set) { return State.TargetSelections[Set].Outcome == EEcoTargetSelectionOutcome::CannotTell; }))
	{
		State.GoalMemory.LiftDiscouragement(Plan.Goal);
		return;
	}

	// Only whether there is a plan matters, not what it costs, so no action is asked what it adds.
	FSearchInputs Inputs = MakeSearchInputs(State);
	Inputs.Targets = FindChosenTargets(State);
	LeaveOutWithoutTarget(State, Means, Inputs);
	Inputs = LeaveOutFailedTargets(State, Means, MoveTemp(Inputs));
	FEcoPlanRequest Request = MakeRequest(State, Inputs);
	Request.Goal = State.Planning.Goals[Plan.Goal];
	if (EcoPlanner::Plan(Request, Scratch).Status == EEcoPlanSearchStatus::Found)
	{
		// Each failed target is remembered, so without a wait the goal still tries each one only once.
		State.GoalMemory.LiftDiscouragement(Plan.Goal);
		State.GoalMemory.LiftRetryWait(Plan.Goal);
	}
}

void EcoPlanExecution::UpdatePlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets)
{
	if (State.RefuseOutsideHold(TEXT("EcoPlanExecution::UpdatePlan")))
	{
		return;
	}

	// However a goal came to be met, its failures before no longer count as in a row with later ones.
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

	// A plan whose goal is already met has nothing left to reach, so it holds back no goal that failed.
	const bool bPlanRunning = Plan.Cursor.GetProgress() == EEcoPlanProgress::Running && !bIsPlansGoalMet;

	// Kept from goal to goal, so an action that several can use is asked its cost once.
	FSearchInputs Inputs = MakeSearchInputs(State);

	// Ranked best first, so the first goal with a plan is the best one the agent can pursue.
	// The goals that score at least TiedScore tie with it, and the one whose plan costs least is followed.
	TOptional<FBestPlan> BestPlan;
	TArray<FEcoTiedGoal, TInlineAllocator<4>> GoalsWithPlan;
	float TiedScore = 0.f;
	for (FEcoGoalScore& Score : State.LastEvaluation.Ranked)
	{
		if (Score.Score <= 0.f || Score.Score < TiedScore)
		{
			break;
		}

		// The plan already followed. Once a better goal has a plan it is left, for one of the goals ranked above it.
		// Otherwise it stays, without re-planning or restarting its action.
		// Its targets are looked for, as the caller may change the plan to a better one.
		const FEcoGoalMeans& Means = State.Planning.GoalMeans[Score.Goal];
		if (bPlanRunning && Score.Goal == Plan.Goal)
		{
			if (BestPlan.IsSet())
			{
				break;
			}

			EcoTargetLookup::LookFor(State, Means.TargetKinds, Targets, Now, Simulation);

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

		// An action that needs a target is left out unless one was chosen for its kinds.
		EcoTargetLookup::LookFor(State, Means.TargetKinds, Targets, Now, Simulation);
		Inputs.Targets = FindChosenTargets(State);
		LeaveOutWithoutTarget(State, Means, Inputs);
		AskExtraCosts(State, Means, Now, Simulation, Inputs);

		// Not searched again while nothing it can use has changed since its last search without a plan;
		// once something has it is, and a plan found may interrupt.
		const TOptional<EEcoPlanSearchStatus> NoPlan = State.GoalMemory.FindNoPlan(Score.Goal, Means, State.Planning.Facts, Inputs.LeftOutActions, Inputs.Costs);
		if (NoPlan.IsSet())
		{
			Score.PlanStatus = NoPlan;
			Score.Skip = EEcoGoalSkip::NothingChanged;
			continue;
		}

		// Searched without the targets that failed recently, and with them only if that finds no plan.
		const bool bHasFailedTarget = HasFailedTarget(State, Means, Inputs.Targets);
		const FSearchInputs InputsNotFailed = bHasFailedTarget ? LeaveOutFailedTargets(State, Means, Inputs) : FSearchInputs();
		TArray<const FSearchInputs*, TInlineAllocator<2>> Searches;
		if (bHasFailedTarget)
		{
			Searches.Add(&InputsNotFailed);
		}

		Searches.Add(&Inputs);
		for (const FSearchInputs* const Search : Searches)
		{
			FEcoPlanRequest Request = MakeRequest(State, *Search);
			Request.Goal = State.Planning.Goals[Score.Goal];
			const FEcoPlanResult Result = EcoPlanner::Plan(Request, Scratch);
			Score.PlanStatus = Result.Status;
			if (Result.Status != EEcoPlanSearchStatus::Found)
			{
				continue;
			}

			// Without a margin nothing ties, not even an equal score.
			if (!BestPlan.IsSet())
			{
				TiedScore = Settings.NearTieMargin > 0.f ? Score.Score * (1.f - Settings.NearTieMargin) : TNumericLimits<float>::Max();
			}

			GoalsWithPlan.Add({ .Goal = Score.Goal, .Cost = Result.TotalCost });

			// Plans that cost the same leave the better goal's.
			if (!BestPlan.IsSet() || Result.TotalCost < BestPlan->Cost)
			{
				BestPlan = FBestPlan{ .Goal = Score.Goal, .Urgency = Score.Urgency, .Actions = Result.ActionIndices, .Cost = Result.TotalCost, .Inputs = *Search };
			}

			break;
		}

		// Not a failure: the facts, the chosen targets or the costs explain it,
		// so the goal is not discouraged and comes back once they change.
		if (Score.PlanStatus != EEcoPlanSearchStatus::Found)
		{
			State.GoalMemory.RecordNoPlan(Score.Goal, State.Planning.Facts, Inputs.LeftOutActions, Inputs.Costs, *Score.PlanStatus);
		}
	}

	// An action that aborts its agent while ending leaves it without a plan, not with the new one.
	// With no new one, no goal above 0 had a plan. A running plan's goal scores 0 only when it is met,
	// as the plan holds its urgency, so a plan still running here has nothing left to reach.
	if (AbortRunningAction(State, Now, Simulation) || !BestPlan.IsSet())
	{
		DropPlan(State);
		return;
	}

	FollowPlan(State, BestPlan->Goal, BestPlan->Actions, BestPlan->Inputs);
	Plan.HeldUrgency = BestPlan->Urgency;
	State.GoalMemory.CurrentGoal = BestPlan->Goal;

	// Once a goal has a plan only those tied with it are planned, so every other plan found lost a tie.
	for (const FEcoTiedGoal& Found : GoalsWithPlan)
	{
		if (Found.Goal != BestPlan->Goal)
		{
			Plan.TiedGoals.Add(Found);
		}
	}
}

void EcoPlanExecution::StopPlanOnTheWay(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList& Targets)
{
	if (State.RefuseOutsideHold(TEXT("EcoPlanExecution::StopPlanOnTheWay")))
	{
		return;
	}

	// A plan just made is left to Tick, which checks it before its first action starts:
	// ending the old action may have changed what the new plan relies on.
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

	// A plan just made has started no action yet, so it is not searched again.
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
	bool bHoldsFailedTarget = false;

	// The rest of the plan is measured to the targets it holds. The search plans with them too,
	// so another target of the same kinds cannot win here: SwitchTargets decides that, by priority.
	// The agent's arrival facts are about the targets last chosen, so the search gets its own about the ones held.
	FEcoWorldState Facts = State.Planning.Facts;
	const IEcoLocomotion* const Locomotion = State.Locomotion.Get();
	const FEcoPlanAction& RunningAction = State.Planning.Actions[Plan.Cursor.GetCurrentAction()];
	const TConstArrayView<FEcoActionIndex> StepsLeft = GetStepsLeft(Plan);
	for (const FEcoActionIndex Action : StepsLeft)
	{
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
		bHoldsFailedTarget |= State.HasFailedRecently(HeldHandle);
		for (const FEcoArrivalFact& Arrival : State.Planning.ArrivalFacts)
		{
			if (Arrival.TargetKinds == Set)
			{
				// The running action has not arrived until it says so by finishing.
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

	// No plan is left for one that uses a target that failed recently.
	Inputs = LeaveOutFailedTargets(State, Means, MoveTemp(Inputs));

	FEcoPlanRequest Request = MakeRequest(State, Inputs);
	Request.Current = Facts;
	Request.Goal = State.Planning.Goals[Plan.Goal];
	const FEcoPlanResult Result = EcoPlanner::Plan(Request, Scratch);

	// The search adds the costs in another order, so the same steps can come out cheaper by a rounding error.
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

	// A rest that uses a target that failed recently is worse than any plan that does not, whatever they cost.
	if (!bHoldsFailedTarget && Result.TotalCost >= CostLeft - Margin)
	{
		Comparison.Outcome = EEcoPlanComparisonOutcome::NotClearlyCheaper;
		return;
	}

	// An action that aborts its agent while ending leaves it without a plan, not with the new one.
	if (AbortRunningAction(State, Now, Simulation))
	{
		return;
	}

	const int32 Changes = Plan.TargetChanges + 1;
	FollowPlan(State, Plan.Goal, Result.ActionIndices, Inputs);
	Plan.TargetChanges = Changes;
	Comparison.Outcome = bHoldsFailedTarget ? EEcoPlanComparisonOutcome::ChangedForFailedTarget : EEcoPlanComparisonOutcome::ChangedForCheaper;
	State.LastCheaperPlan = Comparison;
}

void EcoPlanExecution::Abort(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation)
{
	if (State.RefuseOutsideHold(TEXT("EcoPlanExecution::Abort")))
	{
		return;
	}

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
