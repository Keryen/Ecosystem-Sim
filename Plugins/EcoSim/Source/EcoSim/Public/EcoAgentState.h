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
struct FEcoAgentStore;

// TODO(Enrique) - replace these per-agent copies with a pointer
// to the shared species asset when the species-as-data task (M4) adds it.
/**
 * What kind of agent this is: its needs, goals, actions and settings. They are copied when the agent is added,
 * so editing the component of a playing agent cannot leave the simulation reading freed memory.
 */
struct ECOSIM_API FEcoAgentDefinitions
{
	/**
	 * Reports the objects that the definitions refer to, so the garbage collector keeps them.
	 * A definition that gets its first object property must be added here.
	 */
	void AddReferencedObjects(FReferenceCollector& Collector);

	/** The agent's need definitions. */
	TArray<FEcoNeedDefinition> Needs;

	/** The agent's goal definitions. Goal indices elsewhere are indices in this array. */
	TArray<FEcoGoalDefinition> Goals;

	/** How the agent chooses between its goals. */
	FEcoGoalSelectionSettings GoalSelection;

	/** The agent's actions. Action indices elsewhere are indices in this array. */
	TArray<TInstancedStruct<FEcoAction>> Actions;

	/** Tags that name groups of facts that exclude each other: an action that makes one true makes the others false. */
	FGameplayTagContainer ExclusiveFactGroups;

	/** Facts that are true when the agent is added. Those that no action or goal mentions are ignored. */
	FGameplayTagContainer StartingFacts;

	/** How far the agent senses targets, in a straight line in centimetres; 0 senses nothing. */
	float SenseRange = 2000.f;

	/**
	 * How long an action or a target that failed is tried last, in seconds of simulation time. 0 forgets it at once.
	 * It lasts longer while the agent follows a plan for a goal that can use it.
	 */
	float FailureMemorySeconds = 60.f;
};

/** An action that failed without blaming a target. */
struct FEcoFailedAction
{
	/** The action, as an index in the agent's actions. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Why it failed, as the action reported it. */
	FName Reason;

	/** Simulation time of its last failure. */
	double Time = 0.0;
};

/** One need of one agent. */
struct ECOSIM_API FEcoAgentNeed
{
	/** The need's tag, as in its definition. */
	FGameplayTag Tag;

	/** The need's value over time. */
	FEcoNeedState State;
};

/** Everything the simulation knows about one agent, as plain data that can outlive its actor. */
struct ECOSIM_API FEcoAgentState
{
	/** Returns the need with this tag, or nullptr if the agent has none. */
	FEcoNeedState* FindNeed(const FGameplayTag& Tag);
	const FEcoNeedState* FindNeed(const FGameplayTag& Tag) const;

	/**
	 * Makes the satisfied fact of each need false if the need has reached its threshold at Now.
	 * Only the effects of an action make one true again.
	 * Returns true if any fact changed, so that the caller can ask for a goal re-score.
	 */
	bool UpdateSatisfiedFacts(const double Now);

	/** Makes each arrival fact true if the agent stands at its target in TargetSelections, and false otherwise. */
	void UpdateArrivalFacts();

	/**
	 * Sets Location to where the actor stands: a pawn's nav agent location (a Character's feet, or another pawn's pivot
	 * lowered by its Base Eye Height), or the location of any other actor. Without an actor, Location stays as it is.
	 */
	void UpdateLocation();

	/** Records that Action failed on this target at Now, because of Reason. Replaces the target's earlier failure. */
	void RecordFailedTarget(const FEcoTargetHandle& TargetHandle, const FEcoActionIndex Action, const FName Reason, const double Now);

	/** Records that Action failed at Now because of Reason, without blaming a target. Replaces its earlier failure. */
	void RecordFailedAction(const FEcoActionIndex Action, const FName Reason, const double Now);

	/** Forgets the failure of Action, if it has one. */
	void ForgetFailedAction(const FEcoActionIndex Action);

	/**
	 * Forgets the targets and actions that failed Failure Memory Seconds ago or more.
	 * If that setting is 0, forgets them all.
	 * Keeps the failures of actions that the goal of the agent's plan can use, while that plan runs
	 * and in the update in which it fails or stops.
	 * The agent then tries everything else before it returns to one of them.
	 */
	void ForgetOldFailures(const double Now);

	/** True if the target is in FailedTargets. */
	bool HasFailedRecently(const FEcoTargetHandle& TargetHandle) const;

	/** Reports the objects that its definitions and running action refer to, so the garbage collector keeps them. */
	void AddReferencedObjects(FReferenceCollector& Collector);

	/** This agent's handle in its store. */
	FEcoAgentHandle Handle;

	/** The store that holds this agent; null if it is in none. */
	const FEcoAgentStore* Store = nullptr;

	/**
	 * True if the agent is in a store outside a hold (FEcoAgentStore::HoldChanges).
	 * The function named in Call must then do nothing, as an action it runs could free or move the agent in memory.
	 * When true, it logs a warning every time and raises an ensure once per session.
	 */
	bool RefuseOutsideHold(const TCHAR* const Call) const;

	/** What kind of agent this is: its needs, goals, actions and settings. */
	FEcoAgentDefinitions Definitions;

	/** The agent's needs, in the order of its definitions. */
	TArray<FEcoAgentNeed> Needs;

	/** The agent's actions and goals as the planner reads them, and the facts it believes. */
	FEcoAgentPlanning Planning;

	/** The plan the agent is following and its running action. */
	FEcoRunningPlan RunningPlan;

	/** The goal the agent is pursuing, and what it remembers about its goals. */
	FEcoGoalMemory GoalMemory;

	/** The score of every goal at the last re-score, best first. */
	FEcoGoalEvaluation LastEvaluation;

	/** Simulation time of the next goal re-score. */
	double NextEvaluationTime = 0.0;

	/** The actor that shows the agent; null if it has none or it is gone. */
	TWeakObjectPtr<const AActor> Actor;

	/**
	 * Where the agent stands on the ground, as of its last update.
	 * Unset if it never had an actor and nothing else set it.
	 * It stays after the actor is gone, so an agent that is not shown still has a place.
	 */
	TOptional<FVector> Location;

	/** What moves the agent, a component on its actor; unset if it has none. */
	TWeakInterfacePtr<IEcoLocomotion> Locomotion;

	/** The Ability System Component of the agent's actor, found when the agent is added; unset if it had none. */
	TWeakObjectPtr<UAbilitySystemComponent> ASC;

	/** True once the log has warned that an effect needs an Ability System Component that the agent does not have. */
	bool bWarnedNoAbilitySystem = false;

	/** True once the log has warned that a Move Effect is not Infinite. */
	bool bWarnedMoveEffect = false;

	/** The last target selection for each of Planning.TargetKinds, by set index. Empty before the first one. */
	TArray<FEcoTargetSelection> TargetSelections;

	/** The targets that an action failed on recently. They are tried last until ForgetOldFailures removes them. */
	TArray<FEcoFailedTarget> FailedTargets;

	/**
	 * The actions that failed recently without blaming a target.
	 * Every goal tries them last, until they succeed or ForgetOldFailures removes them.
	 */
	TArray<FEcoFailedAction> FailedActions;

	/** The last change of target for each of Planning.TargetKinds, by set index. Empty before the first selection. */
	TArray<FEcoTargetSwitch> LastTargetSwitches;

	/** The comparison of the running plan with other ways to its goal at the last re-score. */
	FEcoPlanComparison LastPlanComparison;

	/** The last comparison that changed the plan. Its Goal is INDEX_NONE if none has. */
	FEcoPlanComparison LastCheaperPlan;
};
