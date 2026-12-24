// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "Containers/Map.h"
#include "EcoFactRegistry.h"
#include "EcoPlanAction.h"
#include "EcoWorldCheck.h"
#include "EcoWorldState.h"
#include "Templates/TypeHash.h"

/** How a planning request ended. */
enum class EEcoPlanSearchStatus : uint8
{
	/** A plan reaches the goal; it may be empty if the goal already holds. */
	Found,

	/** No sequence of the given actions reaches the goal; a bigger budget would not help. */
	NoPlan,

	/** The search expanded MaxNodes nodes first; a bigger budget or other costs might find a plan. */
	NodeLimit,

	/** No plan has MaxDepth actions or fewer, whatever the costs; a longer one might exist. */
	DepthLimit,
};

/** What a goal wants: facts that must all be true at the end of the plan. */
struct ECOPLANNER_API FEcoPlanGoal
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
	FEcoPlanGoal Goal;

	/** Actions the search may use. A view, not a copy: the array must outlive the call. */
	TConstArrayView<FEcoPlanAction> Actions;

	/** Limits for this request. */
	FEcoPlanBudget Budget;

	/**
	 * Asked before using an action flagged bHasWorldCheck;
	 * null lets every flagged action through. Must outlive the call.
	 */
	const IEcoWorldCheck* WorldCheck = nullptr;

	/**
	 * One flag per action, at the same index: a true flag leaves the action out of this search. Empty leaves none out;
	 * flags that do not match the actions one to one are warned about and ignored. Must outlive the call.
	 */
	TConstArrayView<bool> LeftOutActions;

	/**
	 * One cost per action, at the same index, used everywhere in this search instead of the action's own;
	 * each must be above 0, except a left-out action's, which is not read. Empty uses the actions' own costs;
	 * costs that do not match the actions one to one are warned about and ignored. Must outlive the call.
	 */
	TConstArrayView<float> Costs;
};

/** A plan's action indices; plans up to the default MaxDepth of 8 need no heap allocation. */
using FEcoPlanActionIndices = TArray<FEcoActionIndex, TInlineAllocator<8>>;

/** The answer to one planning request. */
struct ECOPLANNER_API FEcoPlanResult
{
	/** How the search ended. */
	EEcoPlanSearchStatus Status = EEcoPlanSearchStatus::NoPlan;

	/** The plan, as indices into FEcoPlanRequest::Actions in execution order. Empty unless Status is Found. */
	FEcoPlanActionIndices ActionIndices;

	/** Sum of the plan's action costs; 0 for an empty plan. */
	float TotalCost = 0.f;

	/** Search nodes expanded. */
	int32 NodesExpanded = 0;
};

/** An action's facts as bit masks, and its cost in this search, as the search uses them. */
struct ECOPLANNER_API FEcoPlanActionMasks
{
	uint64 PreconditionsTrue = 0;
	uint64 PreconditionsFalse = 0;
	uint64 EffectsTrue = 0;
	uint64 EffectsFalse = 0;
	float Cost = 0.f;
};

/** One state reached by the search; the parent links form the plan. */
struct ECOPLANNER_API FEcoSearchNode
{
	/** Facts still needed true before the actions from here to the goal; bit Id for fact Id. */
	uint64 NeededTrue = 0;

	/** Facts still needed false before the actions from here to the goal; bit Id for fact Id. */
	uint64 NeededFalse = 0;

	/** Node expanded to reach this one; INDEX_NONE for the root. */
	int32 Parent = INDEX_NONE;

	/** Action applied to the parent; INDEX_NONE for the root. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Summed action cost from the root. */
	float G = 0.f;

	/** Actions from the root. */
	int32 Depth = 0;

	/** The node added before this one for the same needed facts; INDEX_NONE for the first. */
	int32 PreviousForState = INDEX_NONE;

	/** True once another node reached the same needed facts with no more actions at no higher cost. */
	bool bIsDominated = false;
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

/** A node's needed facts: every node with the same ones has the same ways on to the current state. */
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
	TArray<FEcoPlanActionMasks> ActionMasks;

	/** Every node created; a node's position is its index. */
	TArray<FEcoSearchNode> Nodes;

	/** Heap of nodes waiting to be expanded. */
	TArray<FEcoOpenEntry> Open;

	/**
	 * The last node added for each state, the start of its chain
	 * of PreviousForState links; lookups only, never iterated.
	 */
	TMap<FEcoStateKey, int32> LastNodeByState;
};
