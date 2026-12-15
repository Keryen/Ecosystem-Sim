// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentDebug.h"
#include "EcoAgentState.h"
#include "Locomotion/EcoLocomotion.h"
#include "Math/UnrealMathUtility.h"
#include "Serialization/Archive.h"

namespace
{
	/** The goal's tag name, or its place in the list when it has no tag. */
	FString GetGoalName(const FEcoAgentState& State, const int32 Goal)
	{
		const FEcoGoalDefinition* const Definition = State.Definitions.Goals.IsValidIndex(Goal) ? &State.Definitions.Goals[Goal] : nullptr;
		return Definition && Definition->Tag.IsValid() ? Definition->Tag.ToString() : FString::Printf(TEXT("(goal %d, no tag)"), Goal);
	}

	/** The action's name as the planner knows it, or its place in the list when there is no such action. */
	FString GetActionName(const FEcoAgentState& State, const FEcoActionIndex Action)
	{
		return State.Planning.Actions.IsValidIndex(Action) ? State.Planning.Actions[Action].DebugName.ToString() : FString::Printf(TEXT("(missing action %d)"), Action);
	}

	/** How planning went for the goal at the last decision, in words; empty if it was never reached. */
	FString DescribePlanning(const FEcoGoalScore& Score, const FEcoRunningPlan& Plan)
	{
		const bool bNothingChanged = Score.Skip == EEcoGoalSkip::NothingChanged;
		if (Score.PlanStatus == EEcoPlanSearchStatus::Found)
		{
			return TEXT("plan found");
		}

		if (Score.PlanStatus == EEcoPlanSearchStatus::NoPlan)
		{
			return bNothingChanged ? TEXT("no plan; nothing changed, not searched again") : TEXT("no plan");
		}

		if (Score.PlanStatus == EEcoPlanSearchStatus::BudgetExhausted)
		{
			return bNothingChanged ? TEXT("search ran out of budget; nothing changed, not searched again") : TEXT("search ran out of budget");
		}

		if (Score.Skip == EEcoGoalSkip::WaitingToRetry)
		{
			return TEXT("failed; waits one re-score before retrying");
		}

		if (Score.Skip == EEcoGoalSkip::HeldBackWhileBusy)
		{
			return TEXT("failed recently; may not interrupt the running plan");
		}

		const bool bIsRunningPlansGoal = Score.Goal == Plan.Goal && Plan.Cursor.GetProgress() == EEcoPlanProgress::Running;
		return bIsRunningPlansGoal ? TEXT("following its plan") : TEXT("");
	}

	/** Why a creature with no running plan has none, in words. */
	FString DescribeNoPlan(const FEcoAgentState& State)
	{
		if (State.Definitions.Goals.IsEmpty())
		{
			return TEXT("the creature has no goals");
		}

		// Every re-score ranks every goal, so an empty ranking means the first re-score, staggered after creation, has not come yet.
		const TArray<FEcoGoalScore>& Ranked = State.LastEvaluation.Ranked;
		if (Ranked.IsEmpty())
		{
			return TEXT("goals not scored yet");
		}

		const bool bAnyGoalScores = Ranked.ContainsByPredicate([](const FEcoGoalScore& Score) { return Score.Score > 0.f; });
		return bAnyGoalScores ? TEXT("no goal above 0 has a plan") : TEXT("no goal scores above 0");
	}
}

