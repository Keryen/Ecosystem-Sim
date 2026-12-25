// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentUpdate.h"

#include "Containers/ArrayView.h"
#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoAgentStore.h"
#include "EcoGoalSelection.h"
#include "EcoPlanCursor.h"
#include "EcoPlanExecution.h"
#include "Locomotion/EcoLocomotion.h"
#include "Misc/Optional.h"
#include "Targets/EcoTargetList.h"
#include "Targets/EcoTargetLookup.h"

namespace
{
	/**
	 * How good the target at Handle is now for the set of target kinds at Set; 0 if it no longer exists.
	 * The agent must have a location, as one that just selected a target has.
	 */
	float AskHeldTargetPriority(const FEcoAgentState& State, const FEcoTargetHandle& Handle, const int32 Set, const FEcoTargetList& Targets, const double Now, const UEcoSimSubsystem* const Simulation)
	{
		const TOptional<double> Distance = Targets.Measure(Handle, *State.Location);
		return Distance.IsSet()
			? EcoTargetLookup::AskPriority({ .State = State, .Target = *Targets.Find(Handle), .TargetHandle = Handle, .Distance = *Distance, .Simulation = Simulation, .Now = Now }, Set)
			: 0.f;
	}

	/** Whether the target at Handle exists and the agent's locomotion does not say it is out of reach. */
	bool CanStillReach(const FEcoAgentState& State, const FEcoTargetHandle& Handle, const FEcoTargetList& Targets)
	{
		const FEcoTarget* const Target = Targets.Find(Handle);
		IEcoLocomotion* const Locomotion = State.Locomotion.Get();
		return Target && Locomotion && Locomotion->CanReach(Target->Location).Result != EEcoReach::Unreachable;
	}

	/**
	 * Changes the targets of the agent's running plan to the ones just selected, for each set of target kinds whose
	 * first action in the plan has not finished and accepts a new target. Before that action starts it changes freely.
	 * Once it runs, only to a target better by more than the goal's Target Inertia, which grows with each change,
	 * or when it can no longer reach the current one. Before and after, a target that failed recently loses to any
	 * that did not and can still be reached. The plan itself stays. Each change is kept in LastTargetSwitches.
	 */
	void SwitchTargets(FEcoAgentState& State, const FEcoTargetList& Targets, const double Now, const UEcoSimSubsystem* const Simulation)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		if (Plan.Cursor.GetProgress() != EEcoPlanProgress::Running)
		{
			return;
		}

		const TConstArrayView<FEcoActionIndex> Steps = Plan.Cursor.GetActions();
		for (int32 Set = 0; Set < Plan.TargetHandles.Num(); ++Set)
		{
			const FEcoTargetSelection& Selection = State.TargetSelections[Set];
			FEcoTargetHandle& HeldHandle = Plan.TargetHandles[Set];
			if (!HeldHandle.IsSet() || Selection.Outcome != EEcoTargetSelectionOutcome::Chosen || Selection.TargetHandle == HeldHandle)
			{
				continue;
			}

			// The first action to work on the target decides for the later ones. Once it has finished,
			// the agent is where it led, so they must keep that target.
			const int32 FirstStep = Steps.IndexOfByPredicate([&State, Set](const FEcoActionIndex Action) { return State.Planning.ActionTargetKinds[Action] == Set; });
			const int32 CurrentStep = Plan.Cursor.GetStep();
			if (FirstStep < CurrentStep || !State.Definitions.Actions[Steps[FirstStep]].Get().AcceptsNewTarget())
			{
				continue;
			}

			const bool bHeldFailedRecently = State.HasFailedRecently(HeldHandle);
			const float HeldPriority = AskHeldTargetPriority(State, HeldHandle, Set, Targets, Now, Simulation);
			FEcoTargetSwitch Switch{ .OldTargetHandle = HeldHandle, .NewTargetHandle = Selection.TargetHandle, .OldPriority = HeldPriority, .NewPriority = Selection.Priority, .Time = Now };
			const bool bHasStarted = FirstStep == CurrentStep && Plan.bActionStarted;
			if (bHasStarted)
			{
				// Twice the goal's inertia after one change, three times after two.
				const float Inertia = State.Definitions.Goals[Plan.Goal].TargetInertia * (1 + Plan.TargetChanges);

				// A target that failed recently is worse than any that did not;
				// priorities decide only when both did or neither did.
				const bool bPrioritiesDecide = Selection.bFailedRecently == bHeldFailedRecently;
				const bool bIsClearlyBetter = bPrioritiesDecide ? Selection.Priority > Inertia * HeldPriority : bHeldFailedRecently;
				if (bIsClearlyBetter)
				{
					++Plan.TargetChanges;
					Switch.Reason = bPrioritiesDecide ? EEcoTargetSwitchReason::Better : EEcoTargetSwitchReason::OldFailedRecently;
					Switch.Inertia = bPrioritiesDecide ? Inertia : 0.f;
				}
				else if (CanStillReach(State, HeldHandle, Targets))
				{
					continue;
				}
				else
				{
					Switch.Reason = EEcoTargetSwitchReason::OldOutOfReach;
				}
			}
			else if (Selection.bFailedRecently && !bHeldFailedRecently && CanStillReach(State, HeldHandle, Targets))
			{
				continue;
			}
			else
			{
				Switch.Reason = EEcoTargetSwitchReason::NotStarted;
			}

			HeldHandle = Selection.TargetHandle;
			State.LastTargetSwitches[Set] = Switch;
		}
	}
}

