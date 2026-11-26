// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanSearch.h"
#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "Containers/Map.h"
#include "Math/UnrealMathUtility.h"
#include "Templates/Tuple.h"

namespace
{
	/** An action's facts as bit masks, built once per call. */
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

	/** A state at a depth. Keying on depth too keeps a cheaper but deeper path from hiding one that fits MaxDepth. */
	using FStateKey = TPair<uint64, int32>;

	/** An open-list entry. */
	struct FOpenEntry
	{
		/** G plus the heuristic. */
		float F = 0.f;

		/** Index into the node array. */
		int32 NodeIndex = INDEX_NONE;
	};

	/** Lowest F first; ties go to the older node, so the order depends only on the request. */
	struct FOpenEntryLess
	{
		bool operator()(const FOpenEntry& A, const FOpenEntry& B) const
		{
			return A.F != B.F ? A.F < B.F : A.NodeIndex < B.NodeIndex;
		}
	};

	/** The facts as a bit mask; invalid ids are skipped, as in FEcoWorldState::Set. */
	uint64 MakeMask(const TConstArrayView<FEcoFactId> Facts)
	{
		FEcoWorldState State;
		for (const FEcoFactId Fact : Facts)
		{
			State.Set(Fact, true);
		}
		return State.GetBits();
	}

	/** One per unsatisfied fact. Admissible and consistent only while each action costs at least its number of effects. */
	float Heuristic(const uint64 Unsatisfied)
	{
		return static_cast<float>(FMath::CountBits64(Unsatisfied));
	}

	/** True when at least one action makes one of the facts true. */
	bool AnyActionSatisfies(const TConstArrayView<FActionMasks> ActionMasks, const uint64 Unsatisfied)
	{
		return ActionMasks.ContainsByPredicate([Unsatisfied](const FActionMasks& Masks) { return (Masks.Effects & Unsatisfied) != 0; });
	}

	/** Parent links from the found node to the root. The search runs backwards, so this is already execution order. */
	TArray<FEcoActionIndex> BuildPlan(const TConstArrayView<FSearchNode> Nodes, const int32 FoundIndex)
	{
		TArray<FEcoActionIndex> ActionIndices;
		for (int32 Index = FoundIndex; Nodes[Index].Parent != INDEX_NONE; Index = Nodes[Index].Parent)
		{
			ActionIndices.Add(Nodes[Index].Action);
		}
		return ActionIndices;
	}
}

FEcoPlanResult EcoPlanner::Plan(const FEcoPlanRequest& Request)
{
	FEcoPlanResult Result;

	const uint64 Current = Request.Current.GetBits();
	const uint64 RootUnsatisfied = MakeMask(Request.Goal.RequiredTrue) & ~Current;
	if (RootUnsatisfied == 0)
	{
		Result.Status = EEcoPlanStatus::Found;
		return Result;
	}

	const TArray<FActionMasks> ActionMasks = [&Request]()
	{
		TArray<FActionMasks> Masks;
		Masks.Reserve(Request.Actions.Num());
		for (const FEcoActionDef& Action : Request.Actions)
		{
			Masks.Add({ MakeMask(Action.Preconditions), MakeMask(Action.Effects) });
		}
		return Masks;
	}();

	TArray<FSearchNode> Nodes;
	Nodes.Reserve(Request.Budget.MaxNodes);
	TArray<FOpenEntry> Open;
	Open.Reserve(Request.Budget.MaxNodes);
	TMap<FStateKey, float> BestCostByState; // Lookups only, never iterated.
	BestCostByState.Reserve(Request.Budget.MaxNodes);

	Nodes.Add({ RootUnsatisfied, INDEX_NONE, INDEX_NONE, 0.f, 0 });
	BestCostByState.Add(FStateKey(RootUnsatisfied, 0), 0.f);
	Open.HeapPush({ Heuristic(RootUnsatisfied), 0 }, FOpenEntryLess());

	bool bDepthCut = false;
	while (!Open.IsEmpty())
	{
		FOpenEntry Entry;
		Open.HeapPop(Entry, FOpenEntryLess(), EAllowShrinking::No);
		const FSearchNode Node = Nodes[Entry.NodeIndex]; // Copy: adding children may reallocate Nodes.

		const bool bIsStale = Node.G > BestCostByState.FindChecked(FStateKey(Node.Unsatisfied, Node.Depth));
		if (bIsStale)
		{
			continue;
		}

		// Goal test on pop, so a cheaper plan still queued can win.
		if (Node.Unsatisfied == 0)
		{
			Result.Status = EEcoPlanStatus::Found;
			Result.ActionIndices = BuildPlan(Nodes, Entry.NodeIndex);
			Result.TotalCost = Node.G;
			return Result;
		}

		if (Result.NodesExpanded >= Request.Budget.MaxNodes)
		{
			Result.Status = EEcoPlanStatus::BudgetExhausted;
			return Result;
		}
		++Result.NodesExpanded;

		// At MaxDepth, children are cut; it only counts as a cut if some action could have applied.
		const int32 ChildDepth = Node.Depth + 1;
		if (ChildDepth > Request.Budget.MaxDepth)
		{
			bDepthCut |= AnyActionSatisfies(ActionMasks, Node.Unsatisfied);
			continue;
		}

		for (FEcoActionIndex ActionIndex = 0; ActionIndex < ActionMasks.Num(); ++ActionIndex)
		{
			const FActionMasks& Masks = ActionMasks[ActionIndex];
			const bool bSatisfiesAFact = (Masks.Effects & Node.Unsatisfied) != 0;
			if (!bSatisfiesAFact)
			{
				continue;
			}

			// Facts already true now drop out; sound only while no action makes a fact false.
			const uint64 ChildUnsatisfied = ((Node.Unsatisfied & ~Masks.Effects) | Masks.Preconditions) & ~Current;
			const float ChildG = Node.G + Request.Actions[ActionIndex].Cost;

			const FStateKey ChildKey(ChildUnsatisfied, ChildDepth);
			const float* const BestCost = BestCostByState.Find(ChildKey);
			const bool bIsImprovement = BestCost == nullptr || ChildG < *BestCost;
			if (!bIsImprovement)
			{
				continue;
			}

			BestCostByState.Add(ChildKey, ChildG);
			const int32 ChildIndex = Nodes.Add({ ChildUnsatisfied, Entry.NodeIndex, ActionIndex, ChildG, ChildDepth });
			Open.HeapPush({ ChildG + Heuristic(ChildUnsatisfied), ChildIndex }, FOpenEntryLess());
		}
	}

	// A depth cut means a deeper plan might exist.
	Result.Status = bDepthCut ? EEcoPlanStatus::BudgetExhausted : EEcoPlanStatus::NoPlan;
	return Result;
}
