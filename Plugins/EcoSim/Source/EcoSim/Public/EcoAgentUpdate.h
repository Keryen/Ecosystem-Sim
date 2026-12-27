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
	 * Runs one agent for one frame, in this order:
	 * 1. Makes false the satisfied fact of each need that reached its threshold. If any changed, a re-score is due now.
	 * 2. Runs the agent's plan (EcoPlanExecution::Tick).
	 * 3. Takes the location of the agent's actor.
	 * 4. If a re-score is due, scores the goals and updates the plan (EcoPlanExecution::UpdatePlan).
	 * If it keeps the plan, that plan can still change to a better target (FEcoAction::AcceptsNewTarget), be stopped
	 * (EcoPlanExecution::StopPlanOnTheWay) or be changed for a cheaper one (EcoPlanExecution::ChangeToCheaperPlan).
	 * The plan runs before the re-score, so a plan that ends is replaced in the same frame.
	 * The first action of the new plan starts on the next one.
	 * A re-score looks for targets only for the goals that planning gets to,
	 * and for a goal that has just failed. While IsRetryingSelection is true,
	 * the agent looks for them again at every update, and a changed outcome makes a re-score due now.
	 * Scratch is the planner's working memory, which every agent can share. Simulation can be null in tests
	 * without a world, and Targets, the world's target list, in tests that select no targets.
	 * For an agent in a store, call it during a hold (FEcoAgentStore::HoldChanges).
	 */
	ECOSIM_API void Tick(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets);

	/**
	 * True while the agent chooses its targets again at every update,
	 * because its locomotion cannot tell what it can reach.
	 * False if the locomotion gives no reason for that (MissingReason):
	 * it has a bug, and a retry would repeat its warning every frame.
	 */
	ECOSIM_API bool IsRetryingSelection(const FEcoAgentState& State);

	/**
	 * Removes the agent from Store, after ending its running action as aborted.
	 * Returns true if the handle named an agent when the call began, or one waiting to be added.
	 * It can be called from inside any action. If that action is the agent's own,
	 * it ends when its call returns (EcoPlanExecution::Abort), and the agent is no longer updated.
	 * Simulation is passed to the action's End. Null in tests without a world.
	 */
	ECOSIM_API bool Remove(FEcoAgentStore& Store, const FEcoAgentHandle Handle, const double Now, UEcoSimSubsystem* const Simulation);
}
