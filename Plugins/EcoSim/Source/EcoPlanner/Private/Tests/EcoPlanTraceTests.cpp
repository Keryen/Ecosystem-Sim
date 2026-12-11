// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanAction.h"
#include "EcoPlannerTests.h"
#include "EcoPlanSearch.h"
#include "EcoPlanTrace.h"
#include "EcoPlanTypes.h"
#include "EcoWorldCheck.h"
#include "EcoWorldState.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Recording tests need tracing on; the reset and result tests below hold either way.
#if ECOPLANNER_WITH_TRACE

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_RecordsExpandedNodes, EcoPlannerTests::FTestBase, "EcoSim.Planner.Trace.RecordsExpandedNodes", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_RecordsExpandedNodes::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	constexpr FEcoActionIndex DrinkIndex = 2;

	const TArray<FEcoPlanAction> Actions = {
		{ .EffectsTrue = { KnowsWater }, .Cost = 5.f },
		{ .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	FEcoWorldState WaterKnown;
	WaterKnown.Set(KnowsWater, true);
	const FEcoPlanRequest Request{ WaterKnown, FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(Request, Scratch, &Trace);

	if (!TestEqual(TEXT("Two nodes are expanded: the goal, then AtWater"), Trace.Entries.Num(), 2))
	{
		return true;
	}

	const FEcoTraceEntry& Root = Trace.Entries[0];
	TestTrue(TEXT("The first entry is an expansion"), Root.Event == EEcoTraceEvent::Expanded);
	TestEqual(TEXT("The root has no producing action"), Root.Action, INDEX_NONE);
	TestTrue(TEXT("The root needs Hydrated"), Root.NeededTrue == (static_cast<uint64>(1) << Hydrated) && Root.NeededFalse == 0);
	TestEqual(TEXT("The root is at depth 0"), Root.Depth, 0);

	const FEcoTraceEntry& Child = Trace.Entries[1];
	TestTrue(TEXT("The second entry is an expansion"), Child.Event == EEcoTraceEvent::Expanded);
	TestEqual(TEXT("Drink produced it"), Child.Action, DrinkIndex);
	TestTrue(TEXT("It needs AtWater"), Child.NeededTrue == (static_cast<uint64>(1) << AtWater));
	TestEqual(TEXT("It is at depth 1"), Child.Depth, 1);
	TestEqual(TEXT("It cost Drink's 1"), Child.G, 1.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_RecordsSkippedPath, EcoPlannerTests::FTestBase, "EcoSim.Planner.Trace.RecordsSkippedPath", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_RecordsSkippedPath::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	constexpr FEcoActionIndex RiverIndex = 1;

	// Puddle and River both reach the empty state at depth 1; River, costlier and second, is skipped.
	const TArray<FEcoPlanAction> Actions = {
		{ .EffectsTrue = { Hydrated }, .Cost = 2.f },
		{ .EffectsTrue = { Hydrated }, .Cost = 5.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(Request, Scratch, &Trace);

	const bool bRecordsRiver = Trace.Entries.ContainsByPredicate([](const FEcoTraceEntry& Entry)
	{
		return Entry.Event == EEcoTraceEvent::SkippedNotCheaper && Entry.Action == RiverIndex && Entry.NeededTrue == 0
			&& Entry.Depth == 1 && Entry.G == 5.f;
	});
	TestTrue(TEXT("River's path is recorded as skipped: a cheaper path to the same state exists"), bRecordsRiver);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_RecordsDepthCut, EcoPlannerTests::FTestBase, "EcoSim.Planner.Trace.RecordsDepthCut", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_RecordsDepthCut::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;

	const TArray<FEcoPlanAction> Actions = {
		{ .EffectsTrue = { KnowsWater }, .Cost = 5.f },
		{ .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 2;

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(Request, Scratch, &Trace);

	const bool bRecordsCut = Trace.Entries.ContainsByPredicate([](const FEcoTraceEntry& Entry)
	{
		return Entry.Event == EEcoTraceEvent::DepthCut && Entry.NeededTrue == (static_cast<uint64>(1) << KnowsWater) && Entry.Depth == 2;
	});
	TestTrue(TEXT("The node still needing KnowsWater at MaxDepth records a depth cut"), bRecordsCut);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_RecordsNeededFalse, EcoPlannerTests::FTestBase, "EcoSim.Planner.Trace.RecordsNeededFalse", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_RecordsNeededFalse::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Scared = 0;
	constexpr FEcoFactId Hydrated = 1;
	constexpr FEcoActionIndex DrinkIndex = 1;

	const TArray<FEcoPlanAction> Actions = {
		{ .EffectsFalse = { Scared }, .Cost = 1.f },
		{ .PreconditionsFalse = { Scared }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	FEcoWorldState ScaredNow;
	ScaredNow.Set(Scared, true);
	const FEcoPlanRequest Request{ ScaredNow, FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(Request, Scratch, &Trace);

	const bool bRecordsScared = Trace.Entries.ContainsByPredicate([](const FEcoTraceEntry& Entry)
	{
		return Entry.Event == EEcoTraceEvent::Expanded && Entry.Action == DrinkIndex && Entry.NeededTrue == 0
			&& Entry.NeededFalse == (static_cast<uint64>(1) << Scared);
	});
	TestTrue(TEXT("The node Drink produced is recorded as needing Scared false"), bRecordsScared);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_RecordsFailedWorldCheck, EcoPlannerTests::FTestBase, "EcoSim.Planner.Trace.RecordsFailedWorldCheck", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_RecordsFailedWorldCheck::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Fed = 0;
	constexpr FEcoActionIndex HuntIndex = 1;

	/** No prey is in reach. */
	struct FNoPrey final : IEcoWorldCheck
	{
		bool IsValid(const FEcoActionIndex Action, const uint64 NeededTrue, const uint64 NeededFalse) const override
		{
			return Action != HuntIndex;
		}
	};
	const FNoPrey Check;

	const TArray<FEcoPlanAction> Actions = {
		{ .EffectsTrue = { Fed }, .Cost = 4.f },
		{ .EffectsTrue = { Fed }, .Cost = 2.f, .bHasWorldCheck = true },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Fed } }, Actions, FEcoPlanBudget(), &Check };

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(Request, Scratch, &Trace);

	const bool bRecordsHunt = Trace.Entries.ContainsByPredicate([](const FEcoTraceEntry& Entry)
	{
		return Entry.Event == EEcoTraceEvent::FailedWorldCheck && Entry.Action == HuntIndex
			&& Entry.NeededTrue == (static_cast<uint64>(1) << Fed) && Entry.Depth == 0;
	});
	TestTrue(TEXT("Hunt failing its check is recorded on the node it was tried on"), bRecordsHunt);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_RecordsActionUndoingNeededFact, EcoPlannerTests::FTestBase, "EcoSim.Planner.Trace.RecordsActionUndoingNeededFact", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_RecordsActionUndoingNeededFact::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 2;
	constexpr FEcoFactId Rested = 7;
	constexpr FEcoActionIndex DrinkAtNightIndex = 0;

	// Drinking at night is cheap but costs the rest the goal also needs.
	const TArray<FEcoPlanAction> Actions = {
		{ .EffectsTrue = { Hydrated }, .EffectsFalse = { Rested }, .Cost = 1.f },
		{ .EffectsTrue = { Hydrated }, .Cost = 3.f },
		{ .EffectsTrue = { Rested }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated, Rested } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(Request, Scratch, &Trace);

	const uint64 Goal = (static_cast<uint64>(1) << Hydrated) | (static_cast<uint64>(1) << Rested);
	const bool bRecordsDrinkAtNight = Trace.Entries.ContainsByPredicate([Goal](const FEcoTraceEntry& Entry)
	{
		return Entry.Event == EEcoTraceEvent::UndoesNeededFact && Entry.Action == DrinkAtNightIndex && Entry.NeededTrue == Goal && Entry.Depth == 0;
	});
	TestTrue(TEXT("Drinking at night is recorded as undoing Rested, on the node it was tried on"), bRecordsDrinkAtNight);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_RecordsChildNeedingFactBothWays, EcoPlannerTests::FTestBase, "EcoSim.Planner.Trace.RecordsChildNeedingFactBothWays", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_RecordsChildNeedingFactBothWays::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Tired = 3;
	constexpr FEcoFactId AtWater = 9;
	constexpr FEcoFactId Hydrated = 14;
	constexpr FEcoActionIndex GoToWaterIndex = 1;

	// Only a tired rabbit walks to the water, and a tired rabbit cannot drink.
	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { AtWater }, .PreconditionsFalse = { Tired }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .PreconditionsTrue = { Tired }, .EffectsTrue = { AtWater }, .Cost = 2.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(Request, Scratch, &Trace);

	constexpr uint64 TiredBit = static_cast<uint64>(1) << Tired;
	const bool bRecordsGoToWater = Trace.Entries.ContainsByPredicate([](const FEcoTraceEntry& Entry)
	{
		return Entry.Event == EEcoTraceEvent::NeedsFactBothWays && Entry.Action == GoToWaterIndex
			&& (Entry.NeededTrue & Entry.NeededFalse) == TiredBit && Entry.Depth == 2;
	});
	TestTrue(TEXT("Going to the water is recorded with the child that needs Tired both true and false"), bRecordsGoToWater);
	return true;
}

#endif

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_IsResetPerCall, EcoPlannerTests::FTestBase, "EcoSim.Planner.Trace.IsResetPerCall", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_IsResetPerCall::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId F0 = 0;
	constexpr FEcoFactId F1 = 1;

	const TArray<FEcoPlanAction> Actions = {
		{ .EffectsTrue = { F0 }, .Cost = 1.f },
		{ .PreconditionsTrue = { F0 }, .EffectsTrue = { F1 }, .Cost = 1.f },
	};
	FEcoWorldState GoalHolds;
	GoalHolds.Set(F1, true);
	const FEcoPlanRequest SearchedRequest{ FEcoWorldState(), FEcoPlanGoal{ { F1 } }, Actions, FEcoPlanBudget() };
	const FEcoPlanRequest SatisfiedRequest{ GoalHolds, FEcoPlanGoal{ { F1 } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(SearchedRequest, Scratch, &Trace);
	EcoPlanner::Plan(SatisfiedRequest, Scratch, &Trace);

	TestTrue(TEXT("A call that needs no search leaves the trace empty, not holding the previous call"), Trace.Entries.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_DoesNotChangeResult, EcoPlannerTests::FTestBase, "EcoSim.Planner.Trace.DoesNotChangeResult", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_DoesNotChangeResult::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;

	const TArray<FEcoPlanAction> Actions = {
		{ .EffectsTrue = { KnowsWater }, .Cost = 3.f },
		{ .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 4.f },
		{ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { Hydrated }, .Cost = 6.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	const FEcoPlanResult Traced = EcoPlanner::Plan(Request, Scratch, &Trace);
	const FEcoPlanResult Untraced = EcoPlanner::Plan(Request);

	TestTrue(TEXT("Tracing gives the same actions"), Traced.ActionIndices == Untraced.ActionIndices);
	TestTrue(TEXT("Tracing gives exactly the same cost"), Traced.TotalCost == Untraced.TotalCost);
	TestEqual(TEXT("Tracing expands the same number of nodes"), Traced.NodesExpanded, Untraced.NodesExpanded);
	return true;
}

#endif
