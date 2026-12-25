// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanSearch.h"
#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "Containers/Map.h"
#include "Containers/UnrealString.h"
#include "EcoPlanner.h"
#include "Math/NumericLimits.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AssertionMacros.h"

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

	/**
	 * True when every id fits in a world state, 0 to MaxFacts - 1. Any other id is an unknown fact and can never become
	 * true; the registry gives INDEX_NONE to a fact past the limit.
	 */
	bool AreAllWithinFactLimit(const TConstArrayView<FEcoFactId> Facts)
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

	/** Cheapest cost per fact an action makes true, and per fact it makes false; 0 when no action does. */
	struct FCostPerFact
	{
		float MakeTrue = 0.f;
		float MakeFalse = 0.f;
	};

	/**
	 * Lowest possible cost of the facts still wrong now: each part counts the facts one kind of change must fix,
	 * times the cheapest cost per fact of that change. Neither part overestimates, so neither does the larger.
	 */
	float Heuristic(const uint64 NeededTrue, const uint64 NeededFalse, const uint64 Current, const FCostPerFact& CostPerFact)
	{
		const float ToMakeTrue = static_cast<float>(FMath::CountBits64(NeededTrue & ~Current)) * CostPerFact.MakeTrue;
		const float ToMakeFalse = static_cast<float>(FMath::CountBits64(NeededFalse & Current)) * CostPerFact.MakeFalse;
		return FMath::Max(ToMakeTrue, ToMakeFalse);
	}

	/** True when the action makes at least one needed fact right. */
	bool MakesANeededFactRight(const FEcoPlanActionMasks& Masks, const uint64 NeededTrue, const uint64 NeededFalse)
	{
		return (Masks.EffectsTrue & NeededTrue) != 0 || (Masks.EffectsFalse & NeededFalse) != 0;
	}

	/** True when the action makes at least one needed fact wrong. */
	bool MakesANeededFactWrong(const FEcoPlanActionMasks& Masks, const uint64 NeededTrue, const uint64 NeededFalse)
	{
		return (Masks.EffectsFalse & NeededTrue) != 0 || (Masks.EffectsTrue & NeededFalse) != 0;
	}

	/** True when the action makes a needed fact right and makes no needed fact wrong. */
	bool IsRelevant(const FEcoPlanActionMasks& Masks, const uint64 NeededTrue, const uint64 NeededFalse)
	{
		return MakesANeededFactRight(Masks, NeededTrue, NeededFalse) && !MakesANeededFactWrong(Masks, NeededTrue, NeededFalse);
	}

	/**
	 * Facts needed true before the action, so that NeededTrue holds after it.
	 * Facts true now stay needed: an earlier action could still make them false.
	 */
	uint64 RegressNeededTrue(const FEcoPlanActionMasks& Masks, const uint64 NeededTrue)
	{
		return (NeededTrue & ~Masks.EffectsTrue) | Masks.PreconditionsTrue;
	}

	/** Facts needed false before the action, so that NeededFalse holds after it. */
	uint64 RegressNeededFalse(const FEcoPlanActionMasks& Masks, const uint64 NeededFalse)
	{
		return (NeededFalse & ~Masks.EffectsFalse) | Masks.PreconditionsFalse;
	}

	/**
	 * True when at least one action is relevant and would give a child that needs
	 * no fact both true and false, in a state no node has reached yet.
	 */
	bool AnyActionReachesANewState(const TConstArrayView<FEcoPlanActionMasks> ActionMasks, const TMap<FEcoStateKey, int32>& LastNodeByState, const uint64 NeededTrue, const uint64 NeededFalse)
	{
		return ActionMasks.ContainsByPredicate([&LastNodeByState, NeededTrue, NeededFalse](const FEcoPlanActionMasks& Masks)
		{
			if (!IsRelevant(Masks, NeededTrue, NeededFalse))
			{
				return false;
			}

			const FEcoStateKey ChildKey{ RegressNeededTrue(Masks, NeededTrue), RegressNeededFalse(Masks, NeededFalse) };
			return (ChildKey.NeededTrue & ChildKey.NeededFalse) == 0 && !LastNodeByState.Contains(ChildKey);
		});
	}

	/**
	 * True when a node of the chain starting at LastNode already reached its state with
	 * at most Depth actions costing at most G, so a new path to that state cannot lead to a better plan.
	 */
	bool IsDominated(const TConstArrayView<FEcoSearchNode> Nodes, const int32 LastNode, const int32 Depth, const float G)
	{
		for (int32 Index = LastNode; Index != INDEX_NONE; Index = Nodes[Index].PreviousForState)
		{
			if (Nodes[Index].Depth <= Depth && Nodes[Index].G <= G)
			{
				return true;
			}
		}

		return false;
	}

	/**
	 * Flags every node of the chain starting at LastNode that needed at least Depth actions costing at least G:
	 * a new path to their state is as short and as cheap, so they need no expansion.
	 */
	void FlagDominated(const TArrayView<FEcoSearchNode> Nodes, const int32 LastNode, const int32 Depth, const float G)
	{
		for (int32 Index = LastNode; Index != INDEX_NONE; Index = Nodes[Index].PreviousForState)
		{
			Nodes[Index].bIsDominated |= Nodes[Index].Depth >= Depth && Nodes[Index].G >= G;
		}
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
	void Record(FEcoPlanTrace* const Trace, const EEcoTraceEvent Event, const FEcoActionIndex Action, const uint64 NeededTrue, const uint64 NeededFalse, const int32 Depth, const float G)
	{
#if ECOPLANNER_WITH_TRACE
		if (Trace)
		{
			Trace->Entries.Add({ Event, Action, NeededTrue, NeededFalse, Depth, G });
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
	TArray<FEcoPlanActionMasks>& ActionMasks = Scratch.ActionMasks;
	TArray<FEcoSearchNode>& Nodes = Scratch.Nodes;
	TArray<FEcoOpenEntry>& Open = Scratch.Open;
	TMap<FEcoStateKey, int32>& LastNodeByState = Scratch.LastNodeByState;
	ActionMasks.Reset();
	Nodes.Reset();
	Open.Reset();
	LastNodeByState.Reset();

	FEcoPlanResult Result;

	if (!AreAllWithinFactLimit(Request.Goal.RequiredTrue))
	{
		Result.Status = EEcoPlanSearchStatus::NoPlan;
		return Result;
	}

	const uint64 Current = Request.Current.GetBits();
	const uint64 RootNeededTrue = MakeMask(Request.Goal.RequiredTrue);
	if ((RootNeededTrue & ~Current) == 0)
	{
		Result.Status = EEcoPlanSearchStatus::Found;
		return Result;
	}

	// A negative budget would make Reserve fail fatally; it is read as 0, so nothing is expanded.
	if (Request.Budget.MaxNodes < 0 || Request.Budget.MaxDepth < 0)
	{
		const FString Message = FString::Printf(TEXT("EcoPlanner: negative budget (MaxNodes %d, MaxDepth %d) read as 0."), Request.Budget.MaxNodes, Request.Budget.MaxDepth);
		UE_LOG(LogEcoPlanner, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
	}

	const FEcoPlanBudget Budget{ .MaxNodes = FMath::Max(0, Request.Budget.MaxNodes), .MaxDepth = FMath::Max(0, Request.Budget.MaxDepth) };

	// Reserve only allocates when capacity is smaller; buffers still grow past MaxNodes when a search needs it.
	ActionMasks.Reserve(Request.Actions.Num());
	Nodes.Reserve(Budget.MaxNodes);
	Open.Reserve(Budget.MaxNodes);
	LastNodeByState.Reserve(Budget.MaxNodes);

	const bool bHasLeftOutFlags = Request.LeftOutActions.Num() == Request.Actions.Num();
	if (!Request.LeftOutActions.IsEmpty() && !bHasLeftOutFlags)
	{
		const FString Message = FString::Printf(TEXT("EcoPlanner: %d left-out flags for %d actions, so none is left out."), Request.LeftOutActions.Num(), Request.Actions.Num());
		UE_LOG(LogEcoPlanner, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
	}

	const bool bHasCosts = Request.Costs.Num() == Request.Actions.Num();
	if (!Request.Costs.IsEmpty() && !bHasCosts)
	{
		const FString Message = FString::Printf(TEXT("EcoPlanner: %d costs for %d actions, so each action's own cost is used."), Request.Costs.Num(), Request.Actions.Num());
		UE_LOG(LogEcoPlanner, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
	}

	// An unusable action gets no effects, true or false, so the search never applies it and the heuristic ignores it.
	// An unknown fact needed false is always false.
	FCostPerFact CostPerFact{ TNumericLimits<float>::Max(), TNumericLimits<float>::Max() };
	for (int32 Index = 0; Index < Request.Actions.Num(); ++Index)
	{
		const FEcoPlanAction& Action = Request.Actions[Index];
		// The request's cost when it gives one per action, otherwise the action's own.
		const float Cost = bHasCosts ? Request.Costs[Index] : Action.Cost;
		const bool bHasValidCost = Cost > 0.f;
		const bool bIsLeftOut = bHasLeftOutFlags && Request.LeftOutActions[Index];
		if (!bHasValidCost && !bIsLeftOut)
		{
			const FString Message = FString::Printf(TEXT("EcoPlanner: action %s costs %g (%s), so this search never uses it; a cost must be above 0."),
				*Action.DebugName.ToString(), Cost, Cost != Action.Cost ? TEXT("from the request") : TEXT("its own cost"));
			UE_LOG(LogEcoPlanner, Warning, TEXT("%s"), *Message);
			ensureMsgf(false, TEXT("%s"), *Message);
		}

		const bool bIsUsable = bHasValidCost && AreAllWithinFactLimit(Action.PreconditionsTrue) && !bIsLeftOut;
		const uint64 EffectsTrue = bIsUsable ? MakeMask(Action.EffectsTrue) : 0;
		const uint64 EffectsFalse = bIsUsable ? MakeMask(Action.EffectsFalse) & ~EffectsTrue : 0;
		ActionMasks.Add({ MakeMask(Action.PreconditionsTrue), MakeMask(Action.PreconditionsFalse), EffectsTrue, EffectsFalse, Cost });

		const int32 NumEffectsTrue = FMath::CountBits64(EffectsTrue);
		if (NumEffectsTrue > 0)
		{
			CostPerFact.MakeTrue = FMath::Min(CostPerFact.MakeTrue, Cost / NumEffectsTrue);
		}

		const int32 NumEffectsFalse = FMath::CountBits64(EffectsFalse);
		if (NumEffectsFalse > 0)
		{
			CostPerFact.MakeFalse = FMath::Min(CostPerFact.MakeFalse, Cost / NumEffectsFalse);
		}
	}

	// With no action of a kind, no fact of that kind can be fixed, so the bound only has to be finite.
	if (CostPerFact.MakeTrue == TNumericLimits<float>::Max())
	{
		CostPerFact.MakeTrue = 0.f;
	}

	if (CostPerFact.MakeFalse == TNumericLimits<float>::Max())
	{
		CostPerFact.MakeFalse = 0.f;
	}

	Nodes.Add({ RootNeededTrue, 0, INDEX_NONE, INDEX_NONE, 0.f, 0 });
	LastNodeByState.Add({ RootNeededTrue, 0 }, 0);
	Open.HeapPush({ Heuristic(RootNeededTrue, 0, Current, CostPerFact), 0, 0 }, FOpenEntryLess());

	bool bDepthCut = false;
	while (!Open.IsEmpty())
	{
		FEcoOpenEntry Entry;
		Open.HeapPop(Entry, FOpenEntryLess(), EAllowShrinking::No);
		const FEcoSearchNode Node = Nodes[Entry.NodeIndex]; // Copy: adding children may reallocate Nodes.

		if (Node.bIsDominated)
		{
			continue;
		}

		// Goal test on pop, so a cheaper plan still queued can win.
		const bool bHoldsNow = (Node.NeededTrue & ~Current) == 0 && (Node.NeededFalse & Current) == 0;
		if (bHoldsNow)
		{
			Result.Status = EEcoPlanSearchStatus::Found;
			Result.ActionIndices = BuildPlan(Nodes, Entry.NodeIndex);
			Result.TotalCost = Node.G;
			return Result;
		}

		if (Result.NodesExpanded >= Budget.MaxNodes)
		{
			Result.Status = EEcoPlanSearchStatus::NodeLimit;
			return Result;
		}

		++Result.NodesExpanded;
		Record(OutTrace, EEcoTraceEvent::Expanded, Node.Action, Node.NeededTrue, Node.NeededFalse, Node.Depth, Node.G);

		// At MaxDepth, children are cut. It counts as a cut only if a child's state is new:
		// one already reached has a node of its own, whose children are added or cut there.
		const int32 ChildDepth = Node.Depth + 1;
		if (ChildDepth > Budget.MaxDepth)
		{
			if (AnyActionReachesANewState(ActionMasks, LastNodeByState, Node.NeededTrue, Node.NeededFalse))
			{
				bDepthCut = true;
				Record(OutTrace, EEcoTraceEvent::DepthCut, Node.Action, Node.NeededTrue, Node.NeededFalse, Node.Depth, Node.G);
			}

			continue;
		}

		for (FEcoActionIndex ActionIndex = 0; ActionIndex < ActionMasks.Num(); ++ActionIndex)
		{
			const FEcoPlanActionMasks& Masks = ActionMasks[ActionIndex];
			if (!MakesANeededFactRight(Masks, Node.NeededTrue, Node.NeededFalse))
			{
				continue;
			}

			if (MakesANeededFactWrong(Masks, Node.NeededTrue, Node.NeededFalse))
			{
				Record(OutTrace, EEcoTraceEvent::UndoesNeededFact, ActionIndex, Node.NeededTrue, Node.NeededFalse, Node.Depth, Node.G);
				continue;
			}

			const uint64 ChildNeededTrue = RegressNeededTrue(Masks, Node.NeededTrue);
			const uint64 ChildNeededFalse = RegressNeededFalse(Masks, Node.NeededFalse);
			const float ChildG = Node.G + Masks.Cost;
			const bool bIsContradictory = (ChildNeededTrue & ChildNeededFalse) != 0;
			if (bIsContradictory)
			{
				Record(OutTrace, EEcoTraceEvent::NeedsFactBothWays, ActionIndex, ChildNeededTrue, ChildNeededFalse, ChildDepth, ChildG);
				continue;
			}

			// Both count: a cheaper path with more actions must not hide one that fits MaxDepth.
			const FEcoStateKey ChildKey{ ChildNeededTrue, ChildNeededFalse };
			const int32* const FoundNode = LastNodeByState.Find(ChildKey);
			const int32 LastNode = FoundNode ? *FoundNode : INDEX_NONE;
			if (IsDominated(Nodes, LastNode, ChildDepth, ChildG))
			{
				Record(OutTrace, EEcoTraceEvent::SkippedDominated, ActionIndex, ChildNeededTrue, ChildNeededFalse, ChildDepth, ChildG);
				continue;
			}

			// Asked last, so the check only runs for children the search would really add.
			const bool bFailsCheck = Request.Actions[ActionIndex].bHasWorldCheck && Request.WorldCheck
				&& !Request.WorldCheck->IsValid(ActionIndex, Node.NeededTrue, Node.NeededFalse);
			if (bFailsCheck)
			{
				Record(OutTrace, EEcoTraceEvent::FailedWorldCheck, ActionIndex, Node.NeededTrue, Node.NeededFalse, Node.Depth, Node.G);
				continue;
			}

			FlagDominated(Nodes, LastNode, ChildDepth, ChildG);
			const int32 ChildIndex = Nodes.Add({ ChildNeededTrue, ChildNeededFalse, Entry.NodeIndex, ActionIndex, ChildG, ChildDepth, LastNode });
			LastNodeByState.Add(ChildKey, ChildIndex);
			Open.HeapPush({ ChildG + Heuristic(ChildNeededTrue, ChildNeededFalse, Current, CostPerFact), ChildDepth, ChildIndex }, FOpenEntryLess());
		}
	}

	// A depth cut means a deeper plan might exist.
	Result.Status = bDepthCut ? EEcoPlanSearchStatus::DepthLimit : EEcoPlanSearchStatus::NoPlan;
	return Result;
}
