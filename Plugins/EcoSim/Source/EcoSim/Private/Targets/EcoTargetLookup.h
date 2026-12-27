// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/ArrayView.h"

class UEcoSimSubsystem;
struct FEcoAgentState;
struct FEcoTargetList;
struct FEcoTargetPriorityContext;

/** Looks for an agent's targets when a goal needs them. FEcoAgentState::TargetSelections keeps the results. */
namespace EcoTargetLookup
{
	/**
	 * Returns how good the target in Context is for the set of target kinds at Set:
	 * the priorities that the actions of that set give it, multiplied.
	 * A priority below 0 is reported and counts as 0.
	 * An action with a Cost of 0 or less is not asked, as the planner cannot use it.
	 */
	float AskPriority(const FEcoTargetPriorityContext& Context, const int32 Set);

	/** Starts a re-score: every set of target kinds reads NotLookedFor again, and every arrival fact is false. */
	void StartRescore(FEcoAgentState& State, const double Now);

	/**
	 * Selects a target for each of Sets that still reads NotLookedFor,
	 * and updates the arrival facts. Does nothing if Targets is null.
	 */
	void LookFor(FEcoAgentState& State, const TConstArrayView<int32> Sets, const FEcoTargetList* const Targets, const double Now, const UEcoSimSubsystem* const Simulation);

	/** Selects again for every set looked for since the last re-score began. Returns true if any outcome changed. */
	bool LookAgain(FEcoAgentState& State, const FEcoTargetList& Targets, const double Now, const UEcoSimSubsystem* const Simulation);
}
