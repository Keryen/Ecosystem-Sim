// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"

FEcoNeedState* FEcoAgentState::FindNeed(const FGameplayTag& Tag)
{
	FEcoAgentNeed* const Need = Needs.FindByPredicate([&Tag](const FEcoAgentNeed& Candidate) { return Candidate.Tag == Tag; });
	return Need ? &Need->State : nullptr;
}

const FEcoNeedState* FEcoAgentState::FindNeed(const FGameplayTag& Tag) const
{
	return const_cast<FEcoAgentState*>(this)->FindNeed(Tag);
}

bool FEcoAgentState::UpdateSatisfiedFacts(const double Now)
{
	bool bAnyTurnedFalse = false;
	for (int32 Index = 0; Index < Needs.Num(); ++Index)
	{
		const FEcoNeedDefinition& Definition = Definitions.Needs[Index];
		const FEcoFactId Fact = Planning.Registry.Find(Definition.SatisfiedFact);
		const bool bHasReachedThreshold = Needs[Index].State.GetValue(Now) >= Definition.SatisfiedThreshold;
		if (Planning.Facts.Get(Fact) && bHasReachedThreshold)
		{
			Planning.Facts.Set(Fact, false);
			bAnyTurnedFalse = true;
		}
	}

	return bAnyTurnedFalse;
}
