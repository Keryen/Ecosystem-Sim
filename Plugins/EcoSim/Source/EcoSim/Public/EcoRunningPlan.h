// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoPlanCursor.h"
#include "EcoPlanTypes.h"
#include "StructUtils/InstancedStruct.h"
#include "Targets/EcoTargetList.h"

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

/** Why a search for a plan left an action out. */
enum class EEcoLeftOutReason : uint8
{
	/** It was not left out. */
	None,

	/** It needs a target, and none was chosen. */
	NoTarget,

	/** Its target failed recently. */
	TargetFailed,

	/** It failed recently itself, and has a target or needs none. */
	ActionFailed,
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
	 * Why the search that made the plan left out each action, by action index.
	 * Only sure to be right for actions that the plan's goal can use. Empty with no plan.
	 */
	TArray<EEcoLeftOutReason> LeftOutReasons;

	/**
	 * The goals that tied with this plan's goal and lost when the plan was made,
	 * best ranked first (FEcoGoalSelectionSettings::NearTieMargin).
	 * Empty if there was no tie, or once the plan is changed for another for the same goal.
	 */
	TArray<FEcoTiedGoal> TiedGoals;

	/**
	 * The target the plan holds for each set of the agent's target kinds, by set index;
	 * a default handle for the sets it does not use. Empty with no plan.
	 * It is the target chosen when the plan was made, or another that the agent has changed to since.
	 */
	TArray<FEcoTargetHandle> TargetHandles;

	/** True from when the current action starts until it ends. */
	bool bActionStarted = false;

	/**
	 * How many times the agent has left its target or its plan for a better one on this way.
	 * Leaving one because of a recent failure counts too. Leaving a target because it is out of reach does not.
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
