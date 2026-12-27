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
	/** Not compared: the plan's current action has not started, as in a plan just made. */
	NotStarted,

	/** Not compared: the running action does not accept a new target, so it is finished first. */
	MustFinishAction,

	/** The search found no plan; SearchStatus says how it ended. */
	NoOtherWay,

	/** The cheapest plan found is the rest of the running one. */
	StillCheapest,

	/** Another plan was found, but not cheaper by more than the margin. */
	NotClearlyCheaper,

	/** The plan was changed for one cheaper by more than the margin. */
	ChangedForCheaper,

	/** The plan was changed for one that uses no target that failed recently, as its rest did. */
	ChangedForFailedTarget,

	/** The plan was changed for one that uses nothing that failed recently, as its rest used an action that did. */
	ChangedForFailedAction,
};

/** One comparison of a running plan with the cheapest other way to its goal, for the debugger. */
struct ECOSIM_API FEcoPlanComparison
{
	/** How it ended. With one of the outcomes not compared, only Goal and Time are set too. */
	EEcoPlanComparisonOutcome Outcome = EEcoPlanComparisonOutcome::NotStarted;

	/** The goal both plans serve, as an index into the agent's goal definitions; INDEX_NONE with no plan. */
	int32 Goal = INDEX_NONE;

	/** The running plan's actions that had not finished, in order. */
	FEcoPlanActionIndices StepsLeft;

	/** What those actions cost then. */
	float CostLeft = 0.f;

	/** How the search for another plan ended. */
	EEcoPlanSearchStatus SearchStatus = EEcoPlanSearchStatus::NoPlan;

	/** The actions of the plan it found, in order; empty if it found none. */
	FEcoPlanActionIndices OtherSteps;

	/** What the plan it found costs; 0 if it found none. */
	float OtherCost = 0.f;

	/** How much cheaper than CostLeft another plan had to be: the goal's Cheaper Plan Margin, grown by the changes. */
	float Margin = 0.f;

	/** Simulation time of the comparison. */
	double Time = 0.0;
};

/** Why a goal lost a near tie. */
enum class EEcoTieLoss : uint8
{
	/** Its plan cost more than the one followed. */
	CostsMore,

	/** Its plan cost the same, and the goal ranked lower. */
	RanksLower,

	/** Its plan used an action that failed recently, and the one followed nothing that did. Costs did not count. */
	UsesFailedAction,

	/** Its plan used a target that failed recently, and the one followed did not. Costs did not count. */
	UsesFailedTarget,
};

/** A goal that tied with the goal of an agent's plan. */
struct ECOSIM_API FEcoTiedGoal
{
	/** An index into the agent's goal definitions. */
	int32 Goal = INDEX_NONE;

	/** What its own plan cost in all when the two were compared. */
	float Cost = 0.f;

	/** Why its plan was not the one followed. */
	EEcoTieLoss Loss = EEcoTieLoss::CostsMore;
};

/** The plan an agent is following, and the action of it that is running. */
struct ECOSIM_API FEcoRunningPlan
{
	/** The goal the plan serves, as an index into the agent's goal definitions; INDEX_NONE with no plan. */
	int32 Goal = INDEX_NONE;

	/**
	 * The highest urgency the goal has had at a re-score since the plan was made.
	 * While the plan runs its goal is scored with at least this,
	 * so an action that relieves the goal's need as it runs does not lose to a rival before it finishes.
	 */
	float HeldUrgency = 0.f;

	/** Where the agent is in the plan. A default cursor has completed, so an agent with no plan runs nothing. */
	FEcoPlanCursor Cursor;

	/**
	 * What each of the agent's actions cost in the search that made the plan, at the action's index:
	 * its Cost plus what it added then. An action with no target holds its Cost alone, as it was not asked for more;
	 * so can one the plan's goal cannot use.
	 * Kept for the debugger, as what an action adds changes with the situation. Empty with no plan.
	 */
	TArray<float> ActionCosts;

	/**
	 * True at the index of each action that search left out: it had no target, or only one that failed recently,
	 * or it failed recently itself. Only the actions the plan's goal can use are sure to have been checked.
	 * Kept for the debugger. Empty with no plan, and for an agent with no Target Kinds unless an action was left out.
	 */
	TArray<bool> LeftOutActions;

	/**
	 * True at the index of each of those that had a target, but one that failed recently.
	 * Kept for the debugger. Empty with no plan, or when none was left out for that.
	 */
	TArray<bool> FailedTargetActions;

	/**
	 * True at the index of each of those left out only because it failed recently itself: it had a target if it needs
	 * one, and that target had not failed. As above, only the actions the plan's goal can use are sure to be right.
	 * Kept for the debugger. Empty with no plan, or when none was left out for that.
	 */
	TArray<bool> LeftOutForFailing;

