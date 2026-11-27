// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanSearch.h"
#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "Containers/Map.h"
#include "Math/NumericLimits.h"
#include "Math/UnrealMathUtility.h"

namespace
{
	/** Lowest F first; then the shallower node, so equal-cost plans with fewer actions win; then the older node. */
	struct FOpenEntryLess
	{
		bool operator()(const FEcoOpenEntry& A, const FEcoOpenEntry& B) const
		{
			if (A.F != B.F)
			{
				return A.F < B.F;
			}
			return A.Depth != B.Depth ? A.Depth < B.Depth : A.NodeIndex < B.NodeIndex;
		}
	};

	/** True when every id fits the registry; an unknown fact can never become true. */
	bool AreAllKnown(const TConstArrayView<FEcoFactId> Facts)
	{
		return !Facts.ContainsByPredicate([](const FEcoFactId Fact) { return Fact < 0 || Fact >= FEcoFactRegistry::MaxFacts; });
	}

	/** The facts as a bit mask; unknown ids are left out, as in FEcoWorldState::Set. */
	uint64 MakeMask(const TConstArrayView<FEcoFactId> Facts)
	{
		FEcoWorldState State;
		for (const FEcoFactId Fact : Facts)
		{
			State.Set(Fact, true);
		}
		return State.GetBits();
	}

	/** Lowest possible cost of the unsatisfied facts: their number times the cheapest cost per effect, so it never overestimates. */
	float Heuristic(const uint64 Unsatisfied, const float CostPerFact)
	{
		return static_cast<float>(FMath::CountBits64(Unsatisfied)) * CostPerFact;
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

	if (!AreAllKnown(Request.Goal.RequiredTrue))
	{
		Result.Status = EEcoPlanStatus::NoPlan;
		return Result;
	}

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

	// An action needing an unknown fact gets no effects, so the search never applies it.
	float CostPerFact = TNumericLimits<float>::Max();
	for (const FEcoActionDef& Action : Request.Actions)
	{
		const uint64 Effects = AreAllKnown(Action.Preconditions) ? MakeMask(Action.Effects) : 0;
		ActionMasks.Add({ MakeMask(Action.Preconditions), Effects });

		const int32 NumEffects = FMath::CountBits64(Effects);
		if (NumEffects > 0)
		{
			CostPerFact = FMath::Min(CostPerFact, Action.Cost / NumEffects);
		}
	}
	if (CostPerFact == TNumericLimits<float>::Max())
	{
		CostPerFact = 0.f; // No action can apply, so no child is ever created.
	}

	Nodes.Add({ RootUnsatisfied, INDEX_NONE, INDEX_NONE, 0.f, 0 });
	BestCostByState.Add(FEcoStateKey(RootUnsatisfied, 0), 0.f);
	Open.HeapPush({ Heuristic(RootUnsatisfied, CostPerFact), 0, 0 }, FOpenEntryLess());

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
			Open.HeapPush({ ChildG + Heuristic(ChildUnsatisfied, CostPerFact), ChildDepth, ChildIndex }, FOpenEntryLess());
		}
	}

	// A depth cut means a deeper plan might exist.
	Result.Status = bDepthCut ? EEcoPlanStatus::BudgetExhausted : EEcoPlanStatus::NoPlan;
	return Result;
}
