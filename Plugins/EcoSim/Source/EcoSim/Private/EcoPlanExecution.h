// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

class UEcoSimSubsystem;
struct FEcoAgentState;
struct FEcoPlanScratch;
struct FEcoTargetList;

namespace EcoPlanExecution
{
	/**
	 * Runs the agent's plan for one frame: starts the current action, or ticks it if it has already started.
	 * When an action succeeds, its effects are applied and the next one starts in the same frame.
	 * If an action fails, the plan fails, and UpdatePlan decides about its goal. If an action left can no longer be done,
	 * the plan is stopped, which is not a failure (FEcoGoalMemory::LastStoppedPlan).
	 * A plan that completes, fails or is stopped asks for a goal re-score now.
	 * Simulation is the subsystem running the agent, and is null in tests without a world.
	 * Targets is the world's target list. If it is null, as in tests with no targets, no target is looked up.
	 * For an agent in a store, call it only during a hold (FEcoAgentStore::HoldChanges),
	 * as its actions can add or remove agents.
	 */
	void Tick(FEcoAgentState& State, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets);

	/**
	 * After a re-score, follows a plan for the best goal that scores above 0 and has one.
	 * The agent then pursues that goal, or none if no goal has a plan.
	 * If other goals tie with it (FEcoGoalSelectionSettings::NearTieMargin), the best of their plans is followed.
	 * A plan that uses nothing that failed recently is better than one that does, and then the cheaper one is better.
	 * A running plan is kept, with its action untouched, unless its goal is met
	 * or a goal that ranks above it has a plan. If it is not kept, its action ends as aborted.
	 * After a failure, the plan's goal is planned again at once without what failed. If the failure blamed a target,
	 * other actions that failed recently can be used too. If there is no such plan,
	 * or Failure Memory Seconds is 0, the goal is discouraged (FEcoGoalMemory::RecordFailure).
	 * Goals that failed just before it are discouraged again from now (FEcoGoalMemory::RenewFailures).
	 * FEcoGoalScore::Skip says why a goal was not planned.
	 * Simulation and the hold are as in Tick. Targets is where each goal's targets are looked for,
	 * and can be null only in tests that set State.TargetSelections themselves.
	 */
	void UpdatePlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets);

	/**
	 * At a re-score that kept the running plan, stops it if an action left can no longer be done,
	 * as Tick does before an action starts. The agent then does not walk on for nothing.
	 * It does so only if the running action has started and accepts a new target (FEcoAction::AcceptsNewTarget).
	 * Any other action finishes first. The agent has no plan until its next update, which re-scores.
	 * Call it after any change of the plan's targets, so that a target already replaced does
	 * not stop the plan. Simulation and the hold are as in Tick.
	 */
	void StopPlanOnTheWay(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList& Targets);

	/**
	 * At a re-score that kept the running plan, changes it for another plan for the same goal
	 * that is cheaper than what is left of it by more than the goal's Cheaper Plan Margin.
	 * As in UpdatePlan, a plan that uses nothing that failed recently is better than one that does, whatever they cost.
	 * It does so only if the running action has started and accepts a new target (FEcoAction::AcceptsNewTarget).
	 * That action then ends as aborted, and the agent keeps its goal.
	 * State.LastPlanComparison keeps the result, and State.LastCheaperPlan too if the plan changed.
	 * Call it after any change of the plan's targets and after StopPlanOnTheWay,
	 * which ends a plan whose target is gone. Simulation and the hold are as in Tick.
	 */
	void ChangeToCheaperPlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList& Targets);

	/**
	 * Ends the agent's running action as aborted and drops its plan.
	 * This is not a failure: nothing is recorded or discouraged.
	 * If it is asked for during one of the agent's own action calls, it waits until that call returns
	 * and ignores the call's result, so End never runs twice. Simulation and the hold are as in Tick.
	 */
	void Abort(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation);
}
