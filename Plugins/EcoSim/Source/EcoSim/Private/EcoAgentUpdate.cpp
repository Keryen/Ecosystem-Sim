// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentUpdate.h"

#include "EcoAgentState.h"
#include "EcoAgentStore.h"
#include "EcoGoalSelection.h"
#include "EcoPlanExecution.h"
#include "EcoSimLog.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AssertionMacros.h"
#include "Targets/EcoTargetList.h"

namespace
{
	/**
	 * How good the target in Context is for the set of target kinds at Set: the priorities that every action of the set
	 * gives it, multiplied. One below 0 is reported and counts as 0. An action the planner cannot use,
	 * with a Cost of 0 or less, is not asked.
	 */
	float AskTargetPriority(const FEcoTargetPriorityContext& Context, const int32 Set)
	{
		const FEcoAgentPlanning& Planning = Context.State.Planning;
		float Priority = 1.f;
		for (FEcoActionIndex Index = 0; Index < Planning.ActionTargetKinds.Num(); ++Index)
		{
			if (Planning.ActionTargetKinds[Index] != Set || Planning.Actions[Index].Cost <= 0.f)
			{
				continue;
			}

			const float ActionPriority = Context.State.Definitions.Actions[Index].Get().GetTargetPriority(Context);
			if (ActionPriority < 0.f)
			{
				const FString Message = FString::Printf(TEXT("EcoSim: action %s gave a target a priority of %g, which counts as 0; a priority cannot be below 0."), *Planning.Actions[Index].DebugName.ToString(), ActionPriority);
				UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
				ensureMsgf(false, TEXT("%s"), *Message);
			}

			Priority *= FMath::Max(ActionPriority, 0.f);
		}

		return Priority;
	}

	/**
	 * Selects a target for each of the creature's sets of kinds, ranked by the actions of the set,
	 * and sets its arrival facts by them; returns true if any set's outcome differs from the last selection.
	 */
	bool SelectTargets(FEcoAgentState& State, const FEcoTargetList& Targets, const double Now, const UEcoSimSubsystem* const Simulation)
	{
		const TArray<FGameplayTagContainer>& Kinds = State.Planning.TargetKinds;
		IEcoLocomotion* const Locomotion = State.Locomotion.Get();
		bool bChanged = State.TargetSelections.Num() != Kinds.Num();
		State.TargetSelections.SetNum(Kinds.Num());
		for (int32 Index = 0; Index < Kinds.Num(); ++Index)
		{
			const auto GetPriority = [&State, Index, Now, Simulation](const FEcoTargetHandle& Handle, const FEcoTarget& Target, const double Distance)
			{
				return AskTargetPriority({ .State = State, .Target = Target, .TargetHandle = Handle, .Distance = Distance, .Simulation = Simulation, .Now = Now }, Index);
			};

			// With no locomotion the creature cannot say where it stands, as a locomotion that cannot would say.
			const FEcoTargetSelection Selection = Locomotion
				? Targets.Select(Kinds[Index], *Locomotion, State.Definitions.SenseRange, GetPriority)
				: FEcoTargetSelection{ .Outcome = EEcoTargetSelectionOutcome::NoLocation, .FailureReason = EcoTargetFailure::NoLocation };
			bChanged |= Selection.Outcome != State.TargetSelections[Index].Outcome;
			State.TargetSelections[Index] = Selection;
		}

		State.UpdateArrivalFacts();
		return bChanged;
	}
}

void EcoAgentUpdate::Tick(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets)
{
	if (State.UpdateSatisfiedFacts(Now))
	{
		EcoGoals::RequestEvaluation(State, Now);
	}

	EcoPlanExecution::Tick(State, Now, DeltaSeconds, Simulation, Targets);

	// While retrying, every kind is selected again at each update,
	// and a changed outcome re-scores now, reusing this selection.
	const bool bRetry = Targets && IsRetryingSelection(State);
	if (bRetry && SelectTargets(State, *Targets, Now, Simulation))
	{
		EcoGoals::RequestEvaluation(State, Now);
	}

	// Before the goals are scored, so that a goal requiring an arrival fact is scored with where the creature is now.
	if (Targets && !bRetry && EcoGoals::IsDue(State, Now))
	{
		SelectTargets(State, *Targets, Now, Simulation);
	}

	if (EcoGoals::UpdateIfDue(State, Now))
	{
		EcoPlanExecution::UpdatePlan(State, Scratch, Now, Simulation);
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

	// Changes the creature's End asks for wait until the outermost
	// removal or loop returns, so its slot never moves under it.
	Store.HoldChanges([&]
	{
		// A creature added during this hold is not found yet,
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
