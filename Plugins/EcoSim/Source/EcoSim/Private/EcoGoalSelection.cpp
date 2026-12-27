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

void FEcoGoalMemory::RecordNoPlan(const int32 Goal, const FEcoWorldState& Facts, const TArray<bool>& LeftOutActions, const TConstArrayView<float> Costs,
	const EEcoPlanSearchStatus Status)
{
	if (Goal < 0)
	{
		return;
	}

	if (NoPlanSearches.Num() <= Goal)
	{
		NoPlanSearches.SetNum(Goal + 1);
	}

	// Costs only matter if the search ran out of nodes, so they are only kept then.
	const bool bCostsMatter = Status == EEcoPlanSearchStatus::NodeLimit;
	NoPlanSearches[Goal] = { .Facts = Facts, .LeftOutActions = LeftOutActions, .Costs = bCostsMatter ? TArray<float>(Costs) : TArray<float>(), .Status = Status };
}

TOptional<EEcoPlanSearchStatus> FEcoGoalMemory::FindNoPlan(const int32 Goal, const FEcoGoalMeans& Means, const FEcoWorldState& Facts, const TArray<bool>& LeftOutActions, const TConstArrayView<float> Costs) const
{
	if (!NoPlanSearches.IsValidIndex(Goal))
	{
		return {};
	}

	const FNoPlanSearch& Last = NoPlanSearches[Goal];
	const uint64 ChangedFacts = Last.Facts.GetBits() ^ Facts.GetBits();
	if ((ChangedFacts & Means.Facts.GetBits()) != 0)
	{
		return {};
	}

	// The flags can be empty if nothing was left out.
	const auto IsLeftOut = [](const TArray<bool>& LeftOut, const FEcoActionIndex Action) { return LeftOut.IsValidIndex(Action) && LeftOut[Action]; };
	const bool bCostsMatter = Last.Status == TOptional(EEcoPlanSearchStatus::NodeLimit);
	for (FEcoActionIndex Action = 0; Action < Means.Actions.Num(); ++Action)
	{
		const bool bSameCost = !bCostsMatter || Last.Costs[Action] == Costs[Action];
		if (Means.Actions[Action] && (IsLeftOut(Last.LeftOutActions, Action) != IsLeftOut(LeftOutActions, Action) || !bSameCost))
		{
			return {};
		}
	}

	return Last.Status;
}

void EcoGoals::Evaluate(const TConstArrayView<FEcoGoalDefinition> Goals, const TConstArrayView<FEcoNeedDefinition> NeedDefinitions,
	const FEcoAgentState& State, const FEcoGoalMemory& Memory, const FEcoGoalSelectionSettings& Settings, const double Now,
	FEcoGoalEvaluation& OutEvaluation)
{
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
		const float NeedUrgency = Goals[Index].GetUrgency(State, NeedDefinitions, Now);
		const float HeldUrgency = bPlanRunning && Index == Plan.Goal ? Plan.HeldUrgency : 0.f;
		Entry.Urgency = FMath::Max(NeedUrgency, HeldUrgency);
		Entry.bIsUrgencyHeld = HeldUrgency > NeedUrgency;
		Entry.Weight = Goals[Index].Weight;
		Entry.Inertia = Index == Memory.CurrentGoal ? Settings.CurrentGoalInertia : 1.f;
		Entry.Discouragement = Memory.GetDiscouragement(Index, Now, Settings);
		Entry.bIsMet = IsMet(State.Planning, Index);
		Entry.Score = Entry.bIsMet ? 0.f : Entry.Urgency * Entry.Weight * Entry.Inertia * Entry.Discouragement;
	}

	// A stable sort keeps the goals' order for equal scores, so the same input always gives the same ranking.
	Ranked.StableSort([](const FEcoGoalScore& A, const FEcoGoalScore& B) { return A.Score > B.Score; });
}

int32 EcoGoals::ChooseGoal(const FEcoGoalEvaluation& Evaluation)
{
	const bool bHasUrgentGoal = !Evaluation.Ranked.IsEmpty() && Evaluation.Ranked[0].Score > 0.f;
	return bHasUrgentGoal ? Evaluation.Ranked[0].Goal : INDEX_NONE;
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
	// Multiples of the golden ratio's fractional part spread evenly over [0, 1), however many agents there are.
	constexpr double GoldenRatioFraction = 0.6180339887498949;
	return FMath::Frac(Slot * GoldenRatioFraction) * Interval;
}
