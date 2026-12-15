// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentUpdate.h"

#include "EcoAgentState.h"
#include "EcoAgentStore.h"
#include "EcoGoalSelection.h"
#include "EcoPlanExecution.h"
#include "Targets/EcoTargetList.h"

namespace
{
	/** Selects a target for each of the creature's kinds; returns true if any kind's outcome differs from the last selection. */
	bool SelectTargets(FEcoAgentState& State, const FEcoTargetList& Targets)
	{
		const TArray<FEcoAgentTargetKind>& Kinds = State.Planning.TargetKinds;
		IEcoLocomotion* const Locomotion = State.Locomotion.Get();
		bool bChanged = State.TargetSelections.Num() != Kinds.Num();
		State.TargetSelections.SetNum(Kinds.Num());
		for (int32 Index = 0; Index < Kinds.Num(); ++Index)
		{
			// With no locomotion the creature cannot say where it stands, as a locomotion that cannot would say.
			FEcoTargetSelection Selection;
			if (!Kinds[Index].bKnown)
			{
				Selection = { .Outcome = EEcoTargetSelectionOutcome::UnknownKind, .FailureReason = EcoTargetFailure::UnknownKind };
			}
			else if (!Locomotion)
			{
				Selection = { .Outcome = EEcoTargetSelectionOutcome::NoLocation, .FailureReason = EcoTargetFailure::NoLocation };
			}
			else
			{
				Selection = Targets.Select(Kinds[Index].Tag, *Locomotion, State.Definitions.SenseRange);
			}

			bChanged |= Selection.Outcome != State.TargetSelections[Index].Outcome;
			State.TargetSelections[Index] = Selection;
		}

		return bChanged;
	}
}

void EcoAgentUpdate::Tick(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets)
{
	if (State.UpdateSatisfiedFacts(Now))
	{
		EcoGoals::RequestEvaluation(State, Now);
	}

	EcoPlanExecution::Tick(State, Now, DeltaSeconds, Simulation);

	// While a kind reads CannotTell (a creature still falling off its NavMesh), every kind is selected again at each
	// update, and a changed outcome re-scores now, reusing this selection. Not for a CannotTell without a reason: the
	// locomotion is broken, and the retry would repeat its warning every frame.
	const bool bRetry = Targets && State.TargetSelections.ContainsByPredicate([](const FEcoTargetSelection& Selection)
	{
		return Selection.Outcome == EEcoTargetSelectionOutcome::CannotTell && Selection.FailureReason != EcoTargetFailure::MissingReason;
	});
	if (bRetry && SelectTargets(State, *Targets))
	{
		EcoGoals::RequestEvaluation(State, Now);
	}

	if (EcoGoals::UpdateIfDue(State, Now))
	{
		if (Targets && !bRetry)
		{
			SelectTargets(State, *Targets);
		}

		EcoPlanExecution::UpdatePlan(State, Scratch, Now, Simulation);
	}
}

bool EcoAgentUpdate::Remove(FEcoAgentStore& Store, const FEcoAgentHandle& Handle, const double Now, UEcoSimSubsystem* const Simulation)
{
	bool bWasFound = false;
	bool bRemoved = false;

	// Changes the creature's End asks for wait until the outermost removal or loop returns, so its slot never moves under it.
	Store.HoldChanges([&]
	{
		// A creature added during this hold is not found yet, so it has no action to end, but Store.Remove still cancels it.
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
