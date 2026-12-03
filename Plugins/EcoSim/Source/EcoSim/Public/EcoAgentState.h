// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoGoalDefinition.h"
#include "EcoGoalSelection.h"
#include "EcoNeedDefinition.h"
#include "EcoNeedState.h"
#include "GameplayTagContainer.h"

// TODO(Enrique) - replace these per-creature copies with a pointer to the shared species asset when the species-as-data task (M4) adds it.
/**
 * What kind of creature this is: copies of its need and goal definitions, taken when it is added, so editing a playing
 * creature's component cannot leave the simulation reading freed memory.
 */
struct ECOSIM_API FEcoAgentDefinitions
{
	/** The creature's need definitions. */
	TArray<FEcoNeedDefinition> Needs;

	/** The creature's goal definitions; goal indices elsewhere refer to positions in this array. */
	TArray<FEcoGoalDefinition> Goals;

	/** How the creature chooses between its goals. */
	FEcoGoalSelectionSettings GoalSelection;
};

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

	/** What kind of creature this is. */
	FEcoAgentDefinitions Definitions;

	/** The creature's needs, in the order of its need definitions. */
	TArray<FEcoAgentNeed> Needs;

	/** The goal the creature is pursuing and the goals that failed recently. */
	FEcoGoalMemory GoalMemory;

	/** Every goal's score at the last re-score, best first, for the debugger. */
	FEcoGoalEvaluation LastEvaluation;

	/** Simulation time of the next goal re-score. */
	double NextEvaluationTime = 0.0;
};
