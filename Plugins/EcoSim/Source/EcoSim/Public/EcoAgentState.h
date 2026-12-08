// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoAction.h"
#include "EcoAgentPlanning.h"
#include "EcoGoalDefinition.h"
#include "EcoGoalSelection.h"
#include "EcoNeedDefinition.h"
#include "EcoNeedState.h"
#include "EcoPlanExecution.h"
#include "GameplayTagContainer.h"
#include "StructUtils/InstancedStruct.h"

// TODO(Enrique) - replace these per-creature copies with a pointer to the shared species asset when the species-as-data task (M4) adds it.
/**
 * What kind of creature this is: copies of its need, goal and action definitions, taken when it is added, so editing a playing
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

	/** The creature's actions; action indices elsewhere refer to positions in this array. */
	TArray<TInstancedStruct<FEcoAction>> Actions;

	/** Parent tags whose child facts are mutually exclusive: of the facts under each, at most one is true at a time. */
	FGameplayTagContainer ExclusiveFactGroups;

	/** Facts the creature believes when it is added; facts no action or goal mentions are ignored. */
	FGameplayTagContainer StartingFacts;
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

	/**
	 * Sets each need's satisfied fact false once the need has reached its threshold at Now. Never sets one true: only
	 * an action's effect does. Returns true when any fact turned false, so the caller can request a goal re-score.
	 */
	bool UpdateSatisfiedFacts(const double Now);

	/** What kind of creature this is. */
	FEcoAgentDefinitions Definitions;

	/** The creature's needs, in the order of its need definitions. */
	TArray<FEcoAgentNeed> Needs;

	/** The creature's actions and goals as the planner reads them, and the facts it believes. */
	FEcoAgentPlanning Planning;

	/** The plan the creature is following and its running action. */
	FEcoRunningPlan RunningPlan;

	/** The goal the creature is pursuing and the goals that failed recently. */
	FEcoGoalMemory GoalMemory;

	/** Every goal's score at the last re-score, best first, for the debugger. */
	FEcoGoalEvaluation LastEvaluation;

	/** Simulation time of the next goal re-score. */
	double NextEvaluationTime = 0.0;
};
