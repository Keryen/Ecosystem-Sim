// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanSearch.h"
#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "Containers/Map.h"
#include "Math/UnrealMathUtility.h"

namespace EcoPlanner::Private
{
	namespace
	{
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
		FEcoPlanActionIndices BuildPlan(const TConstArrayView<FSearchNode> Nodes, const int32 FoundIndex)
		{
			FEcoPlanActionIndices ActionIndices;
			for (int32 Index = FoundIndex; Nodes[Index].Parent != INDEX_NONE; Index = Nodes[Index].Parent)
			{
				ActionIndices.Add(Nodes[Index].Action);
			}
			return ActionIndices;
		}
	}

	struct FSearch
	{
		static FEcoPlanResult Run(const FEcoPlanRequest& Request, FEcoPlanScratch& Scratch);
	};
}

FEcoPlanResult EcoPlanner::Private::FSearch::Run(const FEcoPlanRequest& Request, FEcoPlanScratch& Scratch)
{
	// Reset first, even when no search follows, so the scratch never reports an earlier call.
	TArray<FActionMasks>& ActionMasks = Scratch.ActionMasks;
	TArray<FSearchNode>& Nodes = Scratch.Nodes;
	TArray<FOpenEntry>& Open = Scratch.Open;
	TMap<FStateKey, float>& BestCostByState = Scratch.BestCostByState;
	ActionMasks.Reset();
	Nodes.Reset();
	Open.Reset();
	BestCostByState.Reset();

	FEcoPlanResult Result;

	const uint64 Current = Request.Current.GetBits();
	const uint64 RootUnsatisfied = MakeMask(Request.Goal.RequiredTrue) & ~Current;
	if (RootUnsatisfied == 0)
	{
		Result.Status = EEcoPlanStatus::Found;
		return Result;
	}

	// Reserve only allocates when capacity is smaller; buffers still grow past MaxNodes when a search needs it.
	ActionMasks.Reserve(Request.Actions.Num());
	Nodes.Reserve(Request.Budget.MaxNodes);
	Open.Reserve(Request.Budget.MaxNodes);
	BestCostByState.Reserve(Request.Budget.MaxNodes);

	for (const FEcoActionDef& Action : Request.Actions)
	{
		ActionMasks.Add({ MakeMask(Action.Preconditions), MakeMask(Action.Effects) });
	}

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

FEcoPlanResult EcoPlanner::Plan(const FEcoPlanRequest& Request)
{
	FEcoPlanScratch Scratch;
	return Plan(Request, Scratch);
}

FEcoPlanResult EcoPlanner::Plan(const FEcoPlanRequest& Request, FEcoPlanScratch& Scratch)
{
	return Private::FSearch::Run(Request, Scratch);
}
