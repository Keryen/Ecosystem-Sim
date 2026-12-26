// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/UnrealString.h"

// Compiled only where something can read it (WITH_ECOSIM_DEBUG, set in EcoSim.Build.cs).
#if WITH_ECOSIM_DEBUG

class FArchive;
struct FEcoAgentState;
struct FEcoTargetList;

/** One need of an agent, as the debugger shows it. */
struct ECOSIM_API FEcoNeedDebugLine
{
	/** The need's tag name. */
	FString Name;

	/** The need's value now, 0 satisfied to 1 desperate. */
	float Value = 0.f;

	/** The urgency that value produces, 0 to 1. */
	float Urgency = 0.f;

	/** True if every field matches. */
	bool operator==(const FEcoNeedDebugLine& Other) const = default;
};

/** One goal of an agent at its last re-score, as the debugger shows it. */
struct ECOSIM_API FEcoGoalDebugLine
{
	/** The goal's tag name, or "(goal N, no tag)" for an untagged goal. */
	FString Name;

	/** The tag name of the need driving the goal, or "(fallback)" for a goal with no need. */
	FString NeedName;

	/** The factors behind the score and the score itself, as in FEcoGoalScore. */
	float Urgency = 0.f;
	float Weight = 0.f;
	float Inertia = 1.f;
	float Discouragement = 1.f;
	float Score = 0.f;

	/** True when the urgency is held by the running plan and the need's own is lower, as in FEcoGoalScore. */
	bool bIsUrgencyHeld = false;

	/** True for the goal the agent is pursuing. */
	bool bIsCurrent = false;

	/** True when every fact the goal requires holds, which is why it scores 0. */
	bool bIsMet = false;

	/** How planning went for the goal at the last decision, in words; empty if it was never reached. */
	FString Planning;

	/** True if every field matches. */
	bool operator==(const FEcoGoalDebugLine& Other) const = default;
};

/** One action of an agent and what it cost, as the debugger shows it. */
struct ECOSIM_API FEcoActionCostDebugLine
{
	/** The action's name. */
	FString Name;

	/**
	 * What it cost when the running plan was made; when it added to its Cost then,
	 * both parts follow in brackets: its Cost, then what it added.
	 * For an action the search left out, why instead: "no target", "target failed recently" or,
	 * for one that failed without blaming a target, "failed recently".
	 */
	FString Cost;

	/** True if every field matches. */
	bool operator==(const FEcoActionCostDebugLine& Other) const = default;
};

/** One set of an agent's target kinds, as the debugger shows it. */
struct ECOSIM_API FEcoTargetDebugLine
{
	/** The set's kind tag names, separated by commas. */
	FString Kinds;

	/** True if the last re-score looked for a target for the set. */
	bool bLookedFor = false;

	/** True if the selection at the last re-score chose a target. */
	bool bChosen = false;

	/**
	 * That selection in words: the target, its distance and priority then, and whether it had failed recently,
	 * then the nearest target passed over as out of reach;
	 * or why none was chosen, with its numbers, or why none was looked for.
	 */
	FString Selection;

	/** True when the running plan holds the target that selection chose. */
	bool bPlanHoldsSelection = false;

	/** The target the running plan holds for the set when it is not the one chosen; empty otherwise. */
	FString PlanTarget;

	/**
	 * True while the planner counts the agent as being at its target of these kinds: the one last chosen,
	 * or the one a walk has reached since. It can stay true until the next re-score after the agent leaves.
	 * Always false for a set that no action is done at.
	 */
	bool bIsAtTarget = false;

	/**
	 * The last time a running plan changed its target for the set: both targets with their priorities then,
	 * why it changed, and how long ago in seconds of simulation time; SwitchedFrom is empty if none did.
	 */
	FString SwitchedFrom;
	FString SwitchedTo;
	FString SwitchReason;
	double SecondsSinceSwitch = 0.0;

	/** True if every field matches. */
	bool operator==(const FEcoTargetDebugLine& Other) const = default;
};

/** One target an agent tries last because it failed, as the debugger shows it. */
struct ECOSIM_API FEcoFailedTargetDebugLine
{
	/** The target, by its actor's name. */
	FString Target;

	/** The name of the action that failed on it last. */
	FString Action;

	/** Why that action failed. */
	FString Reason;

	/** How long ago, in seconds of simulation time. */
	double SecondsSinceFailure = 0.0;

	/** True if every field matches. */
	bool operator==(const FEcoFailedTargetDebugLine& Other) const = default;
};

/** One action an agent tries last because it failed without blaming a target, as the debugger shows it. */
struct ECOSIM_API FEcoFailedActionDebugLine
{
	/** The action's name. */
	FString Action;

	/** Why it failed. */
	FString Reason;

	/** How long ago, in seconds of simulation time. */
	double SecondsSinceFailure = 0.0;

