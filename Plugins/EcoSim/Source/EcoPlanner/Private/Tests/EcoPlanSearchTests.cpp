// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanAction.h"
#include "EcoPlanCheck.h"
#include "EcoPlannerTests.h"
#include "EcoPlanSearch.h"
#include "EcoPlanTypes.h"
#include "EcoWorldCheck.h"
#include "EcoWorldState.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

// Each test declares its own facts, names and actions. Fact ids, action order and costs vary between tests on
// purpose, so a pass does not depend on one data set; the search reads ids and costs, never names.

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DrinkWhenWaterKnown, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.DrinkWhenWaterKnown", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DrinkWhenWaterKnown::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Explore, .EffectsTrue = { KnowsWater }, .Cost = 5.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A plan is found"), Result.Status == EEcoPlanSearchStatus::Found);
	TestEqual(TEXT("A rabbit that knows where water is goes there and drinks"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("GoToWater, Drink")));
	TestEqual(TEXT("The plan costs 2 + 1"), Result.TotalCost, 3.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_ExploreThenDrinkWhenUnknown, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.ExploreThenDrinkWhenUnknown", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_ExploreThenDrinkWhenUnknown::RunTest(const FString& Parameters)
{
	// The highest fact ids, up to bit 63, and the actions listed in reverse.
	constexpr FEcoFactId KnowsWater = 61;
	constexpr FEcoFactId AtWater = 62;
	constexpr FEcoFactId Hydrated = 63;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Explore, .EffectsTrue = { KnowsWater }, .Cost = 5.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A plan is found"), Result.Status == EEcoPlanSearchStatus::Found);
	TestEqual(TEXT("A rabbit that doesn't know where water is explores first"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("The plan costs 5 + 2 + 1"), Result.TotalCost, 8.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_CheaperPlanWins, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.CheaperPlanWins", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_CheaperPlanWins::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 10;
	constexpr FEcoFactId AtWater = 20;
	constexpr FEcoFactId Hydrated = 30;
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromPuddle, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { Hydrated }, .Cost = 2.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A puddle at cost 2 beats GoToWater, Drink at cost 3"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromPuddle")));
	TestEqual(TEXT("The puddle's cost is returned"), Result.TotalCost, 2.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_CostlierShortcutLoses, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.CostlierShortcutLoses", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_CostlierShortcutLoses::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 3;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Drink(TEXT("Drink"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));
	static const FName GoToWater(TEXT("GoToWater"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = DrinkFromPuddle, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { Hydrated }, .Cost = 4.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A one-action plan at cost 4 loses to a two-action plan at cost 3"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("GoToWater, Drink")));
	TestEqual(TEXT("The cheaper plan's cost is returned"), Result.TotalCost, 3.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_MultipleGoalFacts, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.MultipleGoalFacts", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_MultipleGoalFacts::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 7;
	constexpr FEcoFactId AtWater = 0;
	constexpr FEcoFactId Hydrated = 33;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Explore, .EffectsTrue = { KnowsWater }, .Cost = 4.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 3.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 2.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated, KnowsWater } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("One plan makes both goal facts true"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("Explore serves both facts and is paid once: 4 + 3 + 2"), Result.TotalCost, 9.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_UnreachableGoal, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.UnreachableGoal", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_UnreachableGoal::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId Hydrated = 5;
	static const FName Explore(TEXT("Explore"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Explore, .EffectsTrue = { KnowsWater }, .Cost = 5.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("No action makes Hydrated true, so there is no plan"), Result.Status == EEcoPlanSearchStatus::NoPlan);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_GoalAlreadySatisfied, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.GoalAlreadySatisfied", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_GoalAlreadySatisfied::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId AtWater = 12;
	constexpr FEcoFactId Hydrated = 13;
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ Hydrated }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A goal that already holds is found"), Result.Status == EEcoPlanSearchStatus::Found);
	TestTrue(TEXT("Its plan is empty"), Result.ActionIndices.IsEmpty());
	TestEqual(TEXT("An empty plan costs nothing"), Result.TotalCost, 0.f);
	TestEqual(TEXT("No node is expanded"), Result.NodesExpanded, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DoesNotRepeatSatisfiedEffect, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.DoesNotRepeatSatisfiedEffect", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DoesNotRepeatSatisfiedEffect::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 40;
	constexpr FEcoFactId AtWater = 41;
	constexpr FEcoFactId Hydrated = 42;
	static const FName Drink(TEXT("Drink"));
	static const FName GoToWater(TEXT("GoToWater"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ AtWater }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A rabbit already at water only drinks, though it doesn't know where water is"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Drink")));
	TestTrue(TEXT("The search stays small"), Result.NodesExpanded < 10);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_IgnoresActionsWithoutEffects, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.IgnoresActionsWithoutEffects", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_IgnoresActionsWithoutEffects::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Idle(TEXT("Idle"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Idle, .Cost = 0.1f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A cheap action that changes nothing never enters the plan"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("GoToWater, Drink")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_UnknownGoalFactIsUnreachable, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.UnknownGoalFactIsUnreachable", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_UnknownGoalFactIsUnreachable::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 2;
	constexpr FEcoFactId Unknown = FEcoFactRegistry::MaxFacts;
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated, Unknown } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A goal that needs an unknown fact has no plan, even when its other facts are reachable"), Result.Status == EEcoPlanSearchStatus::NoPlan);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_UnknownPreconditionBlocksAction, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.UnknownPreconditionBlocksAction", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_UnknownPreconditionBlocksAction::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 9;
	static const FName Drink(TEXT("Drink"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Drink, .PreconditionsTrue = { INDEX_NONE }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 5.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("An action needing an unknown fact never applies, so the costlier puddle is used"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromPuddle")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DepthLimitIsReported, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.DepthLimitIsReported", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DepthLimitIsReported::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Explore, .EffectsTrue = { KnowsWater }, .Cost = 5.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A three-action plan does not fit MaxDepth 2"), Result.Status == EEcoPlanSearchStatus::DepthLimit);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DepthBudgetExactlyEnough, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.DepthBudgetExactlyEnough", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DepthBudgetExactlyEnough::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 20;
	constexpr FEcoFactId AtWater = 21;
	constexpr FEcoFactId Hydrated = 22;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Explore, .EffectsTrue = { KnowsWater }, .Cost = 5.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 3;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A three-action plan fits MaxDepth 3"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NodeLimitIsReported, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.NodeLimitIsReported", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NodeLimitIsReported::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Explore, .EffectsTrue = { KnowsWater }, .Cost = 5.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxNodes = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A plan that needs three expansions with MaxNodes 2 stops at the node limit"), Result.Status == EEcoPlanSearchStatus::NodeLimit);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NodeBudgetExactlyEnough, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.NodeBudgetExactlyEnough", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NodeBudgetExactlyEnough::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 50;
	constexpr FEcoFactId AtWater = 51;
	constexpr FEcoFactId Hydrated = 52;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Explore, .EffectsTrue = { KnowsWater }, .Cost = 5.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxNodes = 3;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A plan that needs three expansions fits MaxNodes 3"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("All three expansions are used"), Result.NodesExpanded, 3);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DeadEndAtMaxDepthIsNoPlan, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.DeadEndAtMaxDepthIsNoPlan", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DeadEndAtMaxDepthIsNoPlan::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("Nothing makes KnowsWater true, so reaching MaxDepth there is no plan, not a budget problem"), Result.Status == EEcoPlanSearchStatus::NoPlan);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_ContradictionAtMaxDepthIsNoPlan, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.ContradictionAtMaxDepthIsNoPlan", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_ContradictionAtMaxDepthIsNoPlan::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Tired = 3;
	constexpr FEcoFactId AtWater = 9;
	constexpr FEcoFactId Hydrated = 14;
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	// Only a tired rabbit walks to the water, and a tired rabbit cannot drink.
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .PreconditionsFalse = { Tired }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { Tired }, .EffectsTrue = { AtWater }, .Cost = 2.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 1;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("Going to the water before drinking would need Tired both true and false, so the cut at MaxDepth is no plan, not a budget problem"), Result.Status == EEcoPlanSearchStatus::NoPlan);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DepthLimitKeepsShallowerPlan, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.DepthLimitKeepsShallowerPlan", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DepthLimitKeepsShallowerPlan::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Goal = 0;
	constexpr FEcoFactId Y = 1;
	constexpr FEcoFactId Z = 2;
	constexpr FEcoFactId W1 = 3;
	constexpr FEcoFactId W2 = 4;
	static const FName Start(TEXT("Start"));
	static const FName Direct(TEXT("Direct"));
	static const FName Long1(TEXT("Long1"));
	static const FName Long2(TEXT("Long2"));
	static const FName Long3(TEXT("Long3"));
	static const FName Finish(TEXT("Finish"));

	// Two ways from Z to Y: Direct (1 action, cost 10) or Long1..3 (3 actions, cost 3).
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Start, .EffectsTrue = { Z }, .Cost = 1.f },
		{ .DebugName = Direct, .PreconditionsTrue = { Z }, .EffectsTrue = { Y }, .Cost = 10.f },
		{ .DebugName = Long1, .PreconditionsTrue = { Z }, .EffectsTrue = { W2 }, .Cost = 1.f },
		{ .DebugName = Long2, .PreconditionsTrue = { W2 }, .EffectsTrue = { W1 }, .Cost = 1.f },
		{ .DebugName = Long3, .PreconditionsTrue = { W1 }, .EffectsTrue = { Y }, .Cost = 1.f },
		{ .DebugName = Finish, .PreconditionsTrue = { Y }, .EffectsTrue = { Goal }, .Cost = 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Goal } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 4;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The 5-action cheapest plan is too deep, so the 3-action plan that fits is returned"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Start, Direct, Finish")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_GoingInCirclesIsNoPlan, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.GoingInCirclesIsNoPlan", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_GoingInCirclesIsNoPlan::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Outside = 2;
	constexpr FEcoFactId Inside = 3;

	// Nothing makes AtWater, but leaving and entering the burrow can always be put before the Drink.
	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { AtWater, Outside }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .PreconditionsTrue = { Inside }, .EffectsTrue = { Outside }, .EffectsFalse = { Inside }, .Cost = 1.f },
		{ .PreconditionsTrue = { Outside }, .EffectsTrue = { Inside }, .EffectsFalse = { Outside }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ Outside }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("Going out again reaches a state already reached with fewer actions, so the search ends knowing there is no plan"), Result.Status == EEcoPlanSearchStatus::NoPlan);
	TestEqual(TEXT("After the goal, the Drink and one trip out"), Result.NodesExpanded, 3);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DepthCutIgnoresStatesAlreadyReached, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.DepthCutIgnoresStatesAlreadyReached", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DepthCutIgnoresStatesAlreadyReached::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Outside = 2;
	constexpr FEcoFactId Inside = 3;

	// Nothing makes AtWater. At MaxDepth, the only way on is to go in again,
	// back to a state reached one action earlier.
	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { AtWater, Outside }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .PreconditionsTrue = { Inside }, .EffectsTrue = { Outside }, .EffectsFalse = { Inside }, .Cost = 1.f },
		{ .PreconditionsTrue = { Outside }, .EffectsTrue = { Inside }, .EffectsFalse = { Outside }, .Cost = 1.f },
	};
	FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ Outside }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("The cut hides no new state, so a longer plan cannot exist either"), Result.Status == EEcoPlanSearchStatus::NoPlan);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NodeLimitWinsOverADepthCut, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.NodeLimitWinsOverADepthCut", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NodeLimitWinsOverADepthCut::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId AtPuddle = 2;

	// The river's node is cheaper, so it is expanded and cut at MaxDepth first; the puddle's then meets the node limit.
	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .PreconditionsTrue = { AtPuddle }, .EffectsTrue = { Hydrated }, .Cost = 5.f },
		{ .EffectsTrue = { AtWater }, .Cost = 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 1;
	Request.Budget.MaxNodes = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("Some states within the depth limit were never tried, so the search says it hit the node limit"), Result.Status == EEcoPlanSearchStatus::NodeLimit);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_StateReachedBetterIsNotExpandedTwice, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.StateReachedBetterIsNotExpandedTwice", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_StateReachedBetterIsNotExpandedTwice::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	constexpr FEcoFactId AtWater = 1;

	// Both drinks need AtWater, which nothing makes. The dearer one is tried first, so its node is already queued.
	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 5.f },
		{ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The dearer drink's node is dropped once the cheaper one reaches the same state"), Result.NodesExpanded, 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_ShorterPathKeepsACheaperOne, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.ShorterPathKeepsACheaperOne", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_ShorterPathKeepsACheaperOne::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Goal = 0;
	constexpr FEcoFactId A = 1;
	constexpr FEcoFactId B = 2;
	constexpr FEcoFactId C = 3;
	constexpr FEcoFactId Shared = 4;
	static const FName Start(TEXT("Start"));
	static const FName Long1(TEXT("Long1"));
	static const FName Long2(TEXT("Long2"));
	static const FName Long3(TEXT("Long3"));
	static const FName Short1(TEXT("Short1"));
	static const FName Short2(TEXT("Short2"));

	// Two ways from Shared to Goal: Long1..3 (cost 3) or Short1..2 (cost 7.5).
	// The search reaches Shared by the long way first, and by the short one while the first is still queued.
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Start, .EffectsTrue = { Shared }, .Cost = 1.f },
		{ .DebugName = Long1, .PreconditionsTrue = { Shared }, .EffectsTrue = { B }, .Cost = 1.f },
		{ .DebugName = Long2, .PreconditionsTrue = { B }, .EffectsTrue = { A }, .Cost = 1.f },
		{ .DebugName = Long3, .PreconditionsTrue = { A }, .EffectsTrue = { Goal }, .Cost = 1.f },
		{ .DebugName = Short1, .PreconditionsTrue = { Shared }, .EffectsTrue = { C }, .Cost = 5.f },
		{ .DebugName = Short2, .PreconditionsTrue = { C }, .EffectsTrue = { Goal }, .Cost = 2.5f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Goal } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A path with fewer actions but a higher cost leaves the cheaper one queued, so the cheapest plan wins"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Start, Long1, Long2, Long3")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NewPathIsComparedWithEveryEarlierOne, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.NewPathIsComparedWithEveryEarlierOne", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NewPathIsComparedWithEveryEarlierOne::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Goal = 0;
	constexpr FEcoFactId A = 1;
	constexpr FEcoFactId B = 2;
	constexpr FEcoFactId C = 3;
	constexpr FEcoFactId D = 4;
	constexpr FEcoFactId E = 5;
	constexpr FEcoFactId Shared = 6;

	// Nothing makes Shared. The search reaches it first with 3 actions costing 3 (through A and B), then with 2 actions
	// costing 7.5 (through C). Later come 3 actions costing 4 (through A and D), which only the first path beats,
	// and 2 actions costing 8 (through E), which only the second beats.
	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { A }, .EffectsTrue = { Goal }, .Cost = 1.f },
		{ .PreconditionsTrue = { B }, .EffectsTrue = { A }, .Cost = 1.f },
		{ .PreconditionsTrue = { Shared }, .EffectsTrue = { B }, .Cost = 1.f },
		{ .PreconditionsTrue = { C }, .EffectsTrue = { Goal }, .Cost = 2.5f },
		{ .PreconditionsTrue = { Shared }, .EffectsTrue = { C }, .Cost = 5.f },
		{ .PreconditionsTrue = { D }, .EffectsTrue = { A }, .Cost = 2.f },
		{ .PreconditionsTrue = { Shared }, .EffectsTrue = { D }, .Cost = 1.f },
		{ .PreconditionsTrue = { E }, .EffectsTrue = { Goal }, .Cost = 3.f },
		{ .PreconditionsTrue = { Shared }, .EffectsTrue = { E }, .Cost = 5.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Goal } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The goal, A, B, C, D, E and the first two paths to Shared; the later two are skipped"), Result.NodesExpanded, 8);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NewPathDropsEveryOneItMatches, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.NewPathDropsEveryOneItMatches", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NewPathDropsEveryOneItMatches::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Goal = 0;
	constexpr FEcoFactId A = 1;
	constexpr FEcoFactId B = 2;
	constexpr FEcoFactId C = 3;
	constexpr FEcoFactId D = 4;
	constexpr FEcoFactId E = 5;
	constexpr FEcoFactId Shared = 6;

	// Nothing makes Shared. The search reaches it three times, in this order: 3 actions costing 5 (through A and D),
	// 4 actions costing 4 (through A, B and C), 2 actions costing 5 (through E). The third drops the first, which costs
	// the same with more actions, but not the cheaper second.
	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { A }, .EffectsTrue = { Goal }, .Cost = 1.f },
		{ .PreconditionsTrue = { B }, .EffectsTrue = { A }, .Cost = 1.f },
		{ .PreconditionsTrue = { C }, .EffectsTrue = { B }, .Cost = 1.f },
		{ .PreconditionsTrue = { Shared }, .EffectsTrue = { C }, .Cost = 1.f },
		{ .PreconditionsTrue = { D }, .EffectsTrue = { A }, .Cost = 1.f },
		{ .PreconditionsTrue = { Shared }, .EffectsTrue = { D }, .Cost = 3.f },
		{ .PreconditionsTrue = { E }, .EffectsTrue = { Goal }, .Cost = 4.f },
		{ .PreconditionsTrue = { Shared }, .EffectsTrue = { E }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Goal } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The goal, A, B, C, D, E and the last two paths to Shared; the first is dropped"), Result.NodesExpanded, 8);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_SameRequestTwiceIsIdentical, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.SameRequestTwiceIsIdentical", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_SameRequestTwiceIsIdentical::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;

	const TArray<FEcoPlanAction> Actions = {
		{ .EffectsTrue = { KnowsWater }, .Cost = 5.f },
		{ .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { Hydrated }, .Cost = 3.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult First = EcoPlanner::Plan(Request);
	const FEcoPlanResult Second = EcoPlanner::Plan(Request);

	TestTrue(TEXT("The same request gives the same actions"), First.ActionIndices == Second.ActionIndices);
	TestTrue(TEXT("The same request gives exactly the same cost"), First.TotalCost == Second.TotalCost);
	TestEqual(TEXT("The same request expands the same number of nodes"), First.NodesExpanded, Second.NodesExpanded);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_EqualCostTiePrefersFewerActions, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.EqualCostTiePrefersFewerActions", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_EqualCostTiePrefersFewerActions::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Goal = 0;
	constexpr FEcoFactId X1 = 1;
	constexpr FEcoFactId X2 = 2;
	constexpr FEcoFactId Y = 3;
	constexpr FEcoFactId Z = 4;
	static const FName B1(TEXT("B1"));
	static const FName B2(TEXT("B2"));
	static const FName B3(TEXT("B3"));
	static const FName A1(TEXT("A1"));
	static const FName A2(TEXT("A2"));

	// Both plans cost 3. The three-action plan's nodes are listed first and look cheaper early, so its goal node
	// is created before the two-action plan's; the tie must still go to the plan with fewer actions.
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = B3, .PreconditionsTrue = { Z }, .EffectsTrue = { Goal }, .Cost = 1.f },
		{ .DebugName = B2, .PreconditionsTrue = { Y }, .EffectsTrue = { Z }, .Cost = 1.f },
		{ .DebugName = B1, .EffectsTrue = { Y }, .Cost = 1.f },
		{ .DebugName = A2, .PreconditionsTrue = { X1, X2 }, .EffectsTrue = { Goal }, .Cost = 2.f },
		{ .DebugName = A1, .EffectsTrue = { X1, X2 }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Goal } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Of two plans costing 3, the one with two actions wins"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("A1, A2")));
	TestEqual(TEXT("It costs 3"), Result.TotalCost, 3.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_EqualPlansGoToEarlierAction, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.EqualPlansGoToEarlierAction", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_EqualPlansGoToEarlierAction::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName DrinkFromRiver(TEXT("DrinkFromRiver"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromRiver, .EffectsTrue = { Hydrated }, .Cost = 2.f },
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 2.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Same cost and length: the action listed first wins"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromRiver")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_FractionalCostsStillCheapest, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.FractionalCostsStillCheapest", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_FractionalCostsStillCheapest::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Fed = 5;
	constexpr FEcoFactId Hydrated = 6;
	static const FName EatAndDrink(TEXT("EatAndDrink"));
	static const FName Eat(TEXT("Eat"));
	static const FName Drink(TEXT("Drink"));

	// Costs below one per effect: counting facts alone would overestimate and settle for EatAndDrink at 0.5.
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = EatAndDrink, .EffectsTrue = { Fed, Hydrated }, .Cost = 0.5f },
		{ .DebugName = Eat, .EffectsTrue = { Fed }, .Cost = 0.2f },
		{ .DebugName = Drink, .EffectsTrue = { Hydrated }, .Cost = 0.2f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Fed, Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Two cheap actions at 0.2 each beat one at 0.5"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Drink, Eat")));
	TestEqual(TEXT("The plan costs 0.4"), Result.TotalCost, 0.4f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanRegressionTest_DanglingParents, EcoPlannerTests::FTestBase, "EcoSim.Planner.Regression.DanglingParents", EcoPlannerTests::TestFlags)

