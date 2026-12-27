// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/ArrayView.h"
#include "EcoFactRegistry.h"
#include "EcoPlanAction.h"
#include "EcoWorldState.h"
#include "Misc/Optional.h"

/** Whether the first of the steps left in a plan has already started. */
enum class EEcoFirstStep : uint8
{
	/** Not started yet, so its preconditions must hold. */
	NotStarted,

	/** Already running, so its preconditions are not checked again. */
	Started,
};

/** A fact without the value that a step of the plan needs. */
struct ECOPLANNER_API FEcoUnmetFact
{
	/** The action that needs the fact. */
	FEcoActionIndex Action = INDEX_NONE;

	/** The fact, or INDEX_NONE if the registry does not know it. */
	FEcoFactId Fact = INDEX_NONE;

	/** The value the action needs. */
	bool bNeededValue = true;
};

namespace EcoPlanner
{
	/** Applies the action's false effects, then its true ones, so a fact in both ends up true. */
	ECOPLANNER_API void ApplyEffects(FEcoWorldState& Facts, const FEcoPlanAction& Action);

	/**
	 * Checks that the steps left in a plan can still be done, by applying them one by one to a copy of Current.
	 * Returns the first fact that does not have the value a step needs, or nothing if every step can be done.
	 * It does not check that the plan still reaches its goal.
	 * StepsLeft holds indices into Actions, in execution order. Facts true in NotChecked are never reported.
	 */
	ECOPLANNER_API TOptional<FEcoUnmetFact> FindUnmetFact(const FEcoWorldState& Current, TConstArrayView<FEcoPlanAction> Actions, TConstArrayView<FEcoActionIndex> StepsLeft, const EEcoFirstStep FirstStep, const FEcoWorldState& NotChecked);
}
