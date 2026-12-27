// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoFactRegistry.h"
#include "EcoPlanAction.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "GameplayTagContainer.h"

struct FEcoAgentDefinitions;

/** An arrival fact: true while the agent stands at the target chosen for one set of target kinds. */
struct FEcoArrivalFact
{
	/** The fact's id in the registry. It has no tag. */
	FEcoFactId Fact = INDEX_NONE;

	/** Index of the set in FEcoAgentPlanning::TargetKinds. */
	int32 TargetKinds = INDEX_NONE;
};

/** What a plan for one goal could use, whatever the agent's facts are now. */
struct FEcoGoalMeans
{
	/**
	 * One flag per action, by action index. True if a plan for the goal could use the action:
	 * it brings about something the goal requires, or something that another of these actions needs.
	 */
	TArray<bool> Actions;

	/** The sets of target kinds of those actions, once each, as indices in FEcoAgentPlanning::TargetKinds. */
	TArray<int32> TargetKinds;

	/** True for each fact that the goal or one of those actions needs, whether it needs it true or false. */
	FEcoWorldState Facts;
};

// TODO(Enrique) - build once per species instead of per agent when the species-as-data task (M4)
// adds the shared asset; only Facts stays per agent.
/**
 * An agent's actions and goals in the form the planner reads,
 * and the facts the agent believes. Built from its definitions when the agent is added.
 * Every tag that its actions and goals mention becomes a fact,
 * and so does being at each target where an action is done.
 */
struct ECOSIM_API FEcoAgentPlanning
{
	/**
	 * Rebuilds everything from Definitions. Facts start false,
	 * except the starting facts and the satisfied facts of needs that start below their threshold.
	 */
	void Build(const FEcoAgentDefinitions& Definitions);

	/** Every fact that the agent's actions and goals mention, in order of first mention, and then the arrival facts. */
	FEcoFactRegistry Registry;

	/** The facts the agent believes now. */
	FEcoWorldState Facts;

	/**
	 * The agent's actions, by action index. An empty slot becomes an action with no effects, which is never planned.
	 */
	TArray<FEcoPlanAction> Actions;

	/** The agent's goals, by goal index. */
	TArray<FEcoPlanGoal> Goals;

	/** The satisfied fact of each need, by need index; INDEX_NONE if it has none, or no action or goal mentions it. */
	TArray<FEcoFactId> NeedSatisfiedFacts;

	/** Every different set of target kinds that the actions name, whatever the order of its tags. */
	TArray<FGameplayTagContainer> TargetKinds;

	/** The set of each action, as an index in TargetKinds; INDEX_NONE if the action needs no target. */
	TArray<int32> ActionTargetKinds;

	/** One for each set of TargetKinds that some action is done at. */
	TArray<FEcoArrivalFact> ArrivalFacts;

	/** What a plan for each goal could use, by goal index. */
	TArray<FEcoGoalMeans> GoalMeans;
};