bool FEcoPlanRegressionTest_DanglingParents::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	// Twenty costly dead ends come first, so the root's 21 children outgrow the node array's reservation.
	TArray<FEcoPlanAction> Actions;
	for (int32 Index = 1; Index <= 20; ++Index)
	{
		const FEcoFactId DeadEnd = Hydrated + Index;
		Actions.Add({ .PreconditionsTrue = { DeadEnd }, .EffectsTrue = { Hydrated }, .Cost = 10.f + Index });
	}

	Actions.Add({ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 1.f });
	Actions.Add({ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f });

	FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxNodes = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The plan is rebuilt correctly after the node array grew"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("GoToWater, Drink")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanRegressionTest_ChildKeepsCurrentFacts, EcoPlannerTests::FTestBase, "EcoSim.Planner.Regression.ChildKeepsCurrentFacts", EcoPlannerTests::TestFlags)

bool FEcoPlanRegressionTest_ChildKeepsCurrentFacts::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId F0 = 0;
	constexpr FEcoFactId F1 = 1;
	constexpr FEcoFactId F2 = 2;
	constexpr FEcoFactId F3 = 3;
	static const FName Step1(TEXT("Step1"));
	static const FName Step2(TEXT("Step2"));
	static const FName Step3(TEXT("Step3"));
	static const FName Shortcut(TEXT("Shortcut"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Step1, .PreconditionsTrue = { F0 }, .EffectsTrue = { F1 }, .Cost = 1.f },
		{ .DebugName = Step2, .PreconditionsTrue = { F1 }, .EffectsTrue = { F2 }, .Cost = 1.f },
		{ .DebugName = Step3, .PreconditionsTrue = { F2 }, .EffectsTrue = { F3 }, .Cost = 1.f },
		{ .DebugName = Shortcut, .EffectsTrue = { F1 }, .Cost = 10.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ F0 }), FEcoPlanGoal{ { F3 } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A precondition three steps deep is satisfied by the current state"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Step1, Step2, Step3")));
	TestEqual(TEXT("The plan costs 1 + 1 + 1"), Result.TotalCost, 3.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanRegressionTest_UsesRequestState, EcoPlannerTests::FTestBase, "EcoSim.Planner.Regression.UsesRequestState", EcoPlannerTests::TestFlags)

