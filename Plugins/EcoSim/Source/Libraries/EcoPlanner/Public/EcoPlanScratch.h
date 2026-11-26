// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/Map.h"
#include "EcoActionDef.h"
#include "Templates/Tuple.h"

/** The search's internal types, here only so FEcoPlanScratch can hold them. */
namespace EcoPlanner::Private
{
	/** An action's facts as bit masks. */
	struct FActionMasks
	{
		uint64 Preconditions = 0;
		uint64 Effects = 0;
	};

	/** One state reached by the search; the parent links form the plan. */
	struct FSearchNode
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

	/** An open-list entry. */
	struct FOpenEntry
	{
		/** G plus the heuristic. */
		float F = 0.f;

		/** Index into the node array. */
		int32 NodeIndex = INDEX_NONE;
	};

	/** A state at a depth. Keying on depth too keeps a cheaper but deeper path from hiding one that fits MaxDepth. */
	using FStateKey = TPair<uint64, int32>;

	/** Runs the search on a scratch; defined in EcoPlanSearch.cpp. */
	struct FSearch;
}

/** Search memory owned by the caller and reused across calls, so planning stops allocating once it has grown. */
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

private:
	friend struct EcoPlanner::Private::FSearch;

	/** Masks of the request's actions, by action index. */
	TArray<EcoPlanner::Private::FActionMasks> ActionMasks;

	/** Every node created; a node's position is its index. */
	TArray<EcoPlanner::Private::FSearchNode> Nodes;

	/** Heap of nodes waiting to be expanded. */
	TArray<EcoPlanner::Private::FOpenEntry> Open;

	/** Cheapest cost seen per state and depth; lookups only, never iterated. */
	TMap<EcoPlanner::Private::FStateKey, float> BestCostByState;
};
