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
 * What kind of agent this is: copies of its need, goal and action definitions, taken when it is added,
 * so editing a playing agent's component cannot leave the simulation reading freed memory.
 */
struct ECOSIM_API FEcoAgentDefinitions
{
	/**
	 * Reports the objects the definitions refer to (need curve assets, assets an action uses) to the garbage collector.
	 * Only definitions that can hold an object are reported: one that gains an object property must be added here.
	 */
	void AddReferencedObjects(FReferenceCollector& Collector);

	/** The agent's need definitions. */
	TArray<FEcoNeedDefinition> Needs;

	/** The agent's goal definitions; goal indices elsewhere refer to positions in this array. */
	TArray<FEcoGoalDefinition> Goals;

	/** How the agent chooses between its goals. */
	FEcoGoalSelectionSettings GoalSelection;

	/** The agent's actions; action indices elsewhere refer to positions in this array. */
	TArray<TInstancedStruct<FEcoAction>> Actions;

	/** Parent tags whose child facts are mutually exclusive: an action that makes one true makes the others false. */
	FGameplayTagContainer ExclusiveFactGroups;

	/** Facts the agent believes when it is added; facts no action or goal mentions are ignored. */
	FGameplayTagContainer StartingFacts;

	/** How far the agent senses targets, in a straight line in centimetres; 0 senses nothing. */
	float SenseRange = 2000.f;

	/**
	 * Seconds of simulation time a target or an action that failed is tried last, and longer while the agent follows
	 * a plan for a goal that can use it; 0 forgets it at once.
	 */
	float FailureMemorySeconds = 60.f;
};

/** An action of an agent that failed without blaming a target. */
struct FEcoFailedAction
{
	/** An index into the agent's actions. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Why it failed, as it reported it. */
	FName Reason;

	/** Simulation time of its latest failure. */
	double Time = 0.0;
};

/** One need of one agent, with the tag that names it. */
struct ECOSIM_API FEcoAgentNeed
{
	/** The need's tag, as in its FEcoNeedDefinition. */
	FGameplayTag Tag;

	/** The need's value over time. */
	FEcoNeedState State;
};

/** Everything the simulation knows about one agent, as plain data that outlives its actor. */
struct ECOSIM_API FEcoAgentState
{
	/** The agent's need with Tag, or nullptr if its species has no such need. */
	FEcoNeedState* FindNeed(const FGameplayTag& Tag);
	const FEcoNeedState* FindNeed(const FGameplayTag& Tag) const;

	/**
	 * Sets each need's satisfied fact false once the need has reached its threshold at Now. Never sets one true: only
	 * an action's effect does. Returns true when any fact turned false, so the caller can request a goal re-score.
	 */
	bool UpdateSatisfiedFacts(const double Now);

	/**
	 * Sets each arrival fact true if the agent stands at the target chosen for its kinds, by TargetSelections,
	 * and false otherwise, as when none is chosen.
	 */
	void UpdateArrivalFacts();

	/**
	 * Sets Location to where Actor stands: a pawn's nav agent location (a Character's feet, another pawn's pivot
	 * lowered by its Base Eye Height), any other actor's own location. With no actor, Location stays as it is.
	 */
	void UpdateLocation();

	/**
	 * Notes that the target failed Action (an index into the agent's actions) at Now, for Reason;
	 * a later failure replaces an earlier one.
	 */
	void RecordFailedTarget(const FEcoTargetHandle& TargetHandle, const FEcoActionIndex Action, const FName Reason, const double Now);

	/**
	 * Notes that Action (an index into the agent's actions) failed at Now, for Reason, without blaming a target;
	 * a later failure replaces an earlier one.
	 */
	void RecordFailedAction(const FEcoActionIndex Action, const FName Reason, const double Now);

	/** Forgets the failure of Action, if it has one. */
	void ForgetFailedAction(const FEcoActionIndex Action);

	/**
	 * Forgets the targets and actions whose failure is Failure Memory Seconds old or older at Now.
	 * Not those that failed an action the goal of the agent's plan can use, while that plan runs and in the update
	 * in which it failed, so the agent tries everything else before it returns to one. With no memory, forgets all.
	 */
	void ForgetOldFailures(const double Now);

	/** True while the target is in FailedTargets. */
	bool HasFailedRecently(const FEcoTargetHandle& TargetHandle) const;

	/**
	 * Reports the objects its definitions and its running action's data refer to, so the garbage collector keeps them.
	 */
	void AddReferencedObjects(FReferenceCollector& Collector);

	/** This agent's handle in the store that holds it, so its actions can name it to the subsystem. */
	FEcoAgentHandle Handle;

	/** The store this agent is in; null for a state in none. */
	const FEcoAgentStore* Store = nullptr;

	/**
	 * True if the agent is in a store whose changes are not held. The function named Call must then do nothing, as an
	 * action it runs could free or move the agent under it. Logs a warning (every time) and raises an ensure (once per
	 * session) when true.
	 */
	bool RefuseOutsideHold(const TCHAR* const Call) const;

	/** What kind of agent this is. */
	FEcoAgentDefinitions Definitions;

	/** The agent's needs, in the order of its need definitions. */
	TArray<FEcoAgentNeed> Needs;

	/** The agent's actions and goals as the planner reads them, and the facts it believes. */
	FEcoAgentPlanning Planning;

	/** The plan the agent is following and its running action. */
	FEcoRunningPlan RunningPlan;

	/** The goal the agent is pursuing and the goals that failed recently. */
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
	 * What moves the agent, a component on its actor;
	 * unset if it has none. Weak, since actors are views onto this state.
	 */
	TWeakInterfacePtr<IEcoLocomotion> Locomotion;

	/**
	 * The Ability System Component of the agent's actor, found once when the agent is added;
	 * unset if it had none then. Weak, like Locomotion.
	 */
	TWeakObjectPtr<UAbilitySystemComponent> ASC;

	/** True once the log said that an effect was not applied for want of an Ability System Component. */
	bool bWarnedNoAbilitySystem = false;

	/** True once the log said that a Move Effect is not Infinite. */
	bool bWarnedMoveEffect = false;

	/** The last selection for each of Planning.TargetKinds, at the same index; empty before the first. */
	TArray<FEcoTargetSelection> TargetSelections;

	/** The targets that failed an action of the agent, tried last until forgotten (ForgetOldFailures). */
	TArray<FEcoFailedTarget> FailedTargets;

	/**
	 * The actions that failed without blaming a target, tried last by every goal
	 * until forgotten: once they succeed, or by ForgetOldFailures.
	 */
	TArray<FEcoFailedAction> FailedActions;

	/** The last switch for each of Planning.TargetKinds, at the same index; empty before the first selection. */
	TArray<FEcoTargetSwitch> LastTargetSwitches;

	/** How the running plan compared with other ways to its goal at the last re-score, for the debugger. */
	FEcoPlanComparison LastPlanComparison;

	/** The last comparison that changed the plan, for the debugger; its Goal is INDEX_NONE if none did. */
	FEcoPlanComparison LastCheaperPlan;
};