bool FEcoPlanRegressionTest_UsesRequestState::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Explore, .EffectsTrue = { KnowsWater }, .Cost = 5.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest UnknownRequest{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	const FEcoPlanRequest AtWaterRequest{ EcoPlannerTests::MakeState({ AtWater }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Unknown = EcoPlanner::Plan(UnknownRequest);
	const FEcoPlanResult AtWaterAlready = EcoPlanner::Plan(AtWaterRequest);

	TestEqual(TEXT("With nothing known, the full plan is needed"), EcoPlannerTests::PlanNames(Unknown, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("The request's own state shortens the plan"), EcoPlannerTests::PlanNames(AtWaterAlready, Actions), FString(TEXT("Drink")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanRegressionTest_ClearedFactIsUnsatisfied, EcoPlannerTests::FTestBase, "EcoSim.Planner.Regression.ClearedFactIsUnsatisfied", EcoPlannerTests::TestFlags)

bool FEcoPlanRegressionTest_ClearedFactIsUnsatisfied::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Explore, .EffectsTrue = { KnowsWater }, .Cost = 5.f },
		{ .DebugName = GoToWater, .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	FEcoWorldState Current;
	Current.Set(KnowsWater, true);
	Current.Set(KnowsWater, false);
	const FEcoPlanRequest Request{ Current, FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A fact set back to false must be made true again"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_RestStaysAtBurrow, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.RestStaysAtBurrow", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_RestStaysAtBurrow::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId AtBurrow = 0;
	constexpr FEcoFactId AtFood = 1;
	constexpr FEcoFactId KnowsFood = 2;
	constexpr FEcoFactId Fed = 3;
	constexpr FEcoFactId Rested = 4;
	static const FName GoToFood(TEXT("GoToFood"));
	static const FName GoToBurrow(TEXT("GoToBurrow"));
	static const FName Eat(TEXT("Eat"));
	static const FName Rest(TEXT("Rest"));

	// Going somewhere leaves where the rabbit was, so it must come back to the burrow before resting.
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = GoToFood, .PreconditionsTrue = { KnowsFood }, .EffectsTrue = { AtFood }, .EffectsFalse = { AtBurrow }, .Cost = 2.f },
		{ .DebugName = GoToBurrow, .EffectsTrue = { AtBurrow }, .EffectsFalse = { AtFood }, .Cost = 2.f },
		{ .DebugName = Eat, .PreconditionsTrue = { AtFood }, .EffectsTrue = { Fed }, .Cost = 1.f },
		{ .DebugName = Rest, .PreconditionsTrue = { AtBurrow, Fed }, .EffectsTrue = { Rested }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ AtBurrow, KnowsFood }), FEcoPlanGoal{ { Rested } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A hungry rabbit at its burrow eats, then comes back to rest"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("GoToFood, Eat, GoToBurrow, Rest")));
	TestEqual(TEXT("The plan costs 2 + 1 + 2 + 1"), Result.TotalCost, 6.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_TwoLocationsInOrder, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.TwoLocationsInOrder", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_TwoLocationsInOrder::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId AtWater = 10;
	constexpr FEcoFactId AtFood = 11;
	constexpr FEcoFactId KnowsFood = 12;
	constexpr FEcoFactId Hydrated = 13;
	constexpr FEcoFactId Fed = 14;
	static const FName GoToFood(TEXT("GoToFood"));
	static const FName Drink(TEXT("Drink"));
	static const FName Eat(TEXT("Eat"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = GoToFood, .PreconditionsTrue = { KnowsFood }, .EffectsTrue = { AtFood }, .EffectsFalse = { AtWater }, .Cost = 2.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = Eat, .PreconditionsTrue = { AtFood }, .EffectsTrue = { Fed }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ AtWater, KnowsFood }), FEcoPlanGoal{ { Fed, Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Drink while still at the water, then go to the food"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Drink, GoToFood, Eat")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_EffectFalseBlocksAction, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.EffectFalseBlocksAction", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_EffectFalseBlocksAction::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId AtBurrow = 5;
	constexpr FEcoFactId Hydrated = 6;
	static const FName DrinkFromRiver(TEXT("DrinkFromRiver"));
	static const FName DrinkFromBowl(TEXT("DrinkFromBowl"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromRiver, .EffectsTrue = { Hydrated }, .EffectsFalse = { AtBurrow }, .Cost = 1.f },
		{ .DebugName = DrinkFromBowl, .EffectsTrue = { Hydrated }, .Cost = 5.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ AtBurrow }), FEcoPlanGoal{ { Hydrated, AtBurrow } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The cheap river would leave the burrow the goal still needs, so the bowl is used"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromBowl")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_PreconditionFalseMetByEffect, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.PreconditionFalseMetByEffect", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_PreconditionFalseMetByEffect::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId AtWater = 0;
	constexpr FEcoFactId Startled = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName CalmDown(TEXT("CalmDown"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = CalmDown, .EffectsFalse = { Startled }, .Cost = 1.f },
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .PreconditionsFalse = { Startled }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ AtWater, Startled }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A startled rabbit calms down before it drinks"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("CalmDown, Drink")));
	TestEqual(TEXT("The plan costs 1 + 1"), Result.TotalCost, 2.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_PreconditionFalseUnmet, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.PreconditionFalseUnmet", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_PreconditionFalseUnmet::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId AtWater = 3;
	constexpr FEcoFactId Startled = 4;
	constexpr FEcoFactId Hydrated = 5;
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Drink, .PreconditionsTrue = { AtWater }, .PreconditionsFalse = { Startled }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ AtWater, Startled }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("Nothing makes Startled false, so a rabbit that must not be startled cannot drink"), Result.Status == EEcoPlanSearchStatus::NoPlan);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_ContradictoryNodeIsPruned, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.ContradictoryNodeIsPruned", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_ContradictoryNodeIsPruned::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	constexpr FEcoFactId Alert = 1;
	static const FName Drink(TEXT("Drink"));
	static const FName LookAround(TEXT("LookAround"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Drink, .PreconditionsFalse = { Alert }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = LookAround, .EffectsTrue = { Alert }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated, Alert } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Drink first, while not yet alert"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Drink, LookAround")));
	TestEqual(TEXT("Drinking last would need Alert both true and false, so that node is never expanded"), Result.NodesExpanded, 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NonPositiveCostIsUnusable, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.NonPositiveCostIsUnusable", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NonPositiveCostIsUnusable::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName DrinkForFree(TEXT("DrinkForFree"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkForFree, .EffectsTrue = { Hydrated }, .Cost = 0.f },
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 3.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	// The warning comes every time, so it is counted; the ensure fires once per session, so it is only swallowed.
	AddExpectedMessagePlain(TEXT("action DrinkForFree costs 0 (its own cost), so this search never uses it; a cost must be above 0"), ELogVerbosity::Warning);
	const FEnsureScope CostGuard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("a cost must be above 0")) != nullptr; });
	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("An action costing 0 is unusable, so the puddle is used"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromPuddle")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NegativeBudgetSearchesNothing, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.NegativeBudgetSearchesNothing", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NegativeBudgetSearchesNothing::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Drink, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget{ .MaxNodes = -1, .MaxDepth = -1 } };

	// The warning comes every time, so it is counted; the ensure fires once per session, so it is only swallowed.
	AddExpectedMessagePlain(TEXT("negative budget (MaxNodes -1, MaxDepth -1) read as 0"), ELogVerbosity::Warning);
	const FEnsureScope BudgetGuard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("negative budget")) != nullptr; });
	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A negative budget is read as 0 instead of crashing, so nothing is expanded"), Result.Status, EEcoPlanSearchStatus::NodeLimit);
	TestEqual(TEXT("No node was expanded"), Result.NodesExpanded, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_WorldCheckBlocksAction, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.WorldCheckBlocksAction", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_WorldCheckBlocksAction::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	constexpr FEcoActionIndex RiverIndex = 0;
	static const FName DrinkFromRiver(TEXT("DrinkFromRiver"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	/** The river cannot be reached. */
	struct FNoPathToRiver final : IEcoWorldCheck
	{
		bool IsValid(const FEcoActionIndex Action, const uint64 NeededTrue, const uint64 NeededFalse) const override
		{
			return Action != RiverIndex;
		}
	};
	const FNoPathToRiver Check;

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromRiver, .EffectsTrue = { Hydrated }, .Cost = 1.f, .bHasWorldCheck = true },
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 3.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), &Check };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The cheaper river fails its check, so the puddle is used"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromPuddle")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_FailedWorldCheckDropsNothing, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.FailedWorldCheckDropsNothing", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_FailedWorldCheckDropsNothing::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Fed = 0;
	constexpr FEcoActionIndex HuntIndex = 1;
	static const FName Graze(TEXT("Graze"));
	static const FName Hunt(TEXT("Hunt"));

	/** No prey is in reach. */
	struct FNoPrey final : IEcoWorldCheck
	{
		bool IsValid(const FEcoActionIndex Action, const uint64 NeededTrue, const uint64 NeededFalse) const override
		{
			return Action != HuntIndex;
		}
	};
	const FNoPrey Check;

	// Both lead to the same state, and Graze is already queued when the cheaper Hunt is tried.
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = Graze, .EffectsTrue = { Fed }, .Cost = 4.f },
		{ .DebugName = Hunt, .EffectsTrue = { Fed }, .Cost = 2.f, .bHasWorldCheck = true },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Fed } }, Actions, FEcoPlanBudget(), &Check };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Hunt fails its check, so it does not drop the dearer Graze"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Graze")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_LeftOutActionIsNeverUsed, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.LeftOutActionIsNeverUsed", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_LeftOutActionIsNeverUsed::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName DrinkFromRiver(TEXT("DrinkFromRiver"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromRiver, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 3.f },
	};
	const TArray<bool> RiverLeftOut = { true, false };
	const FEcoPlanResult Result = EcoPlanner::Plan({ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), nullptr, RiverLeftOut });
	TestEqual(TEXT("The cheaper river is left out, so the puddle is used"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromPuddle")));

	const TArray<bool> BothLeftOut = { true, true };
	const FEcoPlanResult NoneLeft = EcoPlanner::Plan({ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), nullptr, BothLeftOut });
	TestEqual(TEXT("With every action left out there is no plan"), NoneLeft.Status, EEcoPlanSearchStatus::NoPlan);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_LeftOutFlagsOfAnotherSizeAreIgnored, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.LeftOutFlagsOfAnotherSizeAreIgnored", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_LeftOutFlagsOfAnotherSizeAreIgnored::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName DrinkFromRiver(TEXT("DrinkFromRiver"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromRiver, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 3.f },
	};
	const TArray<bool> OneFlag = { true };
	const TArray<bool> ThreeFlags = { true, false, false };

	// The warning comes every time, so it is counted; the ensure fires once per session, so it is only swallowed.
	AddExpectedMessagePlain(TEXT("1 left-out flags for 2 actions, so none is left out"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("3 left-out flags for 2 actions, so none is left out"), ELogVerbosity::Warning);
	const FEnsureScope FlagsGuard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("left-out flags")) != nullptr; });
	const FEcoPlanResult TooFew = EcoPlanner::Plan({ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), nullptr, OneFlag });
	const FEcoPlanResult TooMany = EcoPlanner::Plan({ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), nullptr, ThreeFlags });

	TestEqual(TEXT("Fewer flags than actions are ignored, so the river is used"), EcoPlannerTests::PlanNames(TooFew, Actions), FString(TEXT("DrinkFromRiver")));
	TestEqual(TEXT("More flags than actions are ignored too"), EcoPlannerTests::PlanNames(TooMany, Actions), FString(TEXT("DrinkFromRiver")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_RequestCostsReplaceActionCosts, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.RequestCostsReplaceActionCosts", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_RequestCostsReplaceActionCosts::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName DrinkFromRiver(TEXT("DrinkFromRiver"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromRiver, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 4.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	const FEcoPlanResult OwnCosts = EcoPlanner::Plan(Request);
	TestEqual(TEXT("With no costs given, the river's own cost makes it cheaper"), EcoPlannerTests::PlanNames(OwnCosts, Actions), FString(TEXT("DrinkFromRiver")));

	const TArray<float> FarRiver = { 5.f, 3.f };
	Request.Costs = FarRiver;
	const FEcoPlanResult GivenCosts = EcoPlanner::Plan(Request);
	TestEqual(TEXT("The request's cost makes the river dearer, so the puddle is used"), EcoPlannerTests::PlanNames(GivenCosts, Actions), FString(TEXT("DrinkFromPuddle")));
	TestEqual(TEXT("At the request's cost"), GivenCosts.TotalCost, 3.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_CostsOfAnotherSizeAreIgnored, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.CostsOfAnotherSizeAreIgnored", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_CostsOfAnotherSizeAreIgnored::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName DrinkFromRiver(TEXT("DrinkFromRiver"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromRiver, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 3.f },
	};
	const TArray<float> OneCost = { 5.f };
	const TArray<float> ThreeCosts = { 5.f, 3.f, 3.f };
	FEcoPlanRequest TooFew{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	TooFew.Costs = OneCost;
	FEcoPlanRequest TooMany = TooFew;
	TooMany.Costs = ThreeCosts;

	// The warning comes every time, so it is counted; the ensure fires once per session, so it is only swallowed.
	AddExpectedMessagePlain(TEXT("1 costs for 2 actions, so each action's own cost is used"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("3 costs for 2 actions, so each action's own cost is used"), ELogVerbosity::Warning);
	const FEnsureScope CostsGuard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("costs for")) != nullptr; });
	const FEcoPlanResult FewerResult = EcoPlanner::Plan(TooFew);
	const FEcoPlanResult MoreResult = EcoPlanner::Plan(TooMany);

	TestEqual(TEXT("Fewer costs than actions are ignored, so the river's own cost wins"), EcoPlannerTests::PlanNames(FewerResult, Actions), FString(TEXT("DrinkFromRiver")));
	TestEqual(TEXT("More costs than actions are ignored too"), EcoPlannerTests::PlanNames(MoreResult, Actions), FString(TEXT("DrinkFromRiver")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NonPositiveRequestCostIsUnusable, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.NonPositiveRequestCostIsUnusable", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NonPositiveRequestCostIsUnusable::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName DrinkFromRiver(TEXT("DrinkFromRiver"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromRiver, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 3.f },
	};
	const TArray<float> FreeRiver = { 0.f, 3.f };
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Costs = FreeRiver;

	// The warning comes every time, so it is counted; the ensure fires once per session, so it is only swallowed.
	AddExpectedMessagePlain(TEXT("action DrinkFromRiver costs 0 (from the request), so this search never uses it; a cost must be above 0"), ELogVerbosity::Warning);
	const FEnsureScope CostGuard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("a cost must be above 0")) != nullptr; });
	const FEcoPlanResult Free = EcoPlanner::Plan(Request);
	TestEqual(TEXT("The request's cost of 0 makes the river unusable, though its own cost is valid"), EcoPlannerTests::PlanNames(Free, Actions), FString(TEXT("DrinkFromPuddle")));

	AddExpectedMessagePlain(TEXT("action DrinkFromRiver costs -5 (from the request), so this search never uses it"), ELogVerbosity::Warning);
	const TArray<float> NegativeRiver = { -5.f, 3.f };
	Request.Costs = NegativeRiver;
	const FEcoPlanResult Negative = EcoPlanner::Plan(Request);
	TestEqual(TEXT("And so does a negative one"), EcoPlannerTests::PlanNames(Negative, Actions), FString(TEXT("DrinkFromPuddle")));

	// A caller that passes every action's own cost unchanged is not the one to fix.
	const TArray<FEcoPlanAction> FreeActions = { { .DebugName = DrinkFromRiver, .EffectsTrue = { Hydrated }, .Cost = 0.f }, Actions[1] };
	AddExpectedMessagePlain(TEXT("action DrinkFromRiver costs 0 (its own cost), so this search never uses it"), ELogVerbosity::Warning);
	Request.Actions = FreeActions;
	Request.Costs = FreeRiver;
	const FEcoPlanResult OwnCost = EcoPlanner::Plan(Request);
	TestEqual(TEXT("A request repeating the action's own cost of 0 leaves it unusable"), EcoPlannerTests::PlanNames(OwnCost, FreeActions), FString(TEXT("DrinkFromPuddle")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_RequestCostReplacesAnUnusableOne, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.RequestCostReplacesAnUnusableOne", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_RequestCostReplacesAnUnusableOne::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoPlanAction> Actions = { { .DebugName = Drink, .EffectsTrue = { Hydrated }, .Cost = 0.f } };
	const TArray<float> Costs = { 2.f };
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Costs = Costs;
	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The request's valid cost makes the action usable, with no warning about its own cost of 0"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Drink")));
	TestEqual(TEXT("At the request's cost"), Result.TotalCost, 2.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_LeftOutActionsCostIsNotChecked, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.LeftOutActionsCostIsNotChecked", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_LeftOutActionsCostIsNotChecked::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName DrinkFromRiver(TEXT("DrinkFromRiver"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = DrinkFromRiver, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .DebugName = DrinkFromPuddle, .EffectsTrue = { Hydrated }, .Cost = 3.f },
	};
	const TArray<bool> NoRiver = { true, false };
	const TArray<float> Costs = { 0.f, 2.f };
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.LeftOutActions = NoRiver;
	Request.Costs = Costs;
	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The river is left out, so its cost of 0 is not warned about and the puddle is used"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromPuddle")));
	TestEqual(TEXT("At the request's cost"), Result.TotalCost, 2.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_WorldCheckOnlyForFlaggedActions,EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.WorldCheckOnlyForFlaggedActions", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_WorldCheckOnlyForFlaggedActions::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	constexpr FEcoActionIndex GoToWaterIndex = 0;

	/** Counts the calls for each action and lets everything through. */
	struct FCountingCheck final : IEcoWorldCheck
	{
		mutable TArray<int32> CallsPerAction = { 0, 0 };

		bool IsValid(const FEcoActionIndex Action, const uint64 NeededTrue, const uint64 NeededFalse) const override
		{
			++CallsPerAction[Action];
			return true;
		}
	};
	const FCountingCheck Check;

	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f, .bHasWorldCheck = true },
		{ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), &Check };

	EcoPlanner::Plan(Request);

	TestEqual(TEXT("The flagged action is checked once, when the search is about to apply it"), Check.CallsPerAction[GoToWaterIndex], 1);
	TestEqual(TEXT("The unflagged action is never checked"), Check.CallsPerAction[1], 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_WorldCheckSeesNeededFacts, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.WorldCheckSeesNeededFacts", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_WorldCheckSeesNeededFacts::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId AtWater = 3;
	constexpr FEcoFactId Startled = 4;
	constexpr FEcoFactId Hydrated = 5;

	/** Remembers the masks it was given. */
	struct FRecordingCheck final : IEcoWorldCheck
	{
		mutable uint64 SeenNeededTrue = 0;
		mutable uint64 SeenNeededFalse = 0;

		bool IsValid(const FEcoActionIndex Action, const uint64 NeededTrue, const uint64 NeededFalse) const override
		{
			SeenNeededTrue = NeededTrue;
			SeenNeededFalse = NeededFalse;
			return true;
		}
	};
	const FRecordingCheck Check;

	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { AtWater }, .PreconditionsFalse = { Startled }, .EffectsTrue = { Hydrated }, .Cost = 1.f, .bHasWorldCheck = true },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ AtWater }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), &Check };

	EcoPlanner::Plan(Request);

	TestTrue(TEXT("The check sees the facts the node still needs true, before the action is applied"), Check.SeenNeededTrue == (static_cast<uint64>(1) << Hydrated));
	TestTrue(TEXT("Nothing is needed false yet at that node"), Check.SeenNeededFalse == 0);
	return true;
}

