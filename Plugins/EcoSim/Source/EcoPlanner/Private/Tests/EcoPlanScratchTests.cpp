// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanAction.h"
#include "EcoPlannerTests.h"
#include "EcoPlanSearch.h"
#include "EcoPlanTrace.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanScratchTest_ReuseMatchesFresh, EcoPlannerTests::FTestBase, "EcoSim.Planner.Scratch.ReuseMatchesFresh", EcoPlannerTests::TestFlags)

bool FEcoPlanScratchTest_ReuseMatchesFresh::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Goal = 0;
	constexpr FEcoFactId X = 1;
	constexpr FEcoFactId Y = 2;

	// Two routes to Goal. With MaxNodes 1 the first call stops while {Y} is still queued, so every buffer,
	// the open list included, holds leftovers the second call must not see.
	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { X }, .EffectsTrue = { Goal }, .Cost = 1.f },
		{ .PreconditionsTrue = { Y }, .EffectsTrue = { Goal }, .Cost = 1.f },
		{ .EffectsTrue = { X }, .Cost = 5.f },
		{ .EffectsTrue = { Y }, .Cost = 5.f },
	};
	FEcoPlanRequest InterruptedRequest{ FEcoWorldState(), FEcoPlanGoal{ { Goal } }, Actions, FEcoPlanBudget() };
	InterruptedRequest.Budget.MaxNodes = 1;
	const FEcoPlanRequest FullRequest{ FEcoWorldState(), FEcoPlanGoal{ { Goal } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	const FEcoPlanResult Interrupted = EcoPlanner::Plan(InterruptedRequest, Scratch);
	const FEcoPlanResult Reused = EcoPlanner::Plan(FullRequest, Scratch);
	const FEcoPlanResult Fresh = EcoPlanner::Plan(FullRequest);

	TestTrue(TEXT("The first call stops on its node budget, leaving work queued"), Interrupted.Status == EEcoPlanSearchStatus::NodeLimit);

	TestTrue(TEXT("A reused scratch gives the same actions as a fresh call"), Reused.ActionIndices == Fresh.ActionIndices);
	TestTrue(TEXT("A reused scratch gives exactly the same cost"), Reused.TotalCost == Fresh.TotalCost);
	TestEqual(TEXT("A reused scratch expands the same number of nodes"), Reused.NodesExpanded, Fresh.NodesExpanded);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanScratchTest_ReportsNodesUsed, EcoPlannerTests::FTestBase, "EcoSim.Planner.Scratch.ReportsNodesUsed", EcoPlannerTests::TestFlags)

bool FEcoPlanScratchTest_ReportsNodesUsed::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId F0 = 0;
	constexpr FEcoFactId F1 = 1;
	constexpr FEcoFactId F2 = 2;

	// One action per step, so the search creates exactly the root, {F1}, {F0} and the empty node.
	const TArray<FEcoPlanAction> Actions = {
		{ .EffectsTrue = { F0 }, .Cost = 1.f },
		{ .PreconditionsTrue = { F0 }, .EffectsTrue = { F1 }, .Cost = 1.f },
		{ .PreconditionsTrue = { F1 }, .EffectsTrue = { F2 }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { F2 } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	EcoPlanner::Plan(Request, Scratch);

	TestEqual(TEXT("Four nodes are created for a three-action chain"), Scratch.GetNodesUsed(), 4);
	TestTrue(TEXT("Capacity covers the nodes used"), Scratch.GetNodeCapacity() >= 4);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanScratchTest_ResetWhenGoalAlreadyHolds, EcoPlannerTests::FTestBase, "EcoSim.Planner.Scratch.ResetWhenGoalAlreadyHolds", EcoPlannerTests::TestFlags)

bool FEcoPlanScratchTest_ResetWhenGoalAlreadyHolds::RunTest(const FString& Parameters)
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

	TestEqual(TEXT("A call that needs no search reports no nodes, not the previous call's"), Scratch.GetNodesUsed(), 0);
	TestTrue(TEXT("And leaves the trace empty"), Trace.Entries.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanScratchTest_CapacityIsKept, EcoPlannerTests::FTestBase, "EcoSim.Planner.Scratch.CapacityIsKept", EcoPlannerTests::TestFlags)

bool FEcoPlanScratchTest_CapacityIsKept::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;

	// Twenty dead ends make the first search grow its buffers past a reservation of 2.
	TArray<FEcoPlanAction> LargeActions;
	for (int32 Index = 1; Index <= 20; ++Index)
	{
		const FEcoFactId DeadEnd = Hydrated + Index;
		LargeActions.Add({ .PreconditionsTrue = { DeadEnd }, .EffectsTrue = { Hydrated }, .Cost = 10.f + Index });
	}

	LargeActions.Add({ .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f });
	LargeActions.Add({ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f });
	const TArray<FEcoPlanAction> SmallActions = {
		{ .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};

	const FEcoWorldState WaterKnown = EcoPlannerTests::MakeState({ KnowsWater });
	FEcoPlanRequest LargeRequest{ WaterKnown, FEcoPlanGoal{ { Hydrated } }, LargeActions, FEcoPlanBudget() };
	LargeRequest.Budget.MaxNodes = 2;
	// The small call's budget is below the capacity already reached, so its own Reserve cannot hide a lost capacity.
	FEcoPlanRequest SmallRequest{ WaterKnown, FEcoPlanGoal{ { Hydrated } }, SmallActions, FEcoPlanBudget() };
	SmallRequest.Budget.MaxNodes = 2;

	FEcoPlanScratch Scratch;
	EcoPlanner::Plan(LargeRequest, Scratch);
	const int32 CapacityAfterLarge = Scratch.GetNodeCapacity();
	const FEcoPlanResult Small = EcoPlanner::Plan(SmallRequest, Scratch);

	TestTrue(TEXT("The large search needed more than its reservation"), CapacityAfterLarge >= 23);
	TestEqual(TEXT("Capacity is kept for the next call"), Scratch.GetNodeCapacity(), CapacityAfterLarge);
	TestEqual(TEXT("The small plan has two actions"), Small.ActionIndices.Num(), 2);
	TestTrue(TEXT("The small plan is GoToWater, Drink"), Small.ActionIndices.Num() == 2 && Small.ActionIndices[0] == 0 && Small.ActionIndices[1] == 1);
	return true;
}

#endif
