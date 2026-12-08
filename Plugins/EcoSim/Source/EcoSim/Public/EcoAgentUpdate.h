// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

class UEcoSimSubsystem;
struct FEcoAgentHandle;
struct FEcoAgentState;
struct FEcoAgentStore;
struct FEcoPlanScratch;

namespace EcoAgentUpdate
{
	/**
	 * Runs one creature for one frame, in order: turns false the satisfied facts of needs that reached their threshold
	 * (re-scoring now if any did), runs its plan, then, if its re-score is due, re-scores its goals and updates its plan.
	 * Running the plan first lets a plan that ends this frame be replaced in the same frame; the new plan's first action
	 * starts on the next frame, while the actions inside one plan chain in the same frame. Scratch is the planner's
	 * reusable memory, shared by every creature. Simulation is the subsystem running the creature, passed to its
	 * actions; null in world-free tests.
	 */
	ECOSIM_API void Tick(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation);

	/**
	 * Removes the creature from Store, first ending its running action as aborted while what the action holds still
	 * exists; false if the handle finds nothing. Safe from inside any action, including the creature's own: there the
	 * abort waits until the action's call returns (EcoPlanExecution::Abort), and the creature is no longer updated.
	 * Simulation is passed to the action's End; null in world-free tests.
	 */
	ECOSIM_API bool Remove(FEcoAgentStore& Store, const FEcoAgentHandle& Handle, const double Now, UEcoSimSubsystem* const Simulation);
}
