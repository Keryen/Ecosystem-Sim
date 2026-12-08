// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentUpdate.h"

#include "EcoAgentState.h"
#include "EcoAgentStore.h"
#include "EcoGoalSelection.h"
#include "EcoPlanExecution.h"

void EcoAgentUpdate::Tick(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation)
{
	if (State.UpdateSatisfiedFacts(Now))
	{
		EcoGoals::RequestEvaluation(State, Now);
	}

	EcoPlanExecution::Tick(State, Now, DeltaSeconds, Simulation);

	if (EcoGoals::UpdateIfDue(State, Now))
	{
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
