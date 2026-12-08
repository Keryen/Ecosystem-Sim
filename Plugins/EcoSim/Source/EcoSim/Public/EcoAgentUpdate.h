// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

struct FEcoAgentState;
struct FEcoPlanScratch;

namespace EcoAgentUpdate
{
	/**
	 * Runs one creature for one frame, in order: turns false the satisfied facts of needs that reached their threshold
	 * (re-scoring now if any did), runs its plan, then, if its re-score is due, re-scores its goals and updates its plan.
	 * Running the plan first lets a plan that ends this frame be replaced in the same frame; the new plan's first action
	 * starts on the next frame, while the actions inside one plan chain in the same frame. Scratch is the planner's
	 * reusable memory, shared by every creature.
	 */
	ECOSIM_API void Tick(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const float DeltaSeconds);
}
