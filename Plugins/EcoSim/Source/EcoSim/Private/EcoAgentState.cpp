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
