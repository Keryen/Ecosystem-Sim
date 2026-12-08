// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoGoalDefinition.h"
#include "EcoAgentState.h"
#include "EcoNeedDefinition.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoGoalDefinition)

float FEcoGoalDefinition::GetUrgency(const FEcoAgentState& State, const TConstArrayView<FEcoNeedDefinition> NeedDefinitions, const double Now) const
{
	if (!Need.IsValid())
	{
		return 1.f;
	}

	const FEcoNeedDefinition* const Definition = NeedDefinitions.FindByPredicate([this](const FEcoNeedDefinition& Candidate) { return Candidate.Tag == Need; });
	const FEcoNeedState* const NeedState = State.FindNeed(Need);
	if (!Definition || !NeedState)
	{
		return 0.f;
	}

	return Definition->GetUrgency(NeedState->GetValue(Now));
}
