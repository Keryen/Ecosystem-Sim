// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoFactRegistry.h"
#include "EcoPlanAction.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "GameplayTagContainer.h"

struct FEcoAgentDefinitions;

// TODO(Enrique) - build once per species instead of per creature when the species-as-data task (M4)
// adds the shared asset; only Facts stays per creature.
/**
 * A creature's actions and goals as the planner reads them, and the facts the creature believes. Built from its
 * definitions when it is added: every tag its actions and goals mention becomes a fact.
 */
struct ECOSIM_API FEcoAgentPlanning
{
	/**
	 * Rebuilds everything from Definitions. Facts start false,
	 * except the starting facts and the satisfied facts of needs that start below their threshold.
	 */
	void Build(const FEcoAgentDefinitions& Definitions);

	/**
	 * What the action at index Action costs with its target Distance centimetres away; pass 0 for one with no target.
	 * A cost of 0 or less is returned as it is, so a distance never makes an unusable action usable.
	 */
	float GetActionCost(const FEcoActionIndex Action, const double Distance) const;

	/** Every fact the creature's actions and goals mention, in the order they are first mentioned. */
	FEcoFactRegistry Registry;

	/** What the creature believes now, one bit per fact of Registry. */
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
	 * Every set of target kinds the creature's actions name,
	 * once each (the same tags in any order are one set), first mention first.
	 */
	TArray<FGameplayTagContainer> TargetKinds;

	/** One per action, at the same index: its set's index in TargetKinds, or INDEX_NONE when it needs no target. */
	TArray<int32> ActionTargetKinds;

	/**
	 * One per action, at the same index: the cost it adds per metre to its target, never below 0;
	 * 0 for an action that adds none or has no target kinds.
	 */
	TArray<float> ActionCostsPerDistance;

	/**
	 * True when any action adds a cost per metre. False means no distance changes any cost,
	 * so a search can use the costs in Actions.
	 */
	bool bHasDistanceCosts = false;
};
