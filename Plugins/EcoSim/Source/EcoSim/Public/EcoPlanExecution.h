// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanCursor.h"
#include "EcoPlanTypes.h"
#include "StructUtils/InstancedStruct.h"
#include "Targets/EcoTargetList.h"

class UEcoSimSubsystem;
struct FEcoAgentState;
struct FEcoPlanScratch;

/** How the comparison of a running plan with other ways to its goal ended. */
enum class EEcoPlanComparisonOutcome : uint8
{
	/** Not compared: the plan's current action has not started yet. */
	NotStarted,

	/** Not compared: the running action does not accept a new target, so it must finish first. */
	MustFinishAction,

	/** The search found no plan. SearchStatus says how it ended. */
	NoOtherWay,

	/** The cheapest plan is what is left of the running one. */
	StillCheapest,

	/** There is another plan, but it is not cheaper by more than the margin. */
	NotClearlyCheaper,

	/** Changed to a plan that is cheaper by more than the margin. */
	ChangedForCheaper,

	/** Changed to a plan that uses no target that failed recently, as what was left of the old one did. */
	ChangedForFailedTarget,

	/** Changed to a plan with nothing that failed recently, as what was left of the old one used an action that did. */
	ChangedForFailedAction,
};

/** One comparison of a running plan with the cheapest other way to its goal. */
struct ECOSIM_API FEcoPlanComparison
{
	/** How it ended. If nothing was compared, only Goal and Time are set too. */
	EEcoPlanComparisonOutcome Outcome = EEcoPlanComparisonOutcome::NotStarted;

	/** The goal of both plans, as an index in the agent's goals; INDEX_NONE with no plan. */
	int32 Goal = INDEX_NONE;

	/** The actions of the running plan that had not finished, in order. */
	FEcoPlanActionIndices StepsLeft;

	/** What those actions cost at the time. */
	float CostLeft = 0.f;

	/** How the search for another plan ended. */
	EEcoPlanSearchStatus SearchStatus = EEcoPlanSearchStatus::NoPlan;

	/** The actions of the other plan, in order; empty if none was found. */
	FEcoPlanActionIndices OtherSteps;

	/** What the other plan cost; 0 if none was found. */
	float OtherCost = 0.f;

	/** How much cheaper the other plan had to be: the goal's Cheaper Plan Margin, raised by earlier changes. */
	float Margin = 0.f;

	/** Simulation time of the comparison. */
	double Time = 0.0;
};

/** Why the plan of a goal lost a near tie. */
enum class EEcoTieLoss : uint8
{
	/** It cost more than the plan that won. */
	CostsMore,

	/** It cost the same, and its goal ranked lower. */
	RanksLower,

	/** It used an action that failed recently, and the plan that won used nothing that did. Costs did not count. */
	UsesFailedAction,

	/** It used a target that failed recently, and the plan that won did not. Costs did not count. */
	UsesFailedTarget,
};

/** A goal that tied with the goal of an agent's plan, and lost. */
struct ECOSIM_API FEcoTiedGoal
{
	/** The goal, as an index in the agent's goals. */
	int32 Goal = INDEX_NONE;

	/** What its plan cost in all. */
	float Cost = 0.f;

	/** Why its plan lost. */
	EEcoTieLoss Loss = EEcoTieLoss::CostsMore;
};

/** The plan an agent is following, and its running action. */
struct ECOSIM_API FEcoRunningPlan
{
	/** The goal of the plan, as an index in the agent's goals; INDEX_NONE with no plan. */
	int32 Goal = INDEX_NONE;

	/**
	 * The highest urgency the goal has had at a re-score since the plan was made.
	 * The running plan's goal is scored with at least this, so that an action
	 * that relieves the goal's need does not lose to another goal before it finishes.
	 */
	float HeldUrgency = 0.f;

	/** The current step of the plan. A default cursor has completed, so an agent with no plan runs nothing. */
	FEcoPlanCursor Cursor;

