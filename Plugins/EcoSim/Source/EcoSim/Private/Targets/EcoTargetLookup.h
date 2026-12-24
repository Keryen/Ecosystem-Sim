// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/ArrayView.h"

class UEcoSimSubsystem;
struct FEcoAgentState;
struct FEcoTargetList;
struct FEcoTargetPriorityContext;

/** Looks for an agent's targets when a goal needs them, and keeps what it found in FEcoAgentState::TargetSelections. */
namespace EcoTargetLookup
{
	/**
	 * How good the target in Context is for the set of target kinds at Set: the priorities that every action of the set
	 * gives it, multiplied. One below 0 is reported and counts as 0. An action the planner cannot use,
	 * with a Cost of 0 or less, is not asked.
	 */
	float AskPriority(const FEcoTargetPriorityContext& Context, const int32 Set);

	/**
	 * Starts a re-score: every set of target kinds reads NotLookedFor again and its arrival facts are false.
	 * Then looks for the sets whose arrival fact a goal requires, as that goal cannot be scored without knowing
	 * whether the agent is there.
	 */
	void StartRescore(FEcoAgentState& State, const FEcoTargetList& Targets, const double Now, const UEcoSimSubsystem* const Simulation);

	/**
	 * Selects a target for each of Sets that reads NotLookedFor, and sets its arrival facts.
	 * With no Targets, as in tests that set the selections themselves, does nothing.
	 */
	void LookFor(FEcoAgentState& State, const TConstArrayView<int32> Sets, const FEcoTargetList* const Targets, const double Now, const UEcoSimSubsystem* const Simulation);

	/** Selects again for every set looked for since the last re-score began; true if the outcome of any changed. */
	bool LookAgain(FEcoAgentState& State, const FEcoTargetList& Targets, const double Now, const UEcoSimSubsystem* const Simulation);
}
