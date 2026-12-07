// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentDebug.h"
#include "EcoAgentState.h"
#include "Math/UnrealMathUtility.h"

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
		const bool bHasTag = Goal && Goal->Tag.IsValid();
		Line.Name = bHasTag ? Goal->Tag.ToString() : FString::Printf(TEXT("(goal %d, no tag)"), Score.Goal);
		Line.NeedName = Goal && Goal->Need.IsValid() ? Goal->Need.ToString() : FString(TEXT("(fallback)"));
		Line.Urgency = Score.Urgency;
		Line.Weight = Score.Weight;
		Line.Inertia = Score.Inertia;
		Line.Discouragement = Score.Discouragement;
		Line.Score = Score.Score;
		Line.bIsCurrent = Score.Goal == State.GoalMemory.CurrentGoal;
		Line.bIsMet = Score.bIsMet;
	}

	Info.SecondsToNextEvaluation = FMath::Max(State.NextEvaluationTime - Now, 0.0);
	return Info;
}
