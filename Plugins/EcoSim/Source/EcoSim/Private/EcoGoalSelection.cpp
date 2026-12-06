// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoGoalSelection.h"
#include "EcoAgentState.h"
#include "EcoGoalDefinition.h"
#include "Math/UnrealMathUtility.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoGoalSelection)

void FEcoGoalMemory::RecordFailure(const int32 Goal, const double Now)
{
	if (Goal < 0)
	{
		return;
	}

	while (LastFailureTimes.Num() <= Goal)
	{
		LastFailureTimes.Add(NeverFailed);
	}

	LastFailureTimes[Goal] = Now;
}

float FEcoGoalMemory::GetDiscouragement(const int32 Goal, const double Now, const FEcoGoalSelectionSettings& Settings) const
{
	if (!LastFailureTimes.IsValidIndex(Goal) || Settings.DiscouragementSeconds <= 0.f)
	{
		return 1.f;
	}

	const float Recovered = static_cast<float>(FMath::Clamp((Now - LastFailureTimes[Goal]) / Settings.DiscouragementSeconds, 0.0, 1.0));
	return FMath::Lerp(Settings.FailureDiscouragement, 1.f, Recovered);
}

void EcoGoals::Evaluate(const TConstArrayView<FEcoGoalDefinition> Goals, const TConstArrayView<FEcoNeedDefinition> NeedDefinitions,
	const FEcoAgentState& State, const FEcoGoalMemory& Memory, const FEcoGoalSelectionSettings& Settings, const double Now,
	FEcoGoalEvaluation& OutEvaluation)
{
	// Reset keeps the capacity, so a creature's evaluation stops allocating once it has held all its goals.
	TArray<FEcoGoalScore>& Ranked = OutEvaluation.Ranked;
	Ranked.Reset(Goals.Num());
	for (int32 Index = 0; Index < Goals.Num(); ++Index)
	{
		FEcoGoalScore& Entry = Ranked.AddDefaulted_GetRef();
		Entry.Goal = Index;
		Entry.Urgency = Goals[Index].GetUrgency(State, NeedDefinitions, Now);
		Entry.Weight = Goals[Index].Weight;
		Entry.Inertia = Index == Memory.CurrentGoal ? Settings.CurrentGoalInertia : 1.f;
		Entry.Discouragement = Memory.GetDiscouragement(Index, Now, Settings);
		Entry.Score = Entry.Urgency * Entry.Weight * Entry.Inertia * Entry.Discouragement;
	}

	// Stable, so equal scores keep the goals' order and the result never depends on sorting details.
	Ranked.StableSort([](const FEcoGoalScore& A, const FEcoGoalScore& B) { return A.Score > B.Score; });
}

int32 EcoGoals::ChooseGoal(const FEcoGoalEvaluation& Evaluation)
{
	const bool bHasUrgentGoal = !Evaluation.Ranked.IsEmpty() && Evaluation.Ranked[0].Score > 0.f;
	return bHasUrgentGoal ? Evaluation.Ranked[0].Goal : INDEX_NONE;
}

bool EcoGoals::UpdateIfDue(FEcoAgentState& State, const double Now)
{
	if (Now < State.NextEvaluationTime)
	{
		return false;
	}

	const FEcoAgentDefinitions& Definitions = State.Definitions;
	Evaluate(Definitions.Goals, Definitions.Needs, State, State.GoalMemory, Definitions.GoalSelection, Now, State.LastEvaluation);
	State.GoalMemory.CurrentGoal = ChooseGoal(State.LastEvaluation);
	State.NextEvaluationTime = Now + Definitions.GoalSelection.EvaluationSeconds;
	return true;
}

void EcoGoals::RequestEvaluation(FEcoAgentState& State, const double Now)
{
	State.NextEvaluationTime = FMath::Min(State.NextEvaluationTime, Now);
}

double EcoGoals::GetFirstEvaluationDelay(const int32 Slot, const float Interval)
{
	// Multiples of the golden ratio's fractional part spread evenly over [0, 1), whatever the number of creatures.
	constexpr double GoldenRatioFraction = 0.6180339887498949;
	return FMath::Frac(Slot * GoldenRatioFraction) * Interval;
}
