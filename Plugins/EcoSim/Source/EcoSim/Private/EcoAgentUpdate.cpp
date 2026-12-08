// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentUpdate.h"

#include "EcoAgentState.h"
#include "EcoAgentStore.h"
#include "EcoGoalSelection.h"
#include "EcoPlanExecution.h"

void EcoAgentUpdate::Tick(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const float DeltaSeconds)
{
	if (State.UpdateSatisfiedFacts(Now))
	{
		EcoGoals::RequestEvaluation(State, Now);
	}

	EcoPlanExecution::Tick(State, Now, DeltaSeconds);

	if (EcoGoals::UpdateIfDue(State, Now))
	{
		EcoPlanExecution::UpdatePlan(State, Scratch, Now);
	}
}

bool EcoAgentUpdate::Remove(FEcoAgentStore& Store, const FEcoAgentHandle& Handle, const double Now)
{
	// A creature added during this loop is not found yet, so it has no action to end, but Store.Remove still cancels it.
	if (FEcoAgentState* const State = Store.Find(Handle))
	{
		// Outside the loop only a removal aborts a creature, so one inside an action call is already being removed: its
		// End is running and the outer removal frees the slot once End returns. Freeing it now would destroy the action mid-call.
		if (State->RunningPlan.bInActionCall && !Store.IsIterating())
		{
			return false;
		}

		EcoPlanExecution::Abort(*State, Now);
	}

	return Store.Remove(Handle);
}
