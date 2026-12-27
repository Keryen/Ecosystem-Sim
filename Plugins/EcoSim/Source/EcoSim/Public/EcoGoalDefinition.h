// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/ArrayView.h"
#include "GameplayTagContainer.h"
#include "EcoGoalDefinition.generated.h"

struct FEcoAgentState;
struct FEcoNeedDefinition;

/** A goal as designers define it: what it wants, which need drives it and how much it matters. */
USTRUCT()
struct ECOSIM_API FEcoGoalDefinition
{
	GENERATED_BODY()

	/**
	 * Returns how urgent the goal is now, from 0 to 1: the urgency of its need, 1 if it has no need, or 0 if the
	 * agent does not have that need. The goal's score is this times Weight, before any inertia or discouragement.
	 */
	float GetUrgency(const FEcoAgentState& State, const TConstArrayView<FEcoNeedDefinition> NeedDefinitions, const double Now) const;

	/** Name of the goal, under Goal. The debugger shows goals by this tag. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (Categories = "Goal"))
	FGameplayTag Tag;

	/**
	 * Facts that a plan for this goal must make true, usually its need's satisfied fact. Require what the
	 * goal achieves, not a place to be: the agent goes to a place because an action of its plan is done there.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (Categories = "Fact"))
	FGameplayTagContainer RequiredFacts;

	/**
	 * The need that makes this goal urgent. Leave it empty for a fallback goal:
	 * its score is then always its weight, so keep that weight low.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (Categories = "Need"))
	FGameplayTag Need;

	/**
	 * How much this goal matters compared with the agent's other goals. Its score is the urgency of
	 * its need times this. Use tiers: give survival goals about ten times the weight of everyday ones.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (ClampMin = "0"))
	float Weight = 1.f;

	/**
	 * How much better a new target must be before the agent leaves the one it is going to for this goal:
	 * more than this many times as good, as its actions rank targets. 1 changes to any better target,
	 * and higher values keep the agent on its way. Checked at each goal re-score.
	 * Each change on the same way makes the next one harder: twice this value after one, three times after two.
	 * Whatever this value is, the agent leaves at once a target that it can no longer reach.
	 * It also leaves one that failed recently (see Failure Memory Seconds)
	 * if it can reach another, and never changes to one that failed recently from one that did not.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (ClampMin = "1"))
	float TargetInertia = 1.5f;

	/**
	 * How much cheaper another plan for this goal must be before the agent, on its way to a target, changes to it:
	 * by more than this, in the unit of the actions' Cost, compared with what is left of its plan.
	 * At least 0.1. Higher values keep the agent on its way. Checked at each goal re-score.
	 * Each change on the same way, of target or of plan, makes the next one harder:
	 * twice this value after one, three times after two.
	 * Target Inertia, not this, decides whether to change to another target of the same Target Kinds.
	 * Whatever this value is, the agent leaves a plan that uses a target that failed recently (see Failure Memory
	 * Seconds) for any that uses none, and a plan that uses an action that failed recently for any that uses neither.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (ClampMin = "0.1"))
	float CheaperPlanMargin = 0.5f;
};
