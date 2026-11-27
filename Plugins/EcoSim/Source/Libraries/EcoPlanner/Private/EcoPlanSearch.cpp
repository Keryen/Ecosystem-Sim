// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanSearch.h"
#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "Containers/Map.h"
#include "Math/UnrealMathUtility.h"

namespace
{
	/** Lowest F first; ties go to the older node, so the order depends only on the request. */
	struct FOpenEntryLess
	{
		bool operator()(const FEcoOpenEntry& A, const FEcoOpenEntry& B) const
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
	bool AnyActionSatisfies(const TConstArrayView<FEcoActionMasks> ActionMasks, const uint64 Unsatisfied)
	{
		return ActionMasks.ContainsByPredicate([Unsatisfied](const FEcoActionMasks& Masks) { return (Masks.Effects & Unsatisfied) != 0; });
	}

	/** Parent links from the found node to the root. The search runs backwards, so this is already execution order. */
	FEcoPlanActionIndices BuildPlan(const TConstArrayView<FEcoSearchNode> Nodes, const int32 FoundIndex)
	{
		FEcoPlanActionIndices ActionIndices;
		for (int32 Index = FoundIndex; Nodes[Index].Parent != INDEX_NONE; Index = Nodes[Index].Parent)
		{
			ActionIndices.Add(Nodes[Index].Action);
		}
		return ActionIndices;
	}

	/** Adds a step to the trace, if one was passed; compiled out without ECOPLANNER_WITH_TRACE. */
	void Record(FEcoPlanTrace* const Trace, const EEcoTraceEvent Event, const FEcoActionIndex Action, const uint64 Unsatisfied, const int32 Depth, const float G)
	{
#if ECOPLANNER_WITH_TRACE
		if (Trace)
		{
			Trace->Entries.Add({ Event, Action, Unsatisfied, Depth, G });
		}
#endif
	}
}

FEcoPlanResult EcoPlanner::Plan(const FEcoPlanRequest& Request)
{
	FEcoPlanScratch Scratch;
	return Plan(Request, Scratch);
}

FEcoPlanResult EcoPlanner::Plan(const FEcoPlanRequest& Request, FEcoPlanScratch& Scratch, FEcoPlanTrace* const OutTrace)
{
	if (OutTrace)
	{
		OutTrace->Entries.Reset();
	}

	// Reset first, even when no search follows, so the scratch never reports an earlier call.
	TArray<FEcoActionMasks>& ActionMasks = Scratch.ActionMasks;
	TArray<FEcoSearchNode>& Nodes = Scratch.Nodes;
	TArray<FEcoOpenEntry>& Open = Scratch.Open;
	TMap<FEcoStateKey, float>& BestCostByState = Scratch.BestCostByState;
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
	BestCostByState.Add(FEcoStateKey(RootUnsatisfied, 0), 0.f);
	Open.HeapPush({ Heuristic(RootUnsatisfied), 0 }, FOpenEntryLess());

	bool bDepthCut = false;
	while (!Open.IsEmpty())
	{
		FEcoOpenEntry Entry;
		Open.HeapPop(Entry, FOpenEntryLess(), EAllowShrinking::No);
		const FEcoSearchNode Node = Nodes[Entry.NodeIndex]; // Copy: adding children may reallocate Nodes.

		const bool bIsStale = Node.G > BestCostByState.FindChecked(FEcoStateKey(Node.Unsatisfied, Node.Depth));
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
		Record(OutTrace, EEcoTraceEvent::Expanded, Node.Action, Node.Unsatisfied, Node.Depth, Node.G);

		// At MaxDepth, children are cut; it only counts as a cut if some action could have applied.
		const int32 ChildDepth = Node.Depth + 1;
		if (ChildDepth > Request.Budget.MaxDepth)
		{
			if (AnyActionSatisfies(ActionMasks, Node.Unsatisfied))
			{
				bDepthCut = true;
				Record(OutTrace, EEcoTraceEvent::DepthCut, Node.Action, Node.Unsatisfied, Node.Depth, Node.G);
			}
			continue;
		}

		for (FEcoActionIndex ActionIndex = 0; ActionIndex < ActionMasks.Num(); ++ActionIndex)
		{
			const FEcoActionMasks& Masks = ActionMasks[ActionIndex];
			const bool bSatisfiesAFact = (Masks.Effects & Node.Unsatisfied) != 0;
			if (!bSatisfiesAFact)
			{
				continue;
			}

			// Facts already true now drop out; sound only while no action makes a fact false.
			const uint64 ChildUnsatisfied = ((Node.Unsatisfied & ~Masks.Effects) | Masks.Preconditions) & ~Current;
			const float ChildG = Node.G + Request.Actions[ActionIndex].Cost;

			const FEcoStateKey ChildKey(ChildUnsatisfied, ChildDepth);
			const float* const BestCost = BestCostByState.Find(ChildKey);
			const bool bIsImprovement = BestCost == nullptr || ChildG < *BestCost;
			if (!bIsImprovement)
			{
				Record(OutTrace, EEcoTraceEvent::SkippedNotCheaper, ActionIndex, ChildUnsatisfied, ChildDepth, ChildG);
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
