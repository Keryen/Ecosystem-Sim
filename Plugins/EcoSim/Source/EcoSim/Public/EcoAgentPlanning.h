// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoFactRegistry.h"
#include "EcoPlanAction.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "GameplayTagContainer.h"

struct FEcoAgentDefinitions;

/** A target kind a creature's actions name. */
struct ECOSIM_API FEcoAgentTargetKind
{
	/** The kind, a tag under Target. */
	FGameplayTag Tag;

	/** False when the project's gameplay tags do not have the kind (deleted after an action named it): it is never selected, and reads UnknownKind. */
	bool bKnown = true;
};

// TODO(Enrique) - build once per species instead of per creature when the species-as-data task (M4) adds the shared asset; only Facts stays per creature.
/**
 * A creature's actions and goals as the planner reads them, and the facts the creature believes. Built from its
 * definitions when it is added: every tag its actions and goals mention becomes a fact.
 */
struct ECOSIM_API FEcoAgentPlanning
{
	/** Rebuilds everything from Definitions. Facts start false, except the starting facts and the satisfied facts of needs that start below their threshold. */
	void Build(const FEcoAgentDefinitions& Definitions);

	/** Every fact the creature's actions and goals mention, in the order they are first mentioned. */
	FEcoFactRegistry Registry;

	/** What the creature believes now, one bit per fact of Registry. */
	FEcoWorldState Facts;

	/** One per action of the definitions, at the same index. An empty action slot becomes an action that makes nothing true, so it is never planned. */
	TArray<FEcoPlanAction> Actions;

	/** One per goal of the definitions, at the same index. */
	TArray<FEcoPlanGoal> Goals;

	/** One per need of the definitions, at the same index: the need's satisfied fact, or INDEX_NONE when it has none or no action or goal mentions it. */
	TArray<FEcoFactId> NeedSatisfiedFacts;

	/** Every target kind the creature's actions name, once each, first mention first. */
	TArray<FEcoAgentTargetKind> TargetKinds;
};
