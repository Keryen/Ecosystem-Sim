// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "Containers/Map.h"
#include "EcoActionDef.h"
#include "EcoFactRegistry.h"
#include "EcoWorldState.h"
#include "Templates/Tuple.h"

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
	/** The facts that hold now. */
	FEcoWorldState Current;

	/** The facts to reach. */
	FEcoGoal Goal;

	/** Actions the search may use. A view, not a copy: the array must outlive the call. */
	TConstArrayView<FEcoActionDef> Actions;

	/** Limits for this request. */
	FEcoPlanBudget Budget;
};

/** A plan's action indices; plans up to the default MaxDepth of 8 need no heap allocation. */
using FEcoPlanActionIndices = TArray<FEcoActionIndex, TInlineAllocator<8>>;

/** The answer to one planning request. */
struct ECOPLANNER_API FEcoPlanResult
{
	/** How the search ended. */
	EEcoPlanStatus Status = EEcoPlanStatus::NoPlan;

	/** The plan, as indices into FEcoPlanRequest::Actions in execution order. Empty unless Status is Found. */
	FEcoPlanActionIndices ActionIndices;

	/** Sum of the plan's action costs; 0 for an empty plan. */
	float TotalCost = 0.f;

	/** Search nodes expanded. */
	int32 NodesExpanded = 0;
};

/** An action's facts as bit masks, as the search uses them. */
struct ECOPLANNER_API FEcoActionMasks
{
	uint64 Preconditions = 0;
	uint64 Effects = 0;
};

/** One state reached by the search; the parent links form the plan. */
struct ECOPLANNER_API FEcoSearchNode
{
	/** Goal facts not yet true in the current state; empty when the plan is complete. */
	uint64 Unsatisfied = 0;

	/** Node expanded to reach this one; INDEX_NONE for the root. */
	int32 Parent = INDEX_NONE;

	/** Action applied to the parent; INDEX_NONE for the root. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Summed action cost from the root. */
	float G = 0.f;

	/** Actions from the root. */
	int32 Depth = 0;
};

/** An entry of the search's open list. */
struct ECOPLANNER_API FEcoOpenEntry
{
	/** G plus the heuristic. */
	float F = 0.f;

	/** Actions from the root; on equal F the shallower node goes first. */
	int32 Depth = 0;

	/** Index into the node array. */
	int32 NodeIndex = INDEX_NONE;
};

/** A state at a depth. Keying on depth too keeps a cheaper but deeper path from hiding one that fits MaxDepth. */
using FEcoStateKey = TPair<uint64, int32>;

/**
 * Search memory owned by the caller and reused across calls, so planning stops allocating once it has grown.
 * The search fills and resets these buffers; callers only read the getters.
 */
struct ECOPLANNER_API FEcoPlanScratch
{
	/** Search nodes created by the last call. */
	int32 GetNodesUsed() const
	{
		return Nodes.Num();
	}

	/** Node slots allocated; grows when a call needs more and is kept for the next call. */
	int32 GetNodeCapacity() const
	{
		return Nodes.Max();
	}

	/** Masks of the request's actions, by action index. */
	TArray<FEcoActionMasks> ActionMasks;

	/** Every node created; a node's position is its index. */
	TArray<FEcoSearchNode> Nodes;

	/** Heap of nodes waiting to be expanded. */
	TArray<FEcoOpenEntry> Open;

	/** Cheapest cost seen per state and depth; lookups only, never iterated. */
	TMap<FEcoStateKey, float> BestCostByState;
};
