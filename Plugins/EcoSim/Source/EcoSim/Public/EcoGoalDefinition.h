// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/ArrayView.h"
#include "GameplayTagContainer.h"
#include "EcoGoalDefinition.generated.h"

struct FEcoAgentState;
struct FEcoNeedDefinition;

/** A goal as designers define it in a species: what it wants, which need drives it, and how much it matters. */
USTRUCT()
struct ECOSIM_API FEcoGoalDefinition
{
	GENERATED_BODY()

	/**
	 * How pressing the goal is now, from 0 to 1: the urgency of its driving need, 1 for a goal with no need (so its
	 * score is its weight), or 0 if the agent does not have the need. The goal's score is this times Weight.
	 */
	float GetUrgency(const FEcoAgentState& State, const TConstArrayView<FEcoNeedDefinition> NeedDefinitions, const double Now) const;

	/** Name of the goal, under Goal. The debugger shows goals by this tag. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (Categories = "Goal"))
	FGameplayTag Tag;

	/**
	 * Facts the agent's plan must make true to reach this goal, usually its need's satisfied fact. Require what the
	 * goal achieves, not where the agent stands: it goes to a place because an action of its plan is done there.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (Categories = "Fact"))
	FGameplayTagContainer RequiredFacts;

	/**
	 * The need that makes this goal urgent. Leave empty for a fallback goal:
	 * its score is then always its weight, so keep that weight low.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (Categories = "Need"))
	FGameplayTag Need;

	/**
	 * How much this goal matters compared with the agent's other goals; its score is its need's urgency times this.
	 * Use tiers: survival goals about ten times the weight of everyday ones.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (ClampMin = "0"))
	float Weight = 1.f;

	/**
	 * How much better a new target must be before the agent changes to it while it goes to another for this goal:
	 * more than this many times as good, as its actions rank targets. 1 changes to any better target;
	 * higher values keep the agent on its way. Checked at each goal re-score.
	 * Each change on the same way makes the next one harder: twice this value after one, three times after two.
	 * Whatever this value, a target the agent can no longer reach is left at once, as is one that failed recently
	 * (see Failure Memory Seconds) when another can be reached; and one that failed recently is never better
	 * than one that did not.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (ClampMin = "1"))
	float TargetInertia = 1.5f;

	/**
	 * How much cheaper another way to this goal must be before the agent, on its way to a target, leaves its plan
	 * for it: by more than this, in the unit of the actions' Cost, against what is left of its plan.
	 * Higher values keep the agent on its way. At least 0.1. Checked at each goal re-score.
	 * Each change on the same way, of target or of plan, makes the next one harder: twice this value after one,
	 * three times after two. Another target of the same Target Kinds is a matter for Target Inertia instead.
	 * Only between plans that are the same in what failed recently (see Failure Memory Seconds): whatever this value,
	 * a plan that uses a target that did is left for any that uses none, and one that uses an action that did
	 * for any that uses neither.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal", meta = (ClampMin = "0.1"))
	float CheaperPlanMargin = 0.5f;
};
