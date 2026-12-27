// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/UnrealString.h"

// Compiled only in builds that have debug tools. EcoSim.Build.cs sets WITH_ECOSIM_DEBUG.
#if WITH_ECOSIM_DEBUG

class FArchive;
struct FEcoAgentState;
struct FEcoTargetList;

/** One need, as the debugger shows it. */
struct ECOSIM_API FEcoNeedDebugLine
{
	/** The need's tag name. */
	FString Name;

	/** The need's value now, from 0 (satisfied) to 1 (desperate). */
	float Value = 0.f;

	/** How urgent the need is at that value, from 0 to 1. */
	float Urgency = 0.f;

	bool operator==(const FEcoNeedDebugLine& Other) const = default;
};

/** One goal at the last re-score, as the debugger shows it. */
struct ECOSIM_API FEcoGoalDebugLine
{
	/** The goal's tag name, or "(goal N, no tag)" for an untagged goal. */
	FString Name;

	/** The tag name of the goal's need, or "(fallback)" for a goal with no need. */
	FString NeedName;

	/** The score and the factors it comes from, as in FEcoGoalScore. */
	float Urgency = 0.f;
	float Weight = 0.f;
	float Inertia = 1.f;
	float Discouragement = 1.f;
	float Score = 0.f;

	/** True if the running plan holds the urgency above the need's own, as in FEcoGoalScore. */
	bool bIsUrgencyHeld = false;

	/** True for the goal the agent is pursuing. */
	bool bIsCurrent = false;

	/** True if every fact the goal requires holds, so its score is 0. */
	bool bIsMet = false;

	/** How planning went for the goal at the last re-score, in words. Empty if planning did not get to it. */
	FString Planning;

	bool operator==(const FEcoGoalDebugLine& Other) const = default;
};

/** One action and what it cost, as the debugger shows it. */
struct ECOSIM_API FEcoActionCostDebugLine
{
	/** The action's name. */
	FString Name;

	/**
	 * What the action cost when the running plan was made.
	 * If it added something to its Cost, both follow in brackets: its Cost, then what it added.
	 * If the search left the action out, this says why instead.
	 */
	FString Cost;

	bool operator==(const FEcoActionCostDebugLine& Other) const = default;
};

/** One set of target kinds, as the debugger shows it. */
struct ECOSIM_API FEcoTargetDebugLine
{
	/** The names of the set's tags, separated by commas. */
	FString Kinds;

	/** True if the last re-score looked for a target for the set. */
	bool bLookedFor = false;

	/** True if the last re-score chose a target for the set. */
	bool bChosen = false;

	/**
	 * The result of that selection in words.
	 * If it chose a target: the target, its distance and priority at the time,
	 * whether it had failed recently, and the nearest target skipped because it was out of reach.
	 * Otherwise: why it chose none, with the numbers behind it, or why no target was looked for.
	 */
	FString Selection;

	/** True if the running plan holds the target that was chosen. */
	bool bPlanHoldsSelection = false;

	/** The target the running plan holds for the set, if it is not the one chosen; empty otherwise. */
	FString PlanTarget;

	/**
	 * True while the planner counts the agent as being at its target of these kinds: the last one chosen,
	 * or the one a walk has reached since. It can stay true after the agent leaves, until the next re-score.
	 * Always false for a set that no action is done at.
	 */
	bool bIsAtTarget = false;

	/**
	 * The last time a running plan changed its target for the set: both targets with their priorities at the time,
	 * the reason, and how long ago in seconds of simulation time. SwitchedFrom is empty if it never happened.
	 */
	FString SwitchedFrom;
	FString SwitchedTo;
	FString SwitchReason;
	double SecondsSinceSwitch = 0.0;

	bool operator==(const FEcoTargetDebugLine& Other) const = default;
};

/** One target that the agent tries last because an action failed on it, as the debugger shows it. */
struct ECOSIM_API FEcoFailedTargetDebugLine
{
	/** The name of the target's actor. */
	FString Target;

	/** The name of the last action that failed on it. */
	FString Action;

	/** Why that action failed. */
	FString Reason;

	/** How long ago, in seconds of simulation time. */
	double SecondsSinceFailure = 0.0;

	bool operator==(const FEcoFailedTargetDebugLine& Other) const = default;
};

/** One action that the agent tries last because it failed without blaming a target, as the debugger shows it. */
struct ECOSIM_API FEcoFailedActionDebugLine
{
	/** The action's name. */
	FString Action;

	/** Why it failed. */
	FString Reason;

	/** How long ago, in seconds of simulation time. */
	double SecondsSinceFailure = 0.0;