	/**
	 * The actions that had failed recently when the plan was made. Each counts as failed until it succeeds, for as long
	 * as the agent is on its way, even once its time is over (FEcoAgentState::FailedActions),
	 * so the agent does not turn back to it.
	 * Kept when the plan is changed for another for the same goal. Empty with no plan.
	 */
	TArray<FEcoActionIndex> FailedActions;

	/**
	 * The goals that tied with the plan's own when it was made (FEcoGoalSelectionSettings::NearTieMargin),
	 * best ranked first, each with why its plan was not followed.
	 * Kept for the debugger. Empty with no plan or no tie, and once the plan is changed for another for the same goal.
	 */
	TArray<FEcoTiedGoal> TiedGoals;

	/**
	 * While the agent holds a plan, one per set of its target kinds, at the same index:
	 * for each set the plan's actions use, the target chosen for it when the plan was made, or the better one
	 * EcoAgentUpdate::Tick changed it to since; a default handle for the other sets. Empty otherwise.
	 */
	TArray<FEcoTargetHandle> TargetHandles;

	/** True from the moment the cursor's current action starts until it ends. */
	bool bActionStarted = false;

	/**
	 * How many times the agent has changed its mind on this walk: to a better target, or to a cheaper plan for
	 * the same goal. Each change makes the next one of either sort harder (FEcoGoalDefinition::TargetInertia,
	 * CheaperPlanMargin), so an agent does not keep turning back and forth. 0 again once an action finishes.
	 */
	int32 TargetChanges = 0;

	/** The running action's data, of the type the action declares; empty while no action runs or if it needs none. */
	FInstancedStruct InstanceData;

	/**
	 * True while the running action's Start, Tick or End is being called, so an abort asked for meanwhile waits for it.
	 */
	bool bInActionCall = false;

	/** True when an abort was asked for during an action call; carried out as soon as the call returns. */
	bool bAbortDeferred = false;
};

namespace EcoPlanExecution
{
	/**
	 * Runs the agent's plan for one frame: starts the current action, or ticks it if it already started. An action
	 * that finishes is ended; on success its effects are applied and the next action starts in the same frame, on
	 * failure the plan fails and its goal is discouraged. A failure is remembered against the target the action blames,
	 * or else against the action, until it succeeds. A plan that ends asks for a goal re-score now.
	 * Before an action starts, the plan is stopped if any action left can no longer be done: the target the plan holds
	 * for it no longer exists, or a fact it needs, arrival facts aside, is not as the actions before it leave it.
	 * Before each Tick, only the running action's own target is looked up. A stopped plan is no failure:
	 * its action ends as aborted if it had started, nothing is discouraged, and the agent keeps its current goal
	 * for that re-score. Why it stopped is kept in FEcoGoalMemory::LastStoppedPlan.
	 * Simulation is the subsystem running the agent, passed to its actions; null in world-free tests.
	 * Targets is the world's target list; null only in tests with no list, where no target is looked up.
	 * For an agent in a store, call it inside a hold (FEcoAgentStore::ForEach or HoldChanges,
	 * EcoAgentUpdate::Remove): its actions may add or remove agents, and only a hold keeps the store from changing
	 * under the call. Outside one it logs a warning, raises an ensure and does nothing.
	 */
	ECOSIM_API void Tick(FEcoAgentState& State, const double Now, const float DeltaSeconds, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets);

