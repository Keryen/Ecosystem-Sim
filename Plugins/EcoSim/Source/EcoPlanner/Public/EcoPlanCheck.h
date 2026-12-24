// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/ArrayView.h"
#include "EcoFactRegistry.h"
#include "EcoPlanAction.h"
#include "EcoWorldState.h"
#include "Misc/Optional.h"

struct FEcoPlanGoal;

/** Whether the first of a plan's steps left is already being done. */
enum class EEcoFirstStep : uint8
{
	/** It is still to start, so its preconditions must hold. */
	NotStarted,

	/** It is under way, so its preconditions are not asked for again. */
	Started,
};

/** A fact that does not have the value a plan needs it to have. */
struct ECOPLANNER_API FEcoUnmetFact
{
	/** The step that needs it, as an index into the actions; INDEX_NONE if the goal does. */
	FEcoActionIndex Action = INDEX_NONE;

	/** The fact; INDEX_NONE for one the registry did not know. */
	FEcoFactId Fact = INDEX_NONE;

	/** The value needed. */
	bool bNeededValue = true;
};

namespace EcoPlanner
{
	/** Makes the action's false effects false, then its true effects true, so a fact in both ends up true. */
	ECOPLANNER_API void ApplyEffects(FEcoWorldState& Facts, const FEcoPlanAction& Action);

	/**
	 * Goes through StepsLeft from Current, on a copy, and returns the first fact in their way: one that a step needs
	 * and does not find, or that the goal requires and the steps leave false. Unset if they still reach the goal.
	 * StepsLeft are indices into Actions, in execution order; with none, only the goal is asked for.
	 * Facts true in NotChecked are never reported, whoever needs them. Asks no world check.
	 */
	ECOPLANNER_API TOptional<FEcoUnmetFact> FindUnmetFact(const FEcoWorldState& Current, const FEcoPlanGoal& Goal, TConstArrayView<FEcoPlanAction> Actions, TConstArrayView<FEcoActionIndex> StepsLeft, const EEcoFirstStep FirstStep, const FEcoWorldState& NotChecked);
}
