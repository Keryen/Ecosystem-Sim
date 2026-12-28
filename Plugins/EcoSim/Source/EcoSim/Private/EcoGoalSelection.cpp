// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoGoalSelection.h"

#include "EcoAgentState.h"
#include "EcoGoalDefinition.h"
#include "Math/UnrealMathUtility.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoGoalSelection)

namespace
{
	/**
	 * True if the goal requires at least one fact and the agent believes all of them.
	 * False for a goal that planning does not know.
	 */
	bool IsMet(const FEcoAgentPlanning& Planning, const int32 Goal)
	{
		if (!Planning.Goals.IsValidIndex(Goal))
		{
			return false;
		}

		const TArray<FEcoFactId>& Required = Planning.Goals[Goal].RequiredTrue;
		return !Required.IsEmpty() && !Required.ContainsByPredicate([&Planning](const FEcoFactId Fact) { return !Planning.Facts.Get(Fact); });
	}
}

void FEcoGoalMemory::RecordFailure(const int32 Goal, const double Now)
{
	if (Goal < 0)
	{
		return;
	}

	if (LastFailures.Num() <= Goal)
	{
		LastFailures.SetNum(Goal + 1);
	}

	FGoalFailure& Failure = LastFailures[Goal];
	const double RowStart = Failure.bDiscourages ? Now : Failure.RowStart;
	Failure = { .Time = Now, .RowStart = RowStart };
}

void FEcoGoalMemory::LiftDiscouragement(const int32 Goal)
{
	if (LastFailures.IsValidIndex(Goal))
	{
		LastFailures[Goal].bDiscourages = false;
	}
}

void FEcoGoalMemory::EndFailureRow(const int32 Goal)
{
	if (LastFailures.IsValidIndex(Goal) && !LastFailures[Goal].bDiscourages)
	{
		LastFailures[Goal] = FGoalFailure();
	}
}

double FEcoGoalMemory::GetSecondsFailing(const int32 Goal, const double Now) const
{
	const bool bHasFailed = LastFailures.IsValidIndex(Goal) && LastFailures[Goal].RowStart != NeverFailed;
	return bHasFailed ? Now - LastFailures[Goal].RowStart : 0.0;
}

float FEcoGoalMemory::GetDiscouragement(const int32 Goal, const double Now, const FEcoGoalSelectionSettings& Settings) const
{
	if (!LastFailures.IsValidIndex(Goal) || !LastFailures[Goal].bDiscourages || Settings.DiscouragementSeconds <= 0.f)
	{
		return 1.f;
	}

	const float Recovered = static_cast<float>(FMath::Clamp((Now - LastFailures[Goal].Time) / Settings.DiscouragementSeconds, 0.0, 1.0));
	return FMath::Lerp(Settings.FailureDiscouragement, 1.f, Recovered);
}

bool FEcoGoalMemory::IsDiscouraged(const int32 Goal, const double Now, const FEcoGoalSelectionSettings& Settings) const
{
	return GetDiscouragement(Goal, Now, Settings) < 1.f;
}

bool FEcoGoalMemory::IsWaitingToRetry(const int32 Goal, const double Now, const FEcoGoalSelectionSettings& Settings) const
{
	// The same sum that schedules the next re-score in UpdateIfDue, so the wait is always over by then.
	return LastFailures.IsValidIndex(Goal) && LastFailures[Goal].Time + Settings.EvaluationSeconds > Now;
}

void EcoGoals::Evaluate(const FEcoAgentState& State, const double Now, FEcoGoalEvaluation& OutEvaluation)
{
	const TArray<FEcoGoalDefinition>& Goals = State.Definitions.Goals;
	const FEcoGoalSelectionSettings& Settings = State.Definitions.GoalSelection;
	const FEcoRunningPlan& Plan = State.RunningPlan;
	const bool bPlanRunning = Plan.Cursor.GetProgress() == EEcoPlanProgress::Running;

	// Reset keeps the memory, so scoring stops allocating once the array has held all the goals.
	TArray<FEcoGoalScore>& Ranked = OutEvaluation.Ranked;
	Ranked.Reset(Goals.Num());
	for (int32 Index = 0; Index < Goals.Num(); ++Index)
	{
		FEcoGoalScore& Entry = Ranked.AddDefaulted_GetRef();
		Entry.Goal = Index;

		// An action that relieves its goal's need also lowers the goal's urgency, so the running plan holds it.
		const float NeedUrgency = Goals[Index].GetUrgency(State, State.Definitions.Needs, Now);
		const float HeldUrgency = bPlanRunning && Index == Plan.Goal ? Plan.HeldUrgency : 0.f;
		Entry.Urgency = FMath::Max(NeedUrgency, HeldUrgency);
		Entry.bIsUrgencyHeld = HeldUrgency > NeedUrgency;
		Entry.Weight = Goals[Index].Weight;
		Entry.Inertia = Index == State.GoalMemory.CurrentGoal ? Settings.CurrentGoalInertia : 1.f;
		Entry.Discouragement = State.GoalMemory.GetDiscouragement(Index, Now, Settings);
		Entry.bIsMet = IsMet(State.Planning, Index);
		Entry.Score = Entry.bIsMet ? 0.f : Entry.Urgency * Entry.Weight * Entry.Inertia * Entry.Discouragement;
	}

	// A stable sort keeps the goals' order for equal scores, so the same input always gives the same ranking.
	Ranked.StableSort([](const FEcoGoalScore& A, const FEcoGoalScore& B) { return A.Score > B.Score; });
}

bool EcoGoals::IsDue(const FEcoAgentState& State, const double Now)
{
	return Now >= State.NextEvaluationTime;
}

bool EcoGoals::UpdateIfDue(FEcoAgentState& State, const double Now)
{
	if (!IsDue(State, Now))
	{
		return false;
	}

	Evaluate(State, Now, State.LastEvaluation);
	State.NextEvaluationTime = Now + State.Definitions.GoalSelection.EvaluationSeconds;
	return true;
}

void EcoGoals::RequestEvaluation(FEcoAgentState& State, const double Now)
{
	State.NextEvaluationTime = FMath::Min(State.NextEvaluationTime, Now);
}

double EcoGoals::GetFirstEvaluationDelay(const int32 Slot, const float Interval)
{
	// Multiples of the golden ratio's fractional part spread evenly over [0, 1), however many agents there are.
	constexpr double GoldenRatioFraction = 0.6180339887498949;
	return FMath::Frac(Slot * GoldenRatioFraction) * Interval;
}
