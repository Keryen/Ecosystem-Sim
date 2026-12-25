// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoFactRegistry.h"
#include "EcoPlanAction.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "GameplayTagContainer.h"

struct FEcoAgentDefinitions;

/** A fact that is true while the agent stands at the target chosen for one set of target kinds. */
struct FEcoArrivalFact
{
	/** The fact; always one the registry knows. */
	FEcoFactId Fact = INDEX_NONE;

	/** The set's index in FEcoAgentPlanning::TargetKinds. */
	int32 TargetKinds = INDEX_NONE;
};

/** What a plan for one goal can use, whatever the agent believes. */
struct FEcoGoalMeans
{
	/**
	 * One per action of the agent, at the same index: true if the action brings about something the goal requires,
	 * or something another of these actions needs. A plan for the goal uses no other action.
	 */
	TArray<bool> Actions;

	/**
	 * The sets of target kinds a search for the goal depends on, as indices in FEcoAgentPlanning::TargetKinds,
	 * once each: those of its Actions, and those whose arrival fact the goal or one of its Actions needs.
	 */
	TArray<int32> TargetKinds;

	/** True for each fact the goal or one of its Actions needs, whether it needs it true or false. */
	FEcoWorldState Facts;
};

// TODO(Enrique) - build once per species instead of per agent when the species-as-data task (M4)
// adds the shared asset; only Facts stays per agent.
/**
 * An agent's actions and goals as the planner reads them, and the facts the agent believes. Built from its
 * definitions when it is added: every tag its actions and goals mention becomes a fact,
 * and so does being at each target an action is done at.
 */
struct ECOSIM_API FEcoAgentPlanning
{
	/**
	 * Rebuilds everything from Definitions. Facts start false,
	 * except the starting facts and the satisfied facts of needs that start below their threshold.
	 */
	void Build(const FEcoAgentDefinitions& Definitions);

	/**
	 * Every fact the agent's actions and goals mention, in the order they are first mentioned. Then one untagged fact
	 * for each set of TargetKinds that an action is done at.
	 */
	FEcoFactRegistry Registry;

	/** What the agent believes now, one bit per fact of Registry. */
	FEcoWorldState Facts;

	/**
	 * One per action of the definitions, at the same index.
	 * An empty action slot becomes an action that makes nothing true, so it is never planned.
	 */
	TArray<FEcoPlanAction> Actions;

	/** One per goal of the definitions, at the same index. */
	TArray<FEcoPlanGoal> Goals;

	/**
	 * One per need of the definitions, at the same index: the need's satisfied fact,
	 * or INDEX_NONE when it has none or no action or goal mentions it.
	 */
	TArray<FEcoFactId> NeedSatisfiedFacts;

	/**
	 * Every set of target kinds the agent's actions name,
	 * once each (the same tags in any order are one set), first mention first.
	 */
	TArray<FGameplayTagContainer> TargetKinds;

	/** One per action, at the same index: its set's index in TargetKinds, or INDEX_NONE when it needs no target. */
	TArray<int32> ActionTargetKinds;

	/** Every arrival fact, once each, with the set it follows: those the actions name, then the untagged ones. */
	TArray<FEcoArrivalFact> ArrivalFacts;

	/** One per goal, at the same index: the actions and target kinds a plan for it can use. */
	TArray<FEcoGoalMeans> GoalMeans;
};
