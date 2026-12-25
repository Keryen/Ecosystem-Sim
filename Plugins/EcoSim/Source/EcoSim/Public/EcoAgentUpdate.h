// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

class UEcoSimSubsystem;
struct FEcoAgentHandle;
struct FEcoAgentState;
struct FEcoAgentStore;
struct FEcoPlanScratch;
struct FEcoTargetList;

namespace EcoAgentUpdate
{
	/**
	 * Runs one agent for one frame, in order: turns false the satisfied facts of needs that reached
	 * their threshold (re-scoring now if any did), runs its plan, takes its actor's location, then, if its re-score is
	 * due, re-scores its goals and updates its plan.
	 * Targets are looked for goal by goal, from the best down, and only for the goals it gets to
	 * (EcoPlanExecution::UpdatePlan). Before scoring, they are looked for only for a goal that just failed
	 * because of its target.
	 * A plan kept at that re-score changes to a clearly better target if the action that goes to it accepts one
	 * (FEcoAction::AcceptsNewTarget, FEcoGoalDefinition::TargetInertia). It is then stopped
	 * if what is left of it can no longer be done (EcoPlanExecution::StopPlanOnTheWay),
	 * or replaced if another plan for its goal is clearly cheaper (EcoPlanExecution::ChangeToCheaperPlan).
	 * While a set of target kinds reads CannotTell with a reason, every set looked for at the last re-score
	 * is looked for again at each update, and a changed outcome makes the re-score due now.
	 * Running the plan first lets a plan that ends this frame be replaced in the same frame;
	 * the new plan's first action starts on the next frame, while the actions inside one plan chain in the same frame.
	 * Scratch is the planner's reusable memory, shared by every agent.
	 * Simulation is the subsystem running the agent, passed to its actions; null in world-free tests.
	 * Targets is the world's target list, the subsystem's own; null only in tests that select nothing.
	 * For an agent in a store, call it inside a hold, as EcoPlanExecution::Tick.
	 */
	ECOSIM_API void Tick(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets);

	/**
	 * True while Tick selects the agent's targets again at each update:
	 * a selection reads CannotTell with a reason. Not for a CannotTell without a reason (MissingReason):
	 * the locomotion is broken, and a retry would repeat its warning every frame.
	 */
	ECOSIM_API bool IsRetryingSelection(const FEcoAgentState& State);

	/**
	 * Removes the agent from Store, first ending its running action as aborted while what the action
	 * holds still exists. Returns true if the handle named a living agent when the call began,
	 * even if a removal nested in its End removed it first; also true when it cancels an agent whose add still waits.
	 * Store changes asked for during the End wait until the outermost removal or loop returns,
	 * so the slots never move under a running action. Safe from inside any action, including the agent's own:
	 * there the abort waits until the action's call returns (EcoPlanExecution::Abort),
	 * and the agent is no longer updated. Simulation is passed to the action's End; null in world-free tests.
	 */
	ECOSIM_API bool Remove(FEcoAgentStore& Store, const FEcoAgentHandle Handle, const double Now, UEcoSimSubsystem* const Simulation);
}