void EcoAgentUpdate::Tick(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets)
{
	if (State.RefuseOutsideHold(TEXT("EcoAgentUpdate::Tick")))
	{
		return;
	}

	if (State.UpdateSatisfiedFacts(Now))
	{
		EcoGoals::RequestEvaluation(State, Now);
	}

	EcoPlanExecution::Tick(State, Now, DeltaSeconds, Simulation, Targets);

	// After the action, which may have moved the agent, so targets are measured from where it is now.
	State.UpdateLocation();

	// Every target is looked for afresh at a re-score, by the goals that need one.
	// Between re-scores, a changed outcome while retrying re-scores now, reusing the selections just made.
	if (Targets && EcoGoals::IsDue(State, Now))
	{
		EcoTargetLookup::StartRescore(State, Now);
	}
	else if (Targets && IsRetryingSelection(State) && EcoTargetLookup::LookAgain(State, *Targets, Now, Simulation))
	{
		EcoGoals::RequestEvaluation(State, Now);
	}

	// Before the goals are scored, as it decides whether a failure counts against its goal.
	EcoPlanExecution::ForgiveFailedTarget(State, Scratch, Now, Simulation, Targets);

	if (EcoGoals::UpdateIfDue(State, Now))
	{
		EcoPlanExecution::UpdatePlan(State, Scratch, Now, Simulation, Targets);

		// After the plan is settled: a new one already holds the targets just selected, so only a kept one can change.
		if (Targets)
		{
			SwitchTargets(State, *Targets, Now, Simulation);

			// With the targets it keeps, so a target another one replaced does not end the plan.
			EcoPlanExecution::StopPlanOnTheWay(State, Now, Simulation, *Targets);

			// Last, so only a plan that can still be done is compared, with the targets it keeps.
			EcoPlanExecution::ChangeToCheaperPlan(State, Scratch, Now, Simulation, *Targets);
		}
	}
}

bool EcoAgentUpdate::IsRetryingSelection(const FEcoAgentState& State)
{
	return State.TargetSelections.ContainsByPredicate([](const FEcoTargetSelection& Selection)
	{
		return Selection.Outcome == EEcoTargetSelectionOutcome::CannotTell && Selection.FailureReason != EcoTargetFailure::MissingReason;
	});
}

bool EcoAgentUpdate::Remove(FEcoAgentStore& Store, const FEcoAgentHandle Handle, const double Now, UEcoSimSubsystem* const Simulation)
{
	bool bWasFound = false;
	bool bRemoved = false;

	// Changes the agent's End asks for wait until the outermost
	// removal or loop returns, so its slot never moves under it.
	Store.HoldChanges([&Store, Handle, Now, Simulation, &bWasFound, &bRemoved]
	{
		// An agent added during this hold is not found yet,
		// so it has no action to end, but Store.Remove still cancels it.
		FEcoAgentState* const State = Store.Find(Handle);
		bWasFound = State != nullptr;
		if (State)
		{
			EcoPlanExecution::Abort(*State, Now, Simulation);
		}

		bRemoved = Store.Remove(Handle);
	});

	// A removal nested in this one's End may have removed it first; it was still alive when this call began.
	return bWasFound || bRemoved;
}
