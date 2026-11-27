// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoActionDef.h"
#include "EcoPlannerTests.h"
#include "EcoPlanSearch.h"
#include "EcoPlanTrace.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Recording tests need tracing on; the reset and result tests below hold either way.
#if ECOPLANNER_WITH_TRACE

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_RecordsExpandedNodes, "EcoSim.Planner.Trace.RecordsExpandedNodes", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_RecordsExpandedNodes::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	constexpr FEcoActionIndex DrinkIndex = 2;

	const TArray<FEcoActionDef> Actions = {
		{ NAME_None, {}, { KnowsWater }, 5.f },
		{ NAME_None, { KnowsWater }, { AtWater }, 2.f },
		{ NAME_None, { AtWater }, { Hydrated }, 1.f },
	};
	FEcoWorldState WaterKnown;
	WaterKnown.Set(KnowsWater, true);
	const FEcoPlanRequest Request{ WaterKnown, FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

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
	TestTrue(TEXT("The root needs Hydrated"), Root.Unsatisfied == (static_cast<uint64>(1) << Hydrated));
	TestEqual(TEXT("The root is at depth 0"), Root.Depth, 0);

	const FEcoTraceEntry& Child = Trace.Entries[1];
	TestTrue(TEXT("The second entry is an expansion"), Child.Event == EEcoTraceEvent::Expanded);
	TestEqual(TEXT("Drink produced it"), Child.Action, DrinkIndex);
	TestTrue(TEXT("It needs AtWater"), Child.Unsatisfied == (static_cast<uint64>(1) << AtWater));
	TestEqual(TEXT("It is at depth 1"), Child.Depth, 1);
	TestEqual(TEXT("It cost Drink's 1"), Child.G, 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_RecordsSkippedPath, "EcoSim.Planner.Trace.RecordsSkippedPath", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_RecordsSkippedPath::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	constexpr FEcoActionIndex RiverIndex = 1;

	// Puddle and River both reach the empty state at depth 1; River, costlier and second, is skipped.
	const TArray<FEcoActionDef> Actions = {
		{ NAME_None, {}, { Hydrated }, 2.f },
		{ NAME_None, {}, { Hydrated }, 5.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(Request, Scratch, &Trace);

	const bool bRecordsRiver = Trace.Entries.ContainsByPredicate([](const FEcoTraceEntry& Entry)
	{
		return Entry.Event == EEcoTraceEvent::SkippedNotCheaper && Entry.Action == RiverIndex && Entry.Unsatisfied == 0
			&& Entry.Depth == 1 && Entry.G == 5.f;
	});
	TestTrue(TEXT("River's path is recorded as skipped: a cheaper path to the same state exists"), bRecordsRiver);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_RecordsDepthCut, "EcoSim.Planner.Trace.RecordsDepthCut", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_RecordsDepthCut::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;

	const TArray<FEcoActionDef> Actions = {
		{ NAME_None, {}, { KnowsWater }, 5.f },
		{ NAME_None, { KnowsWater }, { AtWater }, 2.f },
		{ NAME_None, { AtWater }, { Hydrated }, 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 2;

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(Request, Scratch, &Trace);

	const bool bRecordsCut = Trace.Entries.ContainsByPredicate([](const FEcoTraceEntry& Entry)
	{
		return Entry.Event == EEcoTraceEvent::DepthCut && Entry.Unsatisfied == (static_cast<uint64>(1) << KnowsWater) && Entry.Depth == 2;
	});
	TestTrue(TEXT("The node still needing KnowsWater at MaxDepth records a depth cut"), bRecordsCut);
	return true;
}

#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_IsResetPerCall, "EcoSim.Planner.Trace.IsResetPerCall", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_IsResetPerCall::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId F0 = 0;
	constexpr FEcoFactId F1 = 1;

	const TArray<FEcoActionDef> Actions = {
		{ NAME_None, {}, { F0 }, 1.f },
		{ NAME_None, { F0 }, { F1 }, 1.f },
	};
	FEcoWorldState GoalHolds;
	GoalHolds.Set(F1, true);
	const FEcoPlanRequest SearchedRequest{ FEcoWorldState(), FEcoGoal{ { F1 } }, Actions, FEcoPlanBudget() };
	const FEcoPlanRequest SatisfiedRequest{ GoalHolds, FEcoGoal{ { F1 } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	FEcoPlanTrace Trace;
	EcoPlanner::Plan(SearchedRequest, Scratch, &Trace);
	EcoPlanner::Plan(SatisfiedRequest, Scratch, &Trace);

	TestTrue(TEXT("A call that needs no search leaves the trace empty, not holding the previous call"), Trace.Entries.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanTraceTest_DoesNotChangeResult, "EcoSim.Planner.Trace.DoesNotChangeResult", EcoPlannerTests::TestFlags)

bool FEcoPlanTraceTest_DoesNotChangeResult::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;

	const TArray<FEcoActionDef> Actions = {
		{ NAME_None, {}, { KnowsWater }, 3.f },
		{ NAME_None, { KnowsWater }, { AtWater }, 4.f },
		{ NAME_None, { AtWater }, { Hydrated }, 1.f },
		{ NAME_None, { KnowsWater }, { Hydrated }, 6.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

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
