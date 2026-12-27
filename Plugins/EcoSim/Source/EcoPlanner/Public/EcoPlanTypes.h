// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "Containers/Map.h"
#include "EcoFactRegistry.h"
#include "EcoPlanAction.h"
#include "EcoWorldState.h"
#include "Templates/TypeHash.h"

/** How a search ended. */
enum class EEcoPlanSearchStatus : uint8
{
	/** There is a plan. It is empty if the goal already holds. */
	Found,

	/** The actions cannot reach the goal, even with a bigger budget. */
	NoPlan,

	/** The search stopped after expanding MaxNodes nodes. A plan may still exist. */
	NodeLimit,

	/** No plan fits in MaxDepth actions. A longer one may exist. */
	DepthLimit,
};

/** What a goal asks for. */
struct ECOPLANNER_API FEcoPlanGoal
{
	/** Facts that must be true at the end of the plan. Facts not listed can have any value. */
	TArray<FEcoFactId> RequiredTrue;
};

/** Limits on one search, so that a hard goal cannot stall a frame. */
struct ECOPLANNER_API FEcoPlanBudget
{
	/** The search gives up after expanding this many nodes. */
	int32 MaxNodes = 256;

	/** The most actions a plan can have. */
	int32 MaxDepth = 8;
};

/** The input of one search. */
struct ECOPLANNER_API FEcoPlanRequest
{
	/** The facts as they are now. */
	FEcoWorldState Current;

	/** What the plan must achieve. */
	FEcoPlanGoal Goal;

	/** The actions the search can use. Not copied, so the array must outlive the call. */
	TConstArrayView<FEcoPlanAction> Actions;

	/** Limits for this request. */
	FEcoPlanBudget Budget;

	/**
	 * Optional: one flag per action, true to leave that action out of this search.
	 * Ignored with a warning if its size does not match Actions. Not copied, so it must outlive the call.
	 */
	TConstArrayView<bool> LeftOutActions;

	/**
	 * Optional: one cost per action, used in this search instead of the action's own.
	 * Each must be above 0, except for actions that are left out.
	 * Ignored with a warning if its size does not match Actions. Not copied, so it must outlive the call.
	 */
	TConstArrayView<float> Costs;
};

/** The actions of a plan, by index. Plans of up to 8 actions, the default MaxDepth, need no heap allocation. */
using FEcoPlanActionIndices = TArray<FEcoActionIndex, TInlineAllocator<8>>;

/** The outcome of one search. */
struct ECOPLANNER_API FEcoPlanResult
{
	/** How the search ended. */
	EEcoPlanSearchStatus Status = EEcoPlanSearchStatus::NoPlan;

	/** The plan, as indices into the request's Actions in execution order. Empty unless Status is Found. */
	FEcoPlanActionIndices ActionIndices;

	/** Total cost of the plan's actions. */
	float TotalCost = 0.f;

	/** Number of nodes the search expanded. */
	int32 NodesExpanded = 0;
};

/** An action as the search uses it: facts as bit masks, and the cost for this search. */
struct ECOPLANNER_API FEcoPlanActionMasks
{
	uint64 PreconditionsTrue = 0;
	uint64 PreconditionsFalse = 0;
	uint64 EffectsTrue = 0;
	uint64 EffectsFalse = 0;
	float Cost = 0.f;
};

/** A state the search reached. Following the parents gives the plan. */
struct ECOPLANNER_API FEcoSearchNode
{
	/** Facts that must be true at this point of the plan. Bit N is fact N. */
	uint64 NeededTrue = 0;

	/** Facts that must be false at this point of the plan. Bit N is fact N. */
	uint64 NeededFalse = 0;

	/** The node this one was reached from; INDEX_NONE for the root. */
	int32 Parent = INDEX_NONE;

	/** The action that connects this node to its parent; INDEX_NONE for the root. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Total cost of the actions from the root. */
	float G = 0.f;

	/** Number of actions from the root. */
	int32 Depth = 0;

	/** The previous node that needs the same facts, or INDEX_NONE if this was the first. */
	int32 PreviousForState = INDEX_NONE;

	/** True if a later node needs the same facts with no more actions and at no higher cost, so this one is skipped. */
	bool bIsDominated = false;
};

/** A node waiting to be expanded. */
struct ECOPLANNER_API FEcoOpenEntry
{
	/** Cost from the root plus the estimated cost left. The lowest goes first. */
	float F = 0.f;

	/** Number of actions from the root. On equal F, the node with fewer goes first. */
	int32 Depth = 0;

	/** Index in the node array. */
	int32 NodeIndex = INDEX_NONE;
};

/** Identifies a state by the facts it needs. */
struct ECOPLANNER_API FEcoStateKey
{
	uint64 NeededTrue = 0;
	uint64 NeededFalse = 0;

	bool operator==(const FEcoStateKey& Other) const = default;

	friend uint32 GetTypeHash(const FEcoStateKey& Key)
	{
		return HashCombineFast(GetTypeHash(Key.NeededTrue), GetTypeHash(Key.NeededFalse));
	}
};

/**
 * Working memory of the search. Keep one and pass it to every call,
 * so that planning stops allocating once the buffers have grown. Callers only need the getters.
 */
struct ECOPLANNER_API FEcoPlanScratch
{
	/** Returns the number of nodes the last search created. */
	int32 GetNodesUsed() const
	{
		return Nodes.Num();
	}

	/** Returns the number of nodes that fit without allocating. */
	int32 GetNodeCapacity() const
	{
		return Nodes.Max();
	}

	/** The request's actions as masks, by action index. */
	TArray<FEcoPlanActionMasks> ActionMasks;

	/** Every node created by the search. */
	TArray<FEcoSearchNode> Nodes;

	/** Nodes waiting to be expanded, as a heap. */
	TArray<FEcoOpenEntry> Open;

	/** The last node added for each state. The earlier ones follow through PreviousForState. */
	TMap<FEcoStateKey, int32> LastNodeByState;
};