FEcoAgentDebugInfo EcoDebug::DescribeAgent(const FEcoAgentState& State, const double Now)
{
	FEcoAgentDebugInfo Info;

	Info.Needs.Reserve(State.Definitions.Needs.Num());
	for (const FEcoNeedDefinition& Definition : State.Definitions.Needs)
	{
		const FEcoNeedState* const Need = State.FindNeed(Definition.Tag);
		const float Value = Need ? Need->GetValue(Now) : 0.f;
		Info.Needs.Add({ Definition.Tag.ToString(), Value, Definition.GetUrgency(Value) });
	}

	Info.Goals.Reserve(State.LastEvaluation.Ranked.Num());
	for (const FEcoGoalScore& Score : State.LastEvaluation.Ranked)
	{
		FEcoGoalDebugLine& Line = Info.Goals.AddDefaulted_GetRef();
		const FEcoGoalDefinition* const Goal = State.Definitions.Goals.IsValidIndex(Score.Goal) ? &State.Definitions.Goals[Score.Goal] : nullptr;
		Line.Name = GetGoalName(State, Score.Goal);
		Line.NeedName = Goal && Goal->Need.IsValid() ? Goal->Need.ToString() : FString(TEXT("(fallback)"));
		Line.Urgency = Score.Urgency;
		Line.Weight = Score.Weight;
		Line.Inertia = Score.Inertia;
		Line.Discouragement = Score.Discouragement;
		Line.Score = Score.Score;
		Line.bIsCurrent = Score.Goal == State.GoalMemory.CurrentGoal;
		Line.bIsMet = Score.bIsMet;
		Line.Planning = DescribePlanning(Score, State.RunningPlan);
	}

	Info.SecondsToNextEvaluation = FMath::Max(State.NextEvaluationTime - Now, 0.0);

	const FEcoRunningPlan& Plan = State.RunningPlan;
	if (Plan.Cursor.GetProgress() == EEcoPlanProgress::Running)
	{
		Info.PlanGoal = GetGoalName(State, Plan.Goal);
		for (const FEcoActionIndex Action : Plan.Cursor.GetActions())
		{
			Info.PlanSteps.Add(GetActionName(State, Action));
		}

		Info.CurrentStep = Plan.Cursor.GetStep();
	}
	else
	{
		Info.NoPlanReason = DescribeNoPlan(State);
	}

	const IEcoLocomotion* const Locomotion = State.Locomotion.Get();
	const FEcoMoveId Move = Locomotion ? Locomotion->GetLatestMove() : FEcoMoveId();
	Info.MoveId = Move.Value;
	if (!Locomotion)
	{
		Info.MoveStatus = TEXT("no locomotion");
	}
	else if (!Move.IsValid())
	{
		Info.MoveStatus = TEXT("none yet");
	}
	else
	{
		const FEcoMoveStatus Status = Locomotion->GetStatus(Move);
		switch (Status.State)
		{
		case EEcoMoveState::Moving:
			Info.MoveStatus = TEXT("Moving");
			break;
		case EEcoMoveState::Arrived:
			Info.MoveStatus = TEXT("Arrived");
			break;
		case EEcoMoveState::Failed:
			Info.MoveStatus = FString::Printf(TEXT("Failed, %s"), *Status.FailureReason.ToString());
			break;
		}
	}

	const FEcoPlanFailure& Failure = State.GoalMemory.LastPlanFailure;
	if (Failure.Goal != INDEX_NONE)
	{
		Info.FailedGoal = GetGoalName(State, Failure.Goal);
		Info.FailedAction = GetActionName(State, Failure.Action);
		Info.FailureReason = Failure.Reason.ToString();
		Info.SecondsSinceFailure = FMath::Max(Now - Failure.Time, 0.0);
	}

	return Info;
}

FArchive& operator<<(FArchive& Ar, FEcoNeedDebugLine& Line)
{
	return Ar << Line.Name << Line.Value << Line.Urgency;
}

FArchive& operator<<(FArchive& Ar, FEcoGoalDebugLine& Line)
{
	return Ar << Line.Name << Line.NeedName << Line.Urgency << Line.Weight << Line.Inertia << Line.Discouragement << Line.Score << Line.bIsCurrent << Line.bIsMet << Line.Planning;
}

FArchive& operator<<(FArchive& Ar, FEcoAgentDebugInfo& Info)
{
	Ar << Info.Needs << Info.Goals << Info.SecondsToNextEvaluation;
	Ar << Info.PlanGoal << Info.PlanSteps << Info.CurrentStep << Info.NoPlanReason;
	Ar << Info.MoveId << Info.MoveStatus;
	return Ar << Info.FailedGoal << Info.FailedAction << Info.FailureReason << Info.SecondsSinceFailure;
}
