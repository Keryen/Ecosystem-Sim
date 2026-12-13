// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/UnrealString.h"

class FArchive;
struct FEcoAgentState;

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

	/** True for the goal the creature is pursuing. */
	bool bIsCurrent = false;

	/** True when every fact the goal requires holds, which is why it scores 0. */
	bool bIsMet = false;

	/** How planning went for the goal at the last decision, in words (for example "plan found"); empty if it was never reached. */
	FString Planning;

	/** True if every field matches. */
	bool operator==(const FEcoGoalDebugLine& Other) const = default;
};

/**
 * A creature's needs, goals, plan and last failure in readable form: tag names and numbers, never raw ids. A new field
 * here or in the line structs must also go in its operator<< below, and be set in the SurvivesSerialization test,
 * or networked viewers get it empty.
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

	/** The running plan's actions by name, in order, finished steps included. */
	TArray<FString> PlanSteps;

	/** Index into PlanSteps of the running step; INDEX_NONE with no running plan. */
	int32 CurrentStep = INDEX_NONE;

	/** Why the creature has no running plan, in words; empty while it has one. */
	FString NoPlanReason;

	/** Id of the latest move the creature's locomotion took; 0 before the first, or with no locomotion. */
	uint32 MoveId = 0;

	/** How that move stands, in words: Moving, Arrived, or Failed with its reason; "none yet" or "no locomotion" without one. */
	FString MoveStatus;

	/** The creature's last failed plan: its goal and action by name, the reason, and how long ago; FailedGoal is empty if none failed. */
	FString FailedGoal;
	FString FailedAction;
	FString FailureReason;
	double SecondsSinceFailure = 0.0;

	/** True if every field matches. */
	bool operator==(const FEcoAgentDebugInfo& Other) const = default;
};

/** Read or write the debug data, for replication to a viewer. */
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoNeedDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoGoalDebugLine& Line);
ECOSIM_API FArchive& operator<<(FArchive& Ar, FEcoAgentDebugInfo& Info);

namespace EcoDebug
{
	/** Describes a creature at Now for the debug tools. Reads only; usable without a world. */
	ECOSIM_API FEcoAgentDebugInfo DescribeAgent(const FEcoAgentState& State, const double Now);
}
