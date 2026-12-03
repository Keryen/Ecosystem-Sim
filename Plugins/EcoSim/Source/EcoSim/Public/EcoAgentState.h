// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoNeedState.h"
#include "GameplayTagContainer.h"

/** One need of one creature, with the tag that names it. */
struct ECOSIM_API FEcoAgentNeed
{
	/** The need's tag, as in its FEcoNeedDefinition. */
	FGameplayTag Tag;

	/** The need's value over time. */
	FEcoNeedState State;
};

/** Everything the simulation knows about one creature, as plain data that outlives its actor. */
struct ECOSIM_API FEcoAgentState
{
	/** The creature's need with Tag, or nullptr if its species has no such need. */
	FEcoNeedState* FindNeed(const FGameplayTag& Tag);
	const FEcoNeedState* FindNeed(const FGameplayTag& Tag) const;

	/** The creature's needs, in the order of its species' need definitions. */
	TArray<FEcoAgentNeed> Needs;
};