	/**
	 * In the update in which an action failed, lifts the discouragement of the plan's goal if there is another plan
	 * for it, or the locomotion cannot tell whether a target the goal can use is in reach.
	 * The other plan uses no target that failed recently and, unless the action blamed its target, no action that did.
	 * Looks in Targets for those not looked for yet.
	 * With such a plan, the goal is planned again in the same update. While the locomotion cannot tell, it waits one
	 * re-score interval first, but may interrupt another plan as if it had not failed.
	 * Does nothing at any other time, or once the goal has been failing for Failure Memory Seconds in a row.
	 * Call it before goals are scored. Targets is as in UpdatePlan.
	 */
	ECOSIM_API void ForgiveFailedPlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, const UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets);

	/**
	 * After a re-score, follows a plan for the best-ranked goal that scores above 0 and has a plan; that goal becomes
	 * the one the agent pursues. The goals that tie with it (FEcoGoalSelectionSettings::NearTieMargin) are planned too,
	 * and the best plan is followed: one that uses nothing that failed recently before one that uses an action that
	 * did, and that one before one that uses a target that did. Between plans that are the same in that,
	 * the one that costs least; if they cost the same, the better-ranked goal's.
	 * While a plan runs, only the goals ranked above its own are compared, unless its goal is met.
	 * A running plan whose goal is reached before any better goal has a plan is kept,
	 * its action untouched; otherwise its running action is ended as aborted, and its goal has no longer been failing
	 * since its first failure (FEcoGoalMemory::EndFailureRow). The same for the goal of a plan that has just failed,
	 * if it had another way and another goal's plan is followed. A goal without a plan is not discouraged:
	 * it is skipped until something it can use changes (FEcoAgentPlanning::GoalMeans): a fact changes,
	 * an action gains or loses its target, or, after a search that ran out of nodes, an action's cost changes.
	 * Just before a goal is planned, a target is looked for in Targets for each set of target kinds it can use,
	 * once per re-score; so are those of the goal whose plan is kept. None is looked for on behalf of a goal below
	 * the best one with a plan that is not compared with it, or of one that is met, waits to retry or is held back.
	 * An action whose set got no target is left out of the search;
	 * a new plan keeps, for each set its actions use, the target chosen then.
	 * Each goal is searched without the actions and targets that failed recently; if that finds no plan, without those
	 * targets only; and if that finds none either, with everything.
	 * Each action a goal can use costs its Cost plus what its GetExtraCost returns, asked at the first goal tried
	 * that can use it, whether or not a search follows, and at most once per call.
	 * Every goal tried keeps how its planning ended for the debugger. A running plan's goal
	 * scores 0 only when it is met, and its plan is then dropped unless a goal with a plan replaces it.
	 * That may be a goal that failed recently, once it no longer waits to retry (FEcoGoalMemory::IsWaitingToRetry).
	 * Such a goal is held back (FEcoGoalMemory::IsDiscouraged) while a plan runs whose goal is not met,
	 * and in the update in which a plan failed.
	 * If no goal scoring above 0 has a plan, the agent pursues no goal.
	 * An empty plan means the goal has nothing left to do: it completes at once and asks for no re-score.
	 * Simulation is passed to an action ended here; null in world-free tests.
	 * Targets is the world's target list; null only in tests that set State.TargetSelections themselves.
	 * For an agent in a store, call it inside a hold, as Tick.
	 */
	ECOSIM_API void UpdatePlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList* const Targets);

	/**
	 * At a re-score that kept the running plan, stops it if an action left can no longer be done, as Tick does before
	 * an action starts, so the agent does not walk on for nothing.
	 * Only while the running action has started and accepts a new target (FEcoAction::AcceptsNewTarget):
	 * any other finishes first. The agent then has no plan until its next update, which re-scores.
	 * Call it after any change of the plan's targets, so a target another one replaced stops nothing.
	 * Simulation is passed to the action ended; null in world-free tests.
	 * For an agent in a store, call it inside a hold, as Tick.
	 */
	ECOSIM_API void StopPlanOnTheWay(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList& Targets);

	/**
	 * At a re-score that kept the running plan, replaces it with another plan for the same goal that is clearly
	 * cheaper: by more than the goal's Cheaper Plan Margin, against what the rest of the running plan costs now.
	 * Whatever they cost, a rest that uses a target that failed recently is left for any plan that uses none,
	 * and one that uses an action of FEcoRunningPlan::FailedActions for any that uses neither;
	 * no rest is left for a plan that is worse in that.
	 * Only while the running action has started and accepts a new target (FEcoAction::AcceptsNewTarget).
	 * The search starts from the agent's facts now and plans with the targets the rest of the plan holds, so another
	 * target of the same kinds never wins here; the other sets use the target last chosen for them.
	 * Its arrival facts say whether the agent stands at those held targets,
	 * except that the running action has not arrived until it finishes.
	 * The running action ends as aborted; no goal is discouraged, and the goal and its held urgency stay.
	 * How the comparison ended is kept in State.LastPlanComparison, and a change in State.LastCheaperPlan too.
	 * Call it after UpdatePlan, after any change of the plan's targets and after StopPlanOnTheWay, which ends a plan
	 * with a target gone: called on one, it warns, raises an ensure and compares nothing.
	 * Simulation is passed to the action ended; null in world-free tests.
	 * For an agent in a store, call it inside a hold, as Tick.
	 */
	ECOSIM_API void ChangeToCheaperPlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now, UEcoSimSubsystem* const Simulation, const FEcoTargetList& Targets);

	/**
	 * Ends the agent's running action as aborted and drops its plan, as when the agent is removed. Not a failure:
	 * nothing is recorded or discouraged. Asked for during one of the agent's own action calls (an action removing
	 * its own agent), it waits until that call returns, and the call's result is ignored; End never runs twice.
	 * Simulation is passed to the action's End; null in world-free tests.
	 * For an agent in a store, call it inside a hold, as Tick.
	 */
	ECOSIM_API void Abort(FEcoAgentState& State, const double Now, UEcoSimSubsystem* const Simulation);
}