namespace
{
	/** The facts as a bit mask, built here without the planner's helpers. */
	uint64 OracleMask(const TArray<FEcoFactId>& Facts)
	{
		uint64 Mask = 0;
		for (const FEcoFactId Fact : Facts)
		{
			Mask |= static_cast<uint64>(1) << Fact;
		}

		return Mask;
	}

	/** An action as the oracle sees it: masks built once per domain. */
	struct FOracleAction
	{
		uint64 PreconditionsTrue = 0;
		uint64 PreconditionsFalse = 0;
		uint64 EffectsTrue = 0;
		uint64 EffectsFalse = 0;
		float Cost = 0.f;
	};

	/**
	 * Cheapest cost of a sequence of at most StepsLeft actions that makes every Goal fact true from State; -1 if none.
	 * Tries every sequence forward, with no heuristic, so it shares nothing with the planner's backward A*.
	 */
	float ExhaustiveCheapestCost(const TArray<FOracleAction>& Actions, const uint64 State, const uint64 Goal, const int32 StepsLeft)
	{
		if ((State & Goal) == Goal)
		{
			return 0.f;
		}

		if (StepsLeft == 0)
		{
			return -1.f;
		}

		float Cheapest = -1.f;
		for (const FOracleAction& Action : Actions)
		{
			const bool bApplicable = (State & Action.PreconditionsTrue) == Action.PreconditionsTrue && (State & Action.PreconditionsFalse) == 0;
			const uint64 Next = (State & ~Action.EffectsFalse) | Action.EffectsTrue;
			if (!bApplicable || Next == State) // An action that changes nothing never helps.
			{
				continue;
			}

			const float Rest = ExhaustiveCheapestCost(Actions, Next, Goal, StepsLeft - 1);
			const bool bIsCheaper = Rest >= 0.f && (Cheapest < 0.f || Action.Cost + Rest < Cheapest);
			if (bIsCheaper)
			{
				Cheapest = Action.Cost + Rest;
			}
		}

		return Cheapest;
	}