	/** True if every field matches. */
	bool operator==(const FEcoFailedActionDebugLine& Other) const = default;
};

/**
 * An agent's needs, goals, plan, targets and last failure in readable form: tag names and numbers,
 * never raw ids. A new field here or in the line structs must also go in its operator<< below,
 * and be set in the SurvivesSerialization test, or networked viewers get it empty.
 */
struct ECOSIM_API FEcoAgentDebugInfo
{
	/** One line per need, in definition order. */
	TArray<FEcoNeedDebugLine> Needs;

	/** One line per goal from the last re-score, best first. */
	TArray<FEcoGoalDebugLine> Goals;

	/** Seconds until the next goal re-score; 0 when it is due. */
	double SecondsToNextEvaluation = 0.0;

	/** Name of the goal the running plan serves; empty with no running plan. */
	FString PlanGoal;

	/** What the whole running plan cost when it was made, finished steps included; 0 with no running plan. */
	float PlanCost = 0.f;

	/**
	 * The goals that lost a near tie to the running plan's when it was made, each with what its own plan cost,
	 * separated by semicolons; empty with no tie or no running plan.
	 */
	FString TiedGoals;

	/** The running plan's actions, in order, finished steps included. */
	TArray<FEcoActionCostDebugLine> PlanSteps;

	/** Index into PlanSteps of the running step; INDEX_NONE with no running plan. */
	int32 CurrentStep = INDEX_NONE;

	/**
	 * How the rest of the running plan compared with other ways to its goal at the last re-score, in words:
	 * both costs, or why nothing was compared; empty with no running plan.
	 */
	FString PlanComparison;

	/** The actions of the other way whose cost PlanComparison gives, separated by commas; empty if it gives none. */
	FString OtherPlan;

	/**
	 * The other actions the running plan's goal can use (FEcoGoalMeans::Actions), in the agent's list order;
	 * empty with no running plan.
	 */
	TArray<FEcoActionCostDebugLine> OtherActions;

	/** Why the agent has no running plan, in words; empty while it has one. */
	FString NoPlanReason;

	/** How far the agent senses targets, in centimetres. */
	float SenseRange = 0.f;

	/** One line per set of the agent's target kinds, in the order its planning data lists them; empty with none. */
	TArray<FEcoTargetDebugLine> Targets;

	/**
	 * True while the agent selects the targets it looked for again at each update,
	 * as EcoAgentUpdate::IsRetryingSelection says.
	 */
	bool bRetryingSelection = false;

	/** How long the agent tries a target or an action that failed last, in seconds of simulation time. */
	float FailureMemorySeconds = 0.f;

	/** The targets it tries last, the latest failure last; one past its time stays until the next selection. */
	TArray<FEcoFailedTargetDebugLine> FailedTargets;

	/** The actions it tries last, the latest failure last; one past its time stays until the next selection. */
	TArray<FEcoFailedActionDebugLine> FailedActions;

	/** Id of the latest move the agent's locomotion took; 0 before the first, or with no locomotion. */
	uint32 MoveId = 0;

	/**
	 * How that move stands, in words: Moving, Arrived, or Failed with its reason;
	 * "none yet" or "no locomotion" without one.
	 */
	FString MoveStatus;

	/**
	 * The agent's last failed plan: its goal and action by name,
	 * the reason, and how long ago; FailedGoal is empty if none failed.
	 */
	FString FailedGoal;
	FString FailedAction;
	FString FailureReason;
	double SecondsSinceFailure = 0.0;

	/**
	 * The last plan that ended because one of its actions could no longer be done: its goal and the action it was on
	 * by name, why in words, and how long ago; StoppedGoal is empty if none did.
	 */
	FString StoppedGoal;
	FString StoppedAction;
	FString StopReason;
	double SecondsSinceStopped = 0.0;

	/**
	 * The last time a plan was changed for another one for the same goal: the goal by name, the actions left and the
	 * new ones with their costs then, why, and how long ago; ChangedPlanGoal is empty if none was.
	 */
	FString ChangedPlanGoal;
	FString ChangedPlanFrom;
	FString ChangedPlanTo;
	FString ChangedPlanReason;
	double SecondsSinceChangedPlan = 0.0;

	/** True if every field matches. */
	bool operator==(const FEcoAgentDebugInfo& Other) const = default;
};

/** Read or write the debug data, for replication to a viewer. */
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoNeedDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoGoalDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoActionCostDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoTargetDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoFailedTargetDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoFailedActionDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoAgentDebugInfo& Info);

namespace EcoDebug
{
	/**
	 * Describes an agent at Now for the debug tools,
	 * naming its targets from Targets. Reads only; usable without a world.
	 */
	ECOSIM_API FEcoAgentDebugInfo DescribeAgent(const FEcoAgentState& State, const double Now, const FEcoTargetList& Targets);
}

#endif
