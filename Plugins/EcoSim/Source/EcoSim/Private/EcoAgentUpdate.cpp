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
	 * Returns how good the target at Handle is now for the set of target kinds at Set; 0 if it no longer exists.
	 * The agent must have a location, which is so once it has selected a target.
	 */
	float AskHeldTargetPriority(const FEcoAgentState& State, const FEcoTargetHandle& Handle, const int32 Set, const FEcoTargetList& Targets, const double Now, const UEcoSimSubsystem* const Simulation)
	{
		const TOptional<double> Distance = Targets.Measure(Handle, *State.Location);
		return Distance.IsSet()
			? EcoTargetLookup::AskPriority({ .State = State, .Target = *Targets.Find(Handle), .TargetHandle = Handle, .Distance = *Distance, .Simulation = Simulation, .Now = Now }, Set)
			: 0.f;
	}

	/** True if the target exists and the agent's locomotion does not say it is out of reach. */
	bool CanStillReach(const FEcoAgentState& State, const FEcoTargetHandle& Handle, const FEcoTargetList& Targets)
	{
		const FEcoTarget* const Target = Targets.Find(Handle);
		IEcoLocomotion* const Locomotion = State.Locomotion.Get();
		return Target && Locomotion && Locomotion->CanReach(Target->Location).Result != EEcoReach::Unreachable;
	}

	/**
	 * Changes the targets of the running plan to the ones just selected.
	 * It does so for each set of target kinds whose first action in the plan has not finished and accepts a new target.
	 * Before that action starts, the target always changes. Once it runs, the target changes only
	 * if the new one is better by more than the goal's Target Inertia, which grows with each change,
	 * or if the current one is out of reach. A target that failed recently is worse than any that did not.
	 * The plan's actions stay the same. LastTargetSwitches keeps each change.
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

			// The first action that works on the target decides for the later ones.
			// Once it has finished, the agent is at that target, so they must keep it.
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

				// A target that failed recently is worse than any that did not. Otherwise, priorities decide.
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

	// After the action, which may have moved the agent, so that targets are measured from where it is now.
	State.UpdateLocation();

	// At a re-score, every target is looked for again by the goals that need it. Between re-scores,
	// only while retrying: a changed outcome then makes the re-score due now, and it uses the selections just made.
	if (Targets && EcoGoals::IsDue(State, Now))
	{
		EcoTargetLookup::StartRescore(State, Now);
	}
	else if (Targets && IsRetryingSelection(State) && EcoTargetLookup::LookAgain(State, *Targets, Now, Simulation))
	{
		EcoGoals::RequestEvaluation(State, Now);
	}

	// Before the goals are scored, as it decides whether a failure counts against its goal.
	EcoPlanExecution::ForgiveFailedPlan(State, Scratch, Now, Simulation, Targets);

	if (EcoGoals::UpdateIfDue(State, Now))
	{
		EcoPlanExecution::UpdatePlan(State, Scratch, Now, Simulation, Targets);

		// After UpdatePlan: a new plan already holds the targets just selected, so only a kept plan can change here.
		if (Targets)
		{
			SwitchTargets(State, *Targets, Now, Simulation);

			// After the change of targets, so that a target already replaced does not end the plan.
			EcoPlanExecution::StopPlanOnTheWay(State, Now, Simulation, *Targets);

			// Last, so that only a plan that can still be done is compared, with the targets it keeps.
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

	// What End adds or removes waits until the outermost hold ends, so the agent does not move in memory.
	Store.HoldChanges([&Store, Handle, Now, Simulation, &bWasFound, &bRemoved]
	{
		// An agent added during this hold is not found yet. It has no action to end, and Store.Remove cancels it.
		FEcoAgentState* const State = Store.Find(Handle);
		bWasFound = State != nullptr;
		if (State)
		{
			EcoPlanExecution::Abort(*State, Now, Simulation);
		}

		bRemoved = Store.Remove(Handle);
	});

	// A removal inside this one's End may have removed the agent first. It still existed when this call began.
	return bWasFound || bRemoved;
}
