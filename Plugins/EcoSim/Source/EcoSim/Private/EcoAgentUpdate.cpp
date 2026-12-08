// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentUpdate.h"

#include "EcoAgentState.h"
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
