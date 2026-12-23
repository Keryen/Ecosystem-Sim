// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoAction.h"
#include "EcoAgentHandle.h"
#include "EcoAgentPlanning.h"
#include "EcoGoalDefinition.h"
#include "EcoGoalSelection.h"
#include "EcoNeedDefinition.h"
#include "EcoNeedState.h"
#include "EcoPlanExecution.h"
#include "GameplayTagContainer.h"
#include "Locomotion/EcoLocomotion.h"
#include "Math/Vector.h"
#include "Misc/Optional.h"
#include "StructUtils/InstancedStruct.h"
#include "Targets/EcoTargetList.h"
#include "UObject/WeakInterfacePtr.h"
#include "UObject/WeakObjectPtrTemplates.h"

class AActor;
class FReferenceCollector;
class UAbilitySystemComponent;

// TODO(Enrique) - replace these per-creature copies with a pointer
// to the shared species asset when the species-as-data task (M4) adds it.
/**
 * What kind of creature this is: copies of its need, goal and action definitions, taken when it is added,
 * so editing a playing creature's component cannot leave the simulation reading freed memory.
 */
struct ECOSIM_API FEcoAgentDefinitions
{
	/**
	 * Reports the objects the definitions refer to (need curve assets, assets an action uses) to the garbage collector.
	 * Only definitions that can hold an object are reported: one that gains an object property must be added here.
	 */
	void AddReferencedObjects(FReferenceCollector& Collector);

	/** The creature's need definitions. */
	TArray<FEcoNeedDefinition> Needs;

	/** The creature's goal definitions; goal indices elsewhere refer to positions in this array. */
	TArray<FEcoGoalDefinition> Goals;

	/** How the creature chooses between its goals. */
	FEcoGoalSelectionSettings GoalSelection;

	/** The creature's actions; action indices elsewhere refer to positions in this array. */
	TArray<TInstancedStruct<FEcoAction>> Actions;

	/**
	 * Parent tags whose child facts are mutually exclusive: an action that makes one true makes the others false.
	 * Two arrival facts are both true while the creature stands at both their targets.
	 */
	FGameplayTagContainer ExclusiveFactGroups;

	/** Facts the creature believes when it is added; facts no action or goal mentions are ignored. */
	FGameplayTagContainer StartingFacts;

	/** How far the creature senses targets, in a straight line in centimetres; 0 senses nothing. */
	float SenseRange = 2000.f;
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

	/**
	 * Sets each arrival fact true if the creature stands at the target chosen for its kinds, by TargetSelections,
	 * and false otherwise, as when none is chosen.
	 */
	void UpdateArrivalFacts();

	/**
	 * Sets Location to where Actor stands: a pawn's nav agent location (a Character's feet, another pawn's pivot
	 * lowered by its Base Eye Height), any other actor's own location. With no actor, Location stays as it is.
	 */
	void UpdateLocation();

	/**
	 * Reports the objects its definitions and its running action's data refer to, so the garbage collector keeps them.
	 */
	void AddReferencedObjects(FReferenceCollector& Collector);

	/** This creature's handle in the store that holds it, so its actions can name it to the subsystem. */
	FEcoAgentHandle Handle;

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

	/** The actor that shows the agent; unset or gone for an agent with no actor. Weak, like Locomotion. */
	TWeakObjectPtr<const AActor> Actor;

	/**
	 * Where the agent stands on the ground, as of its last update; unset if it never had an actor and nothing set it.
	 * It outlives the actor, so an agent that is not shown is still somewhere.
	 */
	TOptional<FVector> Location;

	/**
	 * What moves the creature, a component on its actor;
	 * unset if it has none. Weak, since actors are views onto this state.
	 */
	TWeakInterfacePtr<IEcoLocomotion> Locomotion;

	/**
	 * The Ability System Component of the creature's actor, found once when the creature is added;
	 * unset if it had none then. Weak, like Locomotion.
	 */
	TWeakObjectPtr<UAbilitySystemComponent> ASC;

	/** True once the log said that an effect was not applied for want of an Ability System Component. */
	bool bWarnedNoAbilitySystem = false;

	/** True once the log said that a Move Effect is not Infinite. */
	bool bWarnedMoveEffect = false;

	/** The last selection for each of Planning.TargetKinds, at the same index; empty before the first. */
	TArray<FEcoTargetSelection> TargetSelections;
};