	/**
	 * What each action cost in the search that made the plan,
	 * by action index: its Cost plus what it added. Empty with no plan.
	 * An action that had no target, or that the goal cannot use, may show only its Cost, as it was not asked for more.
	 */
	TArray<float> ActionCosts;

	/**
	 * True for each action that the search left out, by action index: it had no target, its target failed recently,
	 * or it failed recently itself. Only sure to be right for actions that the plan's goal can use.
	 * Empty with no plan, and for an agent with no Target Kinds if nothing was left out.
	 */
	TArray<bool> LeftOutActions;

	/** True for each of those left out because its target failed recently; empty if none was. */
	TArray<bool> FailedTargetActions;

	/** True for each of those left out only because the action itself failed recently; empty if none was. */
	TArray<bool> LeftOutForFailing;

	/**
	 * The goals that tied with this plan's goal and lost when the plan was made,
	 * best ranked first (FEcoGoalSelectionSettings::NearTieMargin).
	 * Empty if there was no tie, or once the plan is changed for another for the same goal.
	 */
	TArray<FEcoTiedGoal> TiedGoals;

	/**
	 * The target the plan holds for each set of the agent's target kinds, by set index;
	 * a default handle for the sets it does not use. Empty with no plan.
	 * It is the target chosen when the plan was made,
	 * or a better one that EcoAgentUpdate::Tick has changed it to since.
	 */
	TArray<FEcoTargetHandle> TargetHandles;

	/** True from when the current action starts until it ends. */
	bool bActionStarted = false;

	/**
	 * How many times the agent has changed target or plan on this way.
	 * Each change makes the next one harder (FEcoGoalDefinition::TargetInertia and CheaperPlanMargin),
	 * so the agent does not keep turning back and forth. 0 again once an action finishes.
	 */
	int32 TargetChanges = 0;

	/** The data of the running action, of the type the action declares; empty if no action runs or it needs none. */
	FInstancedStruct InstanceData;

	/** True during a call to the running action's Start, Tick or End. An abort then waits until the call returns. */
	bool bInActionCall = false;

	/** True if an abort was asked for during such a call. It is done as soon as the call returns. */
	bool bAbortDeferred = false;
};

namespace EcoPlanExecution
{
	/**
	 * Runs the agent's plan for one frame: starts the current action,
	 * or ticks it if it has already started. When an action succeeds, its effects are applied
	 * and the next one starts in the same frame. A plan that ends asks for a goal re-score now.
	 * If an action fails, the plan fails and its goal is discouraged.
	 * The failure is remembered against the target the action blames, or else against the action until it succeeds.
	 * Before an action starts, the plan is stopped if any action left can no longer be done:
	 * its target no longer exists, or a fact it needs would not have the right value.
	 * Arrival facts are not checked. Before each Tick, only the target of the running action is checked.
	 * Stopping is not a failure: the action ends as aborted if it had started, nothing is discouraged,
	 * and the agent keeps its goal for the re-score. FEcoGoalMemory::LastStoppedPlan keeps the reason.
	 * Simulation is the subsystem running the agent, and is null in tests without a world.
	 * Targets is the world's target list. If it is null, as in tests with no targets, no target is looked up.
	 * For an agent in a store, call it during a hold (FEcoAgentStore::HoldChanges),
	 * as its actions can add or remove agents. Outside one, it logs a warning, raises an ensure and does nothing.
	 */
	ECOSIM_API void Tick(FEcoAgentState& State, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets);

