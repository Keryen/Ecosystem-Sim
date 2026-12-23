// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/UnrealString.h"

// Compiled only where something can read it (WITH_ECOSIM_DEBUG, set in EcoSim.Build.cs).
#if WITH_ECOSIM_DEBUG

class FArchive;
struct FEcoAgentState;
struct FEcoTargetList;

/** One need of a creature, as the debugger shows it. */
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

/** One goal of a creature at its last re-score, as the debugger shows it. */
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

	/** True for the goal the creature is pursuing. */
	bool bIsCurrent = false;

	/** True when every fact the goal requires holds, which is why it scores 0. */
	bool bIsMet = false;

	/** How planning went for the goal at the last decision, in words; empty if it was never reached. */
	FString Planning;

	/** True if every field matches. */
	bool operator==(const FEcoGoalDebugLine& Other) const = default;
};

/** One action of a creature and what it cost, as the debugger shows it. */
struct ECOSIM_API FEcoActionCostDebugLine
{
	/** The action's name. */
	FString Name;

	/**
	 * What it cost when the running plan was made; when it added to its Cost then,
	 * both parts follow in brackets: its Cost, then what it added. "no target" if the search left it out for that.
	 */
	FString Cost;

	/** True if every field matches. */
	bool operator==(const FEcoActionCostDebugLine& Other) const = default;
};

/** One set of a creature's target kinds, as the debugger shows it. */
struct ECOSIM_API FEcoTargetDebugLine
{
	/** The set's kind tag names, separated by commas. */
	FString Kinds;

	/** True if the selection at the last re-score chose a target. */
	bool bChosen = false;

	/**
	 * That selection in words: the target, its distance then and whether the creature stood at it,
	 * or why none was chosen, with its numbers.
	 */
	FString Selection;

	/** True when the running plan holds the target that selection chose. */
	bool bPlanHoldsSelection = false;

	/** The target the running plan holds for the set when it is not the one chosen; empty otherwise. */
	FString PlanTarget;

	/** The arrival facts that follow the set, each with its value now, separated by commas; empty with none. */
	FString ArrivalFacts;

	/** True if every field matches. */
	bool operator==(const FEcoTargetDebugLine& Other) const = default;
};

/**
 * A creature's needs, goals, plan, targets and last failure in readable form: tag names and numbers,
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

	/** The running plan's actions, in order, finished steps included. */
	TArray<FEcoActionCostDebugLine> PlanSteps;

	/** Index into PlanSteps of the running step; INDEX_NONE with no running plan. */
	int32 CurrentStep = INDEX_NONE;

	/** The creature's actions that are not in the running plan, in its list's order; empty with no running plan. */
	TArray<FEcoActionCostDebugLine> OtherActions;

	/** Why the creature has no running plan, in words; empty while it has one. */
	FString NoPlanReason;

	/** How far the creature senses targets, in centimetres. */
	float SenseRange = 0.f;

	/** One line per set of the creature's target kinds, in the order its planning data lists them; empty with none. */
	TArray<FEcoTargetDebugLine> Targets;

	/**
	 * True while the creature selects its targets again at each update, as EcoAgentUpdate::IsRetryingSelection says.
	 */
	bool bRetryingSelection = false;

	/** Id of the latest move the creature's locomotion took; 0 before the first, or with no locomotion. */
	uint32 MoveId = 0;

	/**
	 * How that move stands, in words: Moving, Arrived, or Failed with its reason;
	 * "none yet" or "no locomotion" without one.
	 */
	FString MoveStatus;

	/**
	 * The creature's last failed plan: its goal and action by name,
	 * the reason, and how long ago; FailedGoal is empty if none failed.
	 */
	FString FailedGoal;
	FString FailedAction;
	FString FailureReason;
	double SecondsSinceFailure = 0.0;

	/**
	 * The last plan that ended because its action's target no longer existed: its goal and action by name,
	 * and how long ago; LostTargetGoal is empty if none did.
	 */
	FString LostTargetGoal;
	FString LostTargetAction;
	double SecondsSinceLostTarget = 0.0;

	/** True if every field matches. */
	bool operator==(const FEcoAgentDebugInfo& Other) const = default;
};

/** Read or write the debug data, for replication to a viewer. */
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoNeedDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoGoalDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoActionCostDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoTargetDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoAgentDebugInfo& Info);

namespace EcoDebug
{
	/**
	 * Describes a creature at Now for the debug tools,
	 * naming its targets from Targets. Reads only; usable without a world.
	 */
	ECOSIM_API FEcoAgentDebugInfo DescribeAgent(const FEcoAgentState& State, const double Now, const FEcoTargetList& Targets);
}

#endif
