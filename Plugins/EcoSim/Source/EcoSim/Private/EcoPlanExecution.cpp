// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanExecution.h"

#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoGoalSelection.h"

namespace
{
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

	/** Fails the creature's plan for Reason: discourages its goal and asks for a re-score now. */
	void FailPlan(FEcoAgentState& State, const FName Reason, const double Now)
	{
		FEcoRunningPlan& Plan = State.RunningPlan;
		Plan.FailureReason = Reason;
		Plan.Cursor.Fail();
		State.GoalMemory.RecordFailure(Plan.Goal, Now);
		EcoGoals::RequestEvaluation(State, Now);
	}
}

void EcoPlanExecution::Tick(FEcoAgentState& State, const double Now, const float DeltaSeconds)
{
	FEcoRunningPlan& Plan = State.RunningPlan;

	// Loops only while actions finish in this frame, so at most once per action of the plan.
	while (Plan.Cursor.GetProgress() == EEcoPlanProgress::Running)
	{
		const FEcoActionIndex Index = Plan.Cursor.GetCurrentAction();
		const FEcoAction* const Action = State.Definitions.Actions[Index].GetPtr();
		if (!ensureMsgf(Action, TEXT("EcoSim: a plan reached an empty action slot (%d); the planner should never choose it."), Index))
		{
			FailPlan(State, TEXT("MissingAction"), Now);
			return;
		}

		FEcoActionContext Context{ State, Plan.InstanceData, Now };
		FEcoActionResult Result;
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

		if (Result.Status == EEcoActionStatus::Running)
		{
			return;
		}

		const bool bSucceeded = Result.Status == EEcoActionStatus::Succeeded;
		Action->End(Context, bSucceeded ? EEcoActionEnd::Succeeded : EEcoActionEnd::Failed);
		Plan.InstanceData.Reset();
		Plan.bActionStarted = false;

		if (!bSucceeded)
		{
			FailPlan(State, Result.Reason, Now);
			return;
		}

		ApplyEffects(State.Planning.Facts, State.Planning.Actions[Index]);
		Plan.Cursor.Advance();
		if (Plan.Cursor.GetProgress() == EEcoPlanProgress::Completed)
		{
			EcoGoals::RequestEvaluation(State, Now);
		}
	}
}