	/** How the oracle draws action costs. */
	enum class EOracleCosts : uint8
	{
		WholeNumbers,
		Fractional,
	};

	/** Which kinds of facts the oracle's actions use. */
	enum class EOracleFacts : uint8
	{
		PositiveOnly,
		WithFalseFacts,
	};

	/** Number of seeded random domains each randomized test plans. */
	constexpr int32 NumRandomDomains = 200;

	/** Deepest plan the random domains allow. */
	constexpr int32 RandomDomainMaxDepth = 4;

	/** A seeded random domain: its actions, the facts true now and the goal's facts. */
	struct FRandomDomain
	{
		TArray<FEcoPlanAction> Actions;
		TArray<FEcoFactId> CurrentFacts;
		TArray<FEcoFactId> GoalFacts;
	};

	/**
	 * A random domain over facts 0-5 with 7 actions, the same for the same seed. Whole-number costs are 1-4;
	 * fractional costs are 0.1-4.0 regardless of the number of effects. With false facts, each action may also make
	 * a fact false and need a fact false, even one it makes true or needs true.
	 */
	FRandomDomain MakeRandomDomain(const int32 Seed, const EOracleCosts Costs, const EOracleFacts Facts)
	{
		constexpr int32 NumFacts = 6;
		constexpr int32 NumActions = 7;

		FRandomStream Stream(Seed);
		FRandomDomain Domain;
		for (int32 Index = 0; Index < NumActions; ++Index)
		{
			FEcoPlanAction Action;
			const int32 NumEffectsTrue = Stream.RandRange(1, 2);
			while (Action.EffectsTrue.Num() < NumEffectsTrue)
			{
				Action.EffectsTrue.AddUnique(Stream.RandRange(0, NumFacts - 1));
			}

			const int32 NumPreconditions = Stream.RandRange(0, 2);
			for (int32 Precondition = 0; Precondition < NumPreconditions; ++Precondition)
			{
				const FEcoFactId Fact = Stream.RandRange(0, NumFacts - 1);
				if (!Action.EffectsTrue.Contains(Fact))
				{
					Action.PreconditionsTrue.AddUnique(Fact);
				}
			}

			Action.Cost = Costs == EOracleCosts::Fractional ? Stream.RandRange(1, 40) / 10.f : static_cast<float>(Stream.RandRange(1, 4));
			if (Facts == EOracleFacts::WithFalseFacts)
			{
				const FEcoFactId MadeFalse = Stream.RandRange(0, NumFacts - 1);
				if (Stream.FRand() < 0.5f)
				{
					Action.EffectsFalse.Add(MadeFalse);
				}

				const FEcoFactId MustBeFalse = Stream.RandRange(0, NumFacts - 1);
				if (Stream.FRand() < 0.5f)
				{
					Action.PreconditionsFalse.Add(MustBeFalse);
				}
			}

			Domain.Actions.Add(Action);
		}

		for (FEcoFactId Fact = 0; Fact < NumFacts; ++Fact)
		{
			if (Stream.FRand() < 0.3f)
			{
				Domain.CurrentFacts.Add(Fact);
			}
		}

		const int32 NumGoalFacts = Stream.RandRange(1, 2);
		while (Domain.GoalFacts.Num() < NumGoalFacts)
		{
			Domain.GoalFacts.AddUnique(Stream.RandRange(0, NumFacts - 1));
		}

		return Domain;
	}