	/**
	 * Lifts the discouragement of a goal whose plan has just failed, if there is another plan for it.
	 * Call it in the update of the failure, before the goals are scored.
	 * At any other time, or if Failure Memory Seconds is 0, it does nothing.
	 * The other plan must use no target that failed recently. It must use no action that did either,
	 * unless the action that has just failed blamed its target. The goal is then planned again in the same update.
	 * The discouragement is also lifted while the locomotion cannot tell whether a target of the goal is in reach.
	 * The goal then waits one re-score interval, and this stops once it has been failing for Failure Memory Seconds.
	 * It looks in Targets for the targets of the goal that were not looked for yet. Targets is as in UpdatePlan.
	 */
	ECOSIM_API void ForgiveFailedPlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets);

	/**
	 * After a re-score, follows a plan for the best goal that scores above 0 and has one.
	 * The agent then pursues that goal, or none if no goal has a plan.
	 * The goals that tie with it (FEcoGoalSelectionSettings::NearTieMargin) are planned too. The best plan uses nothing
	 * that failed recently. After it come those that use an action that did, and then those that use a target that did.
	 * Between plans that are the same in that, the one that costs least wins, and then the one of the better goal.
	 * The running plan is kept, with its action untouched, unless its goal is met
	 * or a goal that ranks above it has a plan. Otherwise its action ends as aborted.
	 * A goal that failed recently is skipped while it waits to retry (FEcoGoalMemory::IsWaitingToRetry).
	 * While it is discouraged (FEcoGoalMemory::IsDiscouraged),
	 * it is also skipped if a plan has just failed, or if one is running whose goal is not met.
	 * A goal without a plan is not discouraged. It is skipped until something
	 * that a plan for it could use changes (FEcoGoalMemory::FindNoPlan).
	 * Targets are looked for just before the goal that needs them is planned,
	 * and for the goal of a running plan that is kept, once per re-score for each set of target kinds.
	 * A goal that planning does not get to has none looked for. An action
	 * without the target it needs is left out of the search. The new plan holds the targets chosen for its actions.
	 * Each goal is searched without the actions and targets that failed recently,
	 * then without those targets only, and then with everything, until there is a plan.
	 * Each action costs its Cost plus what its GetExtraCost returns, which is asked at most once per call.
	 * An empty plan means that the goal has nothing left to do. It completes at once and asks for no re-score.
	 * Simulation and the hold are as in Tick.
	 * Targets can be null only in tests that set State.TargetSelections themselves.
	 */
	ECOSIM_API void UpdatePlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets);

	/**
	 * At a re-score that kept the running plan, stops it if an action left can no longer be done,
	 * as Tick does before an action starts. The agent then does not walk on for nothing.
	 * It does so only if the running action has started and accepts a new target (FEcoAction::AcceptsNewTarget).
	 * Any other action finishes first. The agent has no plan until its next update, which re-scores.
	 * Call it after any change of the plan's targets, so that a target already replaced does
	 * not stop the plan. Simulation and the hold are as in Tick.
	 */
	ECOSIM_API void StopPlanOnTheWay(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList& Targets);

	/**
	 * At a re-score that kept the running plan, changes it for another plan for the same goal
	 * that is cheaper than what is left of it by more than the goal's Cheaper Plan Margin.
	 * What failed recently counts before the cost. If what is left uses a target that failed,
	 * any plan that uses none is better. If it uses an action that failed,
	 * any plan that uses neither is better. A plan is never left for one that is worse in that.
	 * It does so only if the running action has started and accepts a new target (FEcoAction::AcceptsNewTarget).
	 * That action ends as aborted. Nothing is discouraged, and the goal and its held urgency stay.
	 * The search starts from the agent's facts and uses the targets that the plan holds,
	 * so another target of the same kinds never wins here. For the other sets, it uses the targets last chosen.
	 * The arrival facts say whether the agent stands at those targets,
	 * but the running action has not arrived until it finishes.
	 * State.LastPlanComparison keeps the result, and State.LastCheaperPlan too if the plan changed.
	 * Call it after UpdatePlan, after any change of the plan's targets and after StopPlanOnTheWay,
	 * which ends a plan whose target is gone. If it still finds such a plan, it logs a warning,
	 * raises an ensure and compares nothing. Simulation and the hold are as in Tick.
	 */
	ECOSIM_API void ChangeToCheaperPlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList& Targets);

	/**
	 * Ends the agent's running action as aborted and drops its plan.
	 * This is not a failure: nothing is recorded or discouraged.
	 * If it is asked for during one of the agent's own action calls, it waits until that call returns
	 * and ignores the call's result, so End never runs twice. Simulation and the hold are as in Tick.
	 */
	ECOSIM_API void Abort(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation);
}
