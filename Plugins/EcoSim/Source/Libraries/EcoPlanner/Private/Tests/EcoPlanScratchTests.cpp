// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoActionDef.h"
#include "EcoPlannerTests.h"
#include "EcoPlanScratch.h"
#include "EcoPlanSearch.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanScratchTest_ReuseMatchesFresh, "EcoSim.Planner.Scratch.ReuseMatchesFresh", EcoPlannerTests::TestFlags)

bool FEcoPlanScratchTest_ReuseMatchesFresh::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;

	const TArray<FEcoActionDef> Actions = {
		{ NAME_None, {}, { KnowsWater }, 4.f },
		{ NAME_None, { KnowsWater }, { AtWater }, 3.f },
		{ NAME_None, { AtWater }, { Hydrated }, 2.f },
	};
	FEcoWorldState WaterKnown;
	WaterKnown.Set(KnowsWater, true);
	const FEcoPlanRequest LargerRequest{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	const FEcoPlanRequest SmallerRequest{ WaterKnown, FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	EcoPlanner::Plan(LargerRequest, Scratch);
	const FEcoPlanResult Reused = EcoPlanner::Plan(SmallerRequest, Scratch);
	const FEcoPlanResult Fresh = EcoPlanner::Plan(SmallerRequest);

	TestTrue(TEXT("A reused scratch gives the same actions as a fresh call"), Reused.ActionIndices == Fresh.ActionIndices);
	TestTrue(TEXT("A reused scratch gives exactly the same cost"), Reused.TotalCost == Fresh.TotalCost);
	TestEqual(TEXT("A reused scratch expands the same number of nodes"), Reused.NodesExpanded, Fresh.NodesExpanded);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanScratchTest_ReportsNodesUsed, "EcoSim.Planner.Scratch.ReportsNodesUsed", EcoPlannerTests::TestFlags)

bool FEcoPlanScratchTest_ReportsNodesUsed::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId F0 = 0;
	constexpr FEcoFactId F1 = 1;
	constexpr FEcoFactId F2 = 2;

	// One action per step, so the search creates exactly the root, {F1}, {F0} and the empty node.
	const TArray<FEcoActionDef> Actions = {
		{ NAME_None, {}, { F0 }, 1.f },
		{ NAME_None, { F0 }, { F1 }, 1.f },
		{ NAME_None, { F1 }, { F2 }, 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { F2 } }, Actions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	EcoPlanner::Plan(Request, Scratch);

	TestEqual(TEXT("Four nodes are created for a three-action chain"), Scratch.GetNodesUsed(), 4);
	TestTrue(TEXT("Capacity covers the nodes used"), Scratch.GetNodeCapacity() >= 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanScratchTest_ResetWhenGoalAlreadyHolds, "EcoSim.Planner.Scratch.ResetWhenGoalAlreadyHolds", EcoPlannerTests::TestFlags)

bool FEcoPlanScratchTest_ResetWhenGoalAlreadyHolds::RunTest(const FString& Parameters)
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
	EcoPlanner::Plan(SearchedRequest, Scratch);
	EcoPlanner::Plan(SatisfiedRequest, Scratch);

	TestEqual(TEXT("A call that needs no search reports no nodes, not the previous call's"), Scratch.GetNodesUsed(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanScratchTest_CapacityIsKept, "EcoSim.Planner.Scratch.CapacityIsKept", EcoPlannerTests::TestFlags)

bool FEcoPlanScratchTest_CapacityIsKept::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;

	// Twenty dead ends make the first search grow its buffers past a reservation of 2.
	TArray<FEcoActionDef> LargeActions;
	for (int32 Index = 1; Index <= 20; ++Index)
	{
		const FEcoFactId DeadEnd = Hydrated + Index;
		LargeActions.Add({ NAME_None, { DeadEnd }, { Hydrated }, 10.f + Index });
	}
	LargeActions.Add({ NAME_None, { KnowsWater }, { AtWater }, 2.f });
	LargeActions.Add({ NAME_None, { AtWater }, { Hydrated }, 1.f });
	const TArray<FEcoActionDef> SmallActions = {
		{ NAME_None, { KnowsWater }, { AtWater }, 2.f },
		{ NAME_None, { AtWater }, { Hydrated }, 1.f },
	};

	FEcoWorldState WaterKnown;
	WaterKnown.Set(KnowsWater, true);
	FEcoPlanRequest LargeRequest{ WaterKnown, FEcoGoal{ { Hydrated } }, LargeActions, FEcoPlanBudget() };
	LargeRequest.Budget.MaxNodes = 2;
	const FEcoPlanRequest SmallRequest{ WaterKnown, FEcoGoal{ { Hydrated } }, SmallActions, FEcoPlanBudget() };

	FEcoPlanScratch Scratch;
	EcoPlanner::Plan(LargeRequest, Scratch);
	const int32 CapacityAfterLarge = Scratch.GetNodeCapacity();
	const FEcoPlanResult Small = EcoPlanner::Plan(SmallRequest, Scratch);

	TestTrue(TEXT("The large search needed more than its reservation"), CapacityAfterLarge >= 23);
	TestTrue(TEXT("Capacity is kept for the next call"), Scratch.GetNodeCapacity() >= CapacityAfterLarge);
	TestEqual(TEXT("The small plan has two actions"), Small.ActionIndices.Num(), 2);
	TestTrue(TEXT("The small plan is GoToWater, Drink"), Small.ActionIndices.Num() == 2 && Small.ActionIndices[0] == 0 && Small.ActionIndices[1] == 1);
	return true;
}

#endif
