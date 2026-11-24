// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "EcoActionDef.h"
#include "EcoFactRegistry.h"
#include "EcoWorldState.h"

/** How a planning request ended. */
enum class EEcoPlanStatus : uint8
{
	/** A plan reaches the goal; it may be empty if the goal already holds. */
	Found,

	/** No sequence of the given actions reaches the goal; a bigger budget would not help. */
	NoPlan,

	/** The search hit MaxNodes or MaxDepth first; a bigger budget might find a plan. */
	BudgetExhausted,
};

/** What a goal wants: facts that must all be true at the end of the plan. */
struct ECOPLANNER_API FEcoGoal
{
	/** Facts the plan must make true; facts not listed are ignored. */
	TArray<FEcoFactId> RequiredTrue;
};

/** Limits on one planning request, so a hard or impossible goal cannot stall a frame. */
struct ECOPLANNER_API FEcoPlanBudget
{
	/** Most search nodes expanded before giving up. */
	int32 MaxNodes = 256;

	/** Most actions in one plan. */
	int32 MaxDepth = 8;
};

/** Everything one call to the planner needs. */
struct ECOPLANNER_API FEcoPlanRequest
{
	/** The agent's facts now. */
	FEcoWorldState Current;

	/** The facts to reach. */
	FEcoGoal Goal;

	/** Actions the agent may use. A view, not a copy: the array must outlive the call. */
	TConstArrayView<FEcoActionDef> Actions;

	/** Limits for this request. */
	FEcoPlanBudget Budget;
};

/** The answer to one planning request. */
struct ECOPLANNER_API FEcoPlanResult
{
	/** How the search ended. */
	EEcoPlanStatus Status = EEcoPlanStatus::NoPlan;

	/** The plan, as indices into FEcoPlanRequest::Actions in execution order. Empty unless Status is Found. */
	TArray<FEcoActionIndex> ActionIndices;

	/** Sum of the plan's action costs; 0 for an empty plan. */
	float TotalCost = 0.f;

	/** Search nodes expanded, for budget tests, benchmarks and the debugger. */
	int32 NodesExpanded = 0;
};