	/**
	 * A random domain's budget. A node needs each of 6 facts true, false or neither, at depths 0-4:
	 * at most 3^6 × 5 = 3645 states, so MaxNodes never cuts the search.
	 */
	FEcoPlanBudget MakeRandomDomainBudget()
	{
		return FEcoPlanBudget{ .MaxNodes = 5000, .MaxDepth = RandomDomainMaxDepth };
	}

	/**
	 * Plans the seeded random domains and checks each against ExhaustiveCheapestCost: same answer, same cost, and a
	 * plan that replays forward. Reports the first mismatch with its seed.
	 */
	void CheckAgainstExhaustiveSearch(FAutomationTestBase& Test, const EOracleCosts Costs, const EOracleFacts Facts)
	{
		// Sums of the same costs in a different order may differ in the last bits.
		constexpr float CostTolerance = 1.e-4f;

		for (int32 Seed = 1; Seed <= NumRandomDomains; ++Seed)
		{
			const FRandomDomain Domain = MakeRandomDomain(Seed, Costs, Facts);
			const TArray<FEcoPlanAction>& Actions = Domain.Actions;
			const TArray<FEcoFactId>& CurrentFacts = Domain.CurrentFacts;
			const TArray<FEcoFactId>& GoalFacts = Domain.GoalFacts;
			const FEcoPlanRequest Request{ EcoPlannerTests::MakeState(CurrentFacts), FEcoPlanGoal{ GoalFacts }, Actions, MakeRandomDomainBudget() };

			const FEcoPlanResult Result = EcoPlanner::Plan(Request);

			TArray<FOracleAction> OracleActions;
			for (const FEcoPlanAction& Action : Actions)
			{
				OracleActions.Add({ OracleMask(Action.PreconditionsTrue), OracleMask(Action.PreconditionsFalse), OracleMask(Action.EffectsTrue), OracleMask(Action.EffectsFalse), Action.Cost });
			}

			const uint64 GoalMask = OracleMask(GoalFacts);
			const float OracleCost = ExhaustiveCheapestCost(OracleActions, OracleMask(CurrentFacts), GoalMask, RandomDomainMaxDepth);

			const bool bOracleFound = OracleCost >= 0.f;
			const bool bPlannerFound = Result.Status == EEcoPlanSearchStatus::Found;
			const bool bSameAnswer = bOracleFound == bPlannerFound && (!bOracleFound || FMath::IsNearlyEqual(Result.TotalCost, OracleCost, CostTolerance));
			if (!bSameAnswer)
			{
				Test.AddError(FString::Printf(TEXT("Seed %d: the planner %s (cost %.3f), the exhaustive search %s (cost %.3f)"), Seed,
					bPlannerFound ? TEXT("found a plan") : TEXT("found none"), Result.TotalCost,
					bOracleFound ? TEXT("found a plan") : TEXT("found none"), OracleCost));
				return;
			}

			// Replay the plan forward: each action's preconditions hold when it runs, and the goal holds at the end.
			uint64 State = OracleMask(CurrentFacts);
			float ReplayCost = 0.f;
			bool bEveryPreconditionHolds = true;
			for (const FEcoActionIndex Index : Result.ActionIndices)
			{
				const FEcoPlanAction& Action = Actions[Index];
				const uint64 PreconditionsTrue = OracleMask(Action.PreconditionsTrue);
				bEveryPreconditionHolds = bEveryPreconditionHolds && (State & PreconditionsTrue) == PreconditionsTrue && (State & OracleMask(Action.PreconditionsFalse)) == 0;
				State = (State & ~OracleMask(Action.EffectsFalse)) | OracleMask(Action.EffectsTrue);
				ReplayCost += Action.Cost;
			}

			const bool bGoalReached = (State & GoalMask) == GoalMask;
			const bool bPlanIsValid = bEveryPreconditionHolds && bGoalReached && FMath::IsNearlyEqual(ReplayCost, Result.TotalCost, CostTolerance);
			if (bPlannerFound && !bPlanIsValid)
			{
				Test.AddError(FString::Printf(TEXT("Seed %d: the plan fails when replayed (preconditions hold: %s, goal reached: %s, cost %.3f of %.3f)"), Seed,
					bEveryPreconditionHolds ? TEXT("yes") : TEXT("no"), bGoalReached ? TEXT("yes") : TEXT("no"), ReplayCost, Result.TotalCost));
				return;
			}
		}
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_MatchesExhaustiveSearch, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.MatchesExhaustiveSearch", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_MatchesExhaustiveSearch::RunTest(const FString& Parameters)
{
	CheckAgainstExhaustiveSearch(*this, EOracleCosts::WholeNumbers, EOracleFacts::PositiveOnly);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_MatchesExhaustiveSearchFractionalCosts, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.MatchesExhaustiveSearchFractionalCosts", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_MatchesExhaustiveSearchFractionalCosts::RunTest(const FString& Parameters)
{
	CheckAgainstExhaustiveSearch(*this, EOracleCosts::Fractional, EOracleFacts::PositiveOnly);
	return true;
}


IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_MatchesExhaustiveSearchWithFalseFacts, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.MatchesExhaustiveSearchWithFalseFacts", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_MatchesExhaustiveSearchWithFalseFacts::RunTest(const FString& Parameters)
{
	CheckAgainstExhaustiveSearch(*this, EOracleCosts::Fractional, EOracleFacts::WithFalseFacts);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_TheCheckAgreesWithDoingThePlan, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.TheCheckAgreesWithDoingThePlan", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_TheCheckAgreesWithDoingThePlan::RunTest(const FString& Parameters)
{
	// Each domain's plan is checked from the facts it was made from, where it must work, and again with each fact
	// in turn changed, where stepping through it with masks says whether it still does.
	int32 NumPlans = 0;
	int32 NumBroken = 0;
	for (int32 Seed = 1; Seed <= NumRandomDomains; ++Seed)
	{
		const FRandomDomain Domain = MakeRandomDomain(Seed, EOracleCosts::Fractional, EOracleFacts::WithFalseFacts);
		const FEcoPlanGoal Goal{ Domain.GoalFacts };
		const FEcoWorldState Current = EcoPlannerTests::MakeState(Domain.CurrentFacts);
		const FEcoPlanResult Plan = EcoPlanner::Plan({ Current, Goal, Domain.Actions, MakeRandomDomainBudget() });
		if (Plan.Status != EEcoPlanSearchStatus::Found)
		{
			continue;
		}

		++NumPlans;
		for (FEcoFactId Changed = INDEX_NONE; Changed < 6; ++Changed)
		{
			FEcoWorldState Facts = Current;
			Facts.Set(Changed, !Facts.Get(Changed));

			uint64 State = Facts.GetBits();
			bool bWorks = true;
			for (const FEcoActionIndex Index : Plan.ActionIndices)
			{
				const FEcoPlanAction& Action = Domain.Actions[Index];
				const uint64 PreconditionsTrue = OracleMask(Action.PreconditionsTrue);
				bWorks = bWorks && (State & PreconditionsTrue) == PreconditionsTrue && (State & OracleMask(Action.PreconditionsFalse)) == 0;
				State = (State & ~OracleMask(Action.EffectsFalse)) | OracleMask(Action.EffectsTrue);
			}

			const uint64 GoalMask = OracleMask(Domain.GoalFacts);
			bWorks = bWorks && (State & GoalMask) == GoalMask;
			NumBroken += bWorks ? 0 : 1;

			const bool bCheckPasses = !EcoPlanner::FindUnmetFact(Facts, Goal, Domain.Actions, Plan.ActionIndices, EEcoFirstStep::NotStarted, FEcoWorldState()).IsSet();
			if (bCheckPasses != bWorks || (Changed == INDEX_NONE && !bCheckPasses))
			{
				AddError(FString::Printf(TEXT("Seed %d with fact %d changed: the plan %s, but the check says it %s"), Seed, Changed, bWorks ? TEXT("works") : TEXT("does not work"), bCheckPasses ? TEXT("does") : TEXT("does not")));
				return true;
			}
		}
	}

	TestTrue(TEXT("The domains give plans, and changes that break some of them"), NumPlans > 20 && NumBroken > 20);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_CostsDoNotDecideWhetherAPlanFits, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.CostsDoNotDecideWhetherAPlanFits", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_CostsDoNotDecideWhetherAPlanFits::RunTest(const FString& Parameters)
{
	// Each domain is searched with its own costs and with redrawn ones. A search the node limit does not stop
	// must find a plan with both or with neither, so its failure can be remembered while costs change.
	for (int32 Seed = 1; Seed <= NumRandomDomains; ++Seed)
	{
		const FRandomDomain Domain = MakeRandomDomain(Seed, EOracleCosts::Fractional, EOracleFacts::WithFalseFacts);
		TArray<float> Redrawn;
		FRandomStream Stream(-Seed);
		for (int32 Index = 0; Index < Domain.Actions.Num(); ++Index)
		{
			Redrawn.Add(Stream.RandRange(1, 40) / 10.f);
		}

		FEcoPlanRequest Request{ EcoPlannerTests::MakeState(Domain.CurrentFacts), FEcoPlanGoal{ Domain.GoalFacts }, Domain.Actions, MakeRandomDomainBudget() };
		const EEcoPlanSearchStatus OwnCosts = EcoPlanner::Plan(Request).Status;
		Request.Costs = Redrawn;
		const EEcoPlanSearchStatus RedrawnCosts = EcoPlanner::Plan(Request).Status;

		const bool bNodeLimit = OwnCosts == EEcoPlanSearchStatus::NodeLimit || RedrawnCosts == EEcoPlanSearchStatus::NodeLimit;
		const bool bSameAnswer = (OwnCosts == EEcoPlanSearchStatus::Found) == (RedrawnCosts == EEcoPlanSearchStatus::Found);
		if (bNodeLimit || !bSameAnswer)
		{
			AddError(FString::Printf(TEXT("Seed %d: status %d with its own costs, %d with others"), Seed, static_cast<int32>(OwnCosts), static_cast<int32>(RedrawnCosts)));
			return true;
		}
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_RequestCostsSearchAsActionCosts, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.RequestCostsSearchAsActionCosts", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_RequestCostsSearchAsActionCosts::RunTest(const FString& Parameters)
{
	// Each domain is searched twice: with its own costs, and with every action's own cost redrawn
	// but the original costs given in the request. A search that read an action's own cost in the path cost
	// or the heuristic would plan, cost or expand differently. Every cost here is above 0, so this says nothing
	// about which cost the check above 0 reads.
	for (int32 Seed = 1; Seed <= NumRandomDomains; ++Seed)
	{
		const FRandomDomain Domain = MakeRandomDomain(Seed, EOracleCosts::Fractional, EOracleFacts::WithFalseFacts);
		TArray<float> Costs;
		TArray<FEcoPlanAction> RedrawnActions = Domain.Actions;
		FRandomStream Stream(-Seed);
		for (FEcoPlanAction& Action : RedrawnActions)
		{
			Costs.Add(Action.Cost);
			Action.Cost = Stream.RandRange(1, 40) / 10.f;
		}

		const FEcoWorldState Current = EcoPlannerTests::MakeState(Domain.CurrentFacts);
		const FEcoPlanResult OwnCosts = EcoPlanner::Plan({ Current, FEcoPlanGoal{ Domain.GoalFacts }, Domain.Actions, MakeRandomDomainBudget() });
		FEcoPlanRequest Given{ Current, FEcoPlanGoal{ Domain.GoalFacts }, RedrawnActions, MakeRandomDomainBudget() };
		Given.Costs = Costs;
		const FEcoPlanResult GivenCosts = EcoPlanner::Plan(Given);

		const bool bSameSearch = OwnCosts.Status == GivenCosts.Status && OwnCosts.ActionIndices == GivenCosts.ActionIndices
			&& OwnCosts.TotalCost == GivenCosts.TotalCost && OwnCosts.NodesExpanded == GivenCosts.NodesExpanded;
		if (!bSameSearch)
		{
			AddError(FString::Printf(TEXT("Seed %d: own costs give %d actions at %.3f after %d nodes, the request's costs %d actions at %.3f after %d nodes"), Seed,
				OwnCosts.ActionIndices.Num(), OwnCosts.TotalCost, OwnCosts.NodesExpanded, GivenCosts.ActionIndices.Num(), GivenCosts.TotalCost, GivenCosts.NodesExpanded));
			return true;
		}
	}

	return true;
}

#endif