	bool operator==(const FEcoFailedActionDebugLine& Other) const = default;
};

/**
 * An agent described for the debug tools: its needs, goals,
 * plan, targets and last failure, with names instead of raw ids.
 * A new field here or in the structs above must also be added to its operator<< below
 * and set in the SurvivesSerialization test, or networked viewers get it empty.
 */
struct ECOSIM_API FEcoAgentDebugInfo
{
	/** One line per need, in the order of the definitions. */
	TArray<FEcoNeedDebugLine> Needs;

	/** One line per goal at the last re-score, best first. */
	TArray<FEcoGoalDebugLine> Goals;

	/** Seconds until the next goal re-score; 0 when it is due. */
	double SecondsToNextEvaluation = 0.0;

	/** Name of the goal the running plan serves; empty with no running plan. */
	FString PlanGoal;

	/** What the whole running plan cost when it was made, finished actions included; 0 with no running plan. */
	float PlanCost = 0.f;

	/**
	 * The goals whose plans lost a near tie when the running plan was made, each with what its plan cost,
	 * separated by semicolons. Empty if there was no tie or there is no running plan.
	 */
	FString TiedGoals;

	/** The actions of the running plan in order, finished ones included. */
	TArray<FEcoActionCostDebugLine> PlanSteps;

	/** Index of the running action in PlanSteps; INDEX_NONE with no running plan. */
	int32 CurrentStep = INDEX_NONE;

	/**
	 * How what is left of the running plan compared with other ways to its goal at the last re-score,
	 * in words: both costs, or why nothing was compared. Empty with no running plan.
	 */
	FString PlanComparison;

	/** The actions of the other plan whose cost PlanComparison gives, separated by commas; empty if it gives none. */
	FString OtherPlan;

	/** The other actions that a plan for the same goal could use, in the agent's order. Empty with no running plan. */
	TArray<FEcoActionCostDebugLine> OtherActions;

	/** Why the agent has no running plan, in words; empty while it has one. */
	FString NoPlanReason;

	/** How far the agent senses targets, in centimetres. */
	float SenseRange = 0.f;

	/** One line per set of target kinds, in the order of FEcoAgentPlanning::TargetKinds; empty if there are none. */
	TArray<FEcoTargetDebugLine> Targets;

	/** True while the agent chooses its targets again at every update (EcoAgentUpdate::IsRetryingSelection). */
	bool bRetryingSelection = false;

	/** How long the agent tries last what failed, in seconds of simulation time. */
	float FailureMemorySeconds = 0.f;

	/** The targets it tries last, the latest failure at the end. One whose time is up stays until the next look. */
	TArray<FEcoFailedTargetDebugLine> FailedTargets;

	/** The actions it tries last, the latest failure at the end. One whose time is up stays until the next look. */
	TArray<FEcoFailedActionDebugLine> FailedActions;

	/** Id of the latest move of the agent's locomotion; 0 before the first, or with no locomotion. */
	uint32 MoveId = 0;

	/** The state of that move in words, with the reason if it failed. Without a move, it says why there is none. */
	FString MoveStatus;

	/** The last plan that failed: its goal, action and reason, and how long ago. FailedGoal is empty if none has. */
	FString FailedGoal;
	FString FailedAction;
	FString FailureReason;
	double SecondsSinceFailure = 0.0;

	/**
	 * The last plan that was stopped because one of its actions could no longer be done:
	 * its goal, the action it was on, the reason and how long ago. StoppedGoal is empty if none was.
	 */
	FString StoppedGoal;
	FString StoppedAction;
	FString StopReason;
	double SecondsSinceStopped = 0.0;

	/**
	 * The last time a plan was changed for another one for the same goal: the goal, the actions left and the new ones
	 * with their costs at the time, the reason and how long ago. ChangedPlanGoal is empty if it never happened.
	 */
	FString ChangedPlanGoal;
	FString ChangedPlanFrom;
	FString ChangedPlanTo;
	FString ChangedPlanReason;
	double SecondsSinceChangedPlan = 0.0;

	bool operator==(const FEcoAgentDebugInfo& Other) const = default;
};

/** Reads or writes the debug data, to replicate it to a viewer. */
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoNeedDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoGoalDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoActionCostDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoTargetDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoFailedTargetDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoFailedActionDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoAgentDebugInfo& Info);

namespace EcoDebug
{
	/** Describes an agent at Now for the debug tools, naming its targets from Targets. It needs no world. */
	ECOSIM_API FEcoAgentDebugInfo DescribeAgent(const FEcoAgentState& State, const double Now, const FEcoTargetList& Targets);
}

#endif
