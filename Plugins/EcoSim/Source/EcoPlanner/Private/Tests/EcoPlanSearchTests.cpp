// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoActionDef.h"
#include "EcoPlannerTests.h"
#include "EcoPlanSearch.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Each test declares its own facts, names and actions. Fact ids, action order and costs vary between tests on
// purpose, so a pass does not depend on one data set; the search reads ids and costs, never names.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DrinkWhenWaterKnown, "EcoSim.Planner.Search.DrinkWhenWaterKnown", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DrinkWhenWaterKnown::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Explore, {}, { KnowsWater }, 5.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A plan is found"), Result.Status == EEcoPlanStatus::Found);
	TestEqual(TEXT("A rabbit that knows where water is goes there and drinks"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("GoToWater, Drink")));
	TestEqual(TEXT("The plan costs 2 + 1"), Result.TotalCost, 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_ExploreThenDrinkWhenUnknown, "EcoSim.Planner.Search.ExploreThenDrinkWhenUnknown", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_ExploreThenDrinkWhenUnknown::RunTest(const FString& Parameters)
{
	// The highest fact ids, up to bit 63, and the actions listed in reverse.
	constexpr FEcoFactId KnowsWater = 61;
	constexpr FEcoFactId AtWater = 62;
	constexpr FEcoFactId Hydrated = 63;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Drink, { AtWater }, { Hydrated }, 1.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Explore, {}, { KnowsWater }, 5.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A plan is found"), Result.Status == EEcoPlanStatus::Found);
	TestEqual(TEXT("A rabbit that doesn't know where water is explores first"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("The plan costs 5 + 2 + 1"), Result.TotalCost, 8.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_CheaperPlanWins, "EcoSim.Planner.Search.CheaperPlanWins", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_CheaperPlanWins::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 10;
	constexpr FEcoFactId AtWater = 20;
	constexpr FEcoFactId Hydrated = 30;
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ DrinkFromPuddle, { KnowsWater }, { Hydrated }, 2.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A puddle at cost 2 beats GoToWater, Drink at cost 3"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromPuddle")));
	TestEqual(TEXT("The puddle's cost is returned"), Result.TotalCost, 2.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_CostlierShortcutLoses, "EcoSim.Planner.Search.CostlierShortcutLoses", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_CostlierShortcutLoses::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 3;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Drink(TEXT("Drink"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));
	static const FName GoToWater(TEXT("GoToWater"));

	const TArray<FEcoActionDef> Actions = {
		{ Drink, { AtWater }, { Hydrated }, 1.f },
		{ DrinkFromPuddle, { KnowsWater }, { Hydrated }, 4.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A one-action plan at cost 4 loses to a two-action plan at cost 3"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("GoToWater, Drink")));
	TestEqual(TEXT("The cheaper plan's cost is returned"), Result.TotalCost, 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_MultipleGoalFacts, "EcoSim.Planner.Search.MultipleGoalFacts", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_MultipleGoalFacts::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 7;
	constexpr FEcoFactId AtWater = 0;
	constexpr FEcoFactId Hydrated = 33;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Explore, {}, { KnowsWater }, 4.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 3.f },
		{ Drink, { AtWater }, { Hydrated }, 2.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated, KnowsWater } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("One plan makes both goal facts true"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("Explore serves both facts and is paid once: 4 + 3 + 2"), Result.TotalCost, 9.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_UnreachableGoal, "EcoSim.Planner.Search.UnreachableGoal", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_UnreachableGoal::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId Hydrated = 5;
	static const FName Explore(TEXT("Explore"));

	const TArray<FEcoActionDef> Actions = {
		{ Explore, {}, { KnowsWater }, 5.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("No action makes Hydrated true, so there is no plan"), Result.Status == EEcoPlanStatus::NoPlan);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_GoalAlreadySatisfied, "EcoSim.Planner.Search.GoalAlreadySatisfied", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_GoalAlreadySatisfied::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId AtWater = 12;
	constexpr FEcoFactId Hydrated = 13;
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ Hydrated }), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A goal that already holds is found"), Result.Status == EEcoPlanStatus::Found);
	TestTrue(TEXT("Its plan is empty"), Result.ActionIndices.IsEmpty());
	TestEqual(TEXT("An empty plan costs nothing"), Result.TotalCost, 0.f);
	TestEqual(TEXT("No node is expanded"), Result.NodesExpanded, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DoesNotRepeatSatisfiedEffect, "EcoSim.Planner.Search.DoesNotRepeatSatisfiedEffect", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DoesNotRepeatSatisfiedEffect::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 40;
	constexpr FEcoFactId AtWater = 41;
	constexpr FEcoFactId Hydrated = 42;
	static const FName Drink(TEXT("Drink"));
	static const FName GoToWater(TEXT("GoToWater"));

	const TArray<FEcoActionDef> Actions = {
		{ Drink, { AtWater }, { Hydrated }, 1.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ AtWater }), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A rabbit already at water only drinks, though it doesn't know where water is"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Drink")));
	TestTrue(TEXT("The search stays small"), Result.NodesExpanded < 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_IgnoresActionsWithoutEffects, "EcoSim.Planner.Search.IgnoresActionsWithoutEffects", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_IgnoresActionsWithoutEffects::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Idle(TEXT("Idle"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Idle, {}, {}, 0.1f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A cheap action that changes nothing never enters the plan"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("GoToWater, Drink")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_UnknownGoalFactIsUnreachable, "EcoSim.Planner.Search.UnknownGoalFactIsUnreachable", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_UnknownGoalFactIsUnreachable::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 2;
	constexpr FEcoFactId Unknown = FEcoFactRegistry::MaxFacts;
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoActionDef> Actions = {
		{ DrinkFromPuddle, {}, { Hydrated }, 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated, Unknown } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A goal that needs an unknown fact has no plan, even when its other facts are reachable"), Result.Status == EEcoPlanStatus::NoPlan);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_UnknownPreconditionBlocksAction, "EcoSim.Planner.Search.UnknownPreconditionBlocksAction", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_UnknownPreconditionBlocksAction::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 9;
	static const FName Drink(TEXT("Drink"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoActionDef> Actions = {
		{ Drink, { INDEX_NONE }, { Hydrated }, 1.f },
		{ DrinkFromPuddle, {}, { Hydrated }, 5.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("An action needing an unknown fact never applies, so the costlier puddle is used"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromPuddle")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DepthBudgetExhausted, "EcoSim.Planner.Search.DepthBudgetExhausted", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DepthBudgetExhausted::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Explore, {}, { KnowsWater }, 5.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A three-action plan with MaxDepth 2 exhausts the budget"), Result.Status == EEcoPlanStatus::BudgetExhausted);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DepthBudgetExactlyEnough, "EcoSim.Planner.Search.DepthBudgetExactlyEnough", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DepthBudgetExactlyEnough::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 20;
	constexpr FEcoFactId AtWater = 21;
	constexpr FEcoFactId Hydrated = 22;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Explore, {}, { KnowsWater }, 5.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 3;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A three-action plan fits MaxDepth 3"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NodeBudgetExhausted, "EcoSim.Planner.Search.NodeBudgetExhausted", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NodeBudgetExhausted::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Explore, {}, { KnowsWater }, 5.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxNodes = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A plan that needs three expansions with MaxNodes 2 exhausts the budget"), Result.Status == EEcoPlanStatus::BudgetExhausted);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NodeBudgetExactlyEnough, "EcoSim.Planner.Search.NodeBudgetExactlyEnough", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NodeBudgetExactlyEnough::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 50;
	constexpr FEcoFactId AtWater = 51;
	constexpr FEcoFactId Hydrated = 52;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Explore, {}, { KnowsWater }, 5.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxNodes = 3;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A plan that needs three expansions fits MaxNodes 3"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("All three expansions are used"), Result.NodesExpanded, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DeadEndAtMaxDepthIsNoPlan, "EcoSim.Planner.Search.DeadEndAtMaxDepthIsNoPlan", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DeadEndAtMaxDepthIsNoPlan::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("Nothing makes KnowsWater true, so reaching MaxDepth there is no plan, not a budget problem"), Result.Status == EEcoPlanStatus::NoPlan);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DepthLimitKeepsShallowerPlan, "EcoSim.Planner.Search.DepthLimitKeepsShallowerPlan", EcoPlannerTests::TestFlags)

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
	const TArray<FEcoActionDef> Actions = {
		{ Start, {}, { Z }, 1.f },
		{ Direct, { Z }, { Y }, 10.f },
		{ Long1, { Z }, { W2 }, 1.f },
		{ Long2, { W2 }, { W1 }, 1.f },
		{ Long3, { W1 }, { Y }, 1.f },
		{ Finish, { Y }, { Goal }, 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Goal } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 4;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The 5-action cheapest plan is too deep, so the 3-action plan that fits is returned"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Start, Direct, Finish")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_SameRequestTwiceIsIdentical, "EcoSim.Planner.Search.SameRequestTwiceIsIdentical", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_SameRequestTwiceIsIdentical::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;

	const TArray<FEcoActionDef> Actions = {
		{ NAME_None, {}, { KnowsWater }, 5.f },
		{ NAME_None, { KnowsWater }, { AtWater }, 2.f },
		{ NAME_None, { AtWater }, { Hydrated }, 1.f },
		{ NAME_None, { KnowsWater }, { Hydrated }, 3.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult First = EcoPlanner::Plan(Request);
	const FEcoPlanResult Second = EcoPlanner::Plan(Request);

	TestTrue(TEXT("The same request gives the same actions"), First.ActionIndices == Second.ActionIndices);
	TestTrue(TEXT("The same request gives exactly the same cost"), First.TotalCost == Second.TotalCost);
	TestEqual(TEXT("The same request expands the same number of nodes"), First.NodesExpanded, Second.NodesExpanded);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_EqualCostTiePrefersFewerActions, "EcoSim.Planner.Search.EqualCostTiePrefersFewerActions", EcoPlannerTests::TestFlags)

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
	const TArray<FEcoActionDef> Actions = {
		{ B3, { Z }, { Goal }, 1.f },
		{ B2, { Y }, { Z }, 1.f },
		{ B1, {}, { Y }, 1.f },
		{ A2, { X1, X2 }, { Goal }, 2.f },
		{ A1, {}, { X1, X2 }, 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Goal } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Of two plans costing 3, the one with two actions wins"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("A1, A2")));
	TestEqual(TEXT("It costs 3"), Result.TotalCost, 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_EqualPlansGoToEarlierAction, "EcoSim.Planner.Search.EqualPlansGoToEarlierAction", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_EqualPlansGoToEarlierAction::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	static const FName DrinkFromRiver(TEXT("DrinkFromRiver"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	const TArray<FEcoActionDef> Actions = {
		{ DrinkFromRiver, {}, { Hydrated }, 2.f },
		{ DrinkFromPuddle, {}, { Hydrated }, 2.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Same cost and length: the action listed first wins"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromRiver")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_FractionalCostsStillCheapest, "EcoSim.Planner.Search.FractionalCostsStillCheapest", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_FractionalCostsStillCheapest::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Fed = 5;
	constexpr FEcoFactId Hydrated = 6;
	static const FName EatAndDrink(TEXT("EatAndDrink"));
	static const FName Eat(TEXT("Eat"));
	static const FName Drink(TEXT("Drink"));

	// Costs below one per effect: counting facts alone would overestimate and settle for EatAndDrink at 0.5.
	const TArray<FEcoActionDef> Actions = {
		{ EatAndDrink, {}, { Fed, Hydrated }, 0.5f },
		{ Eat, {}, { Fed }, 0.2f },
		{ Drink, {}, { Hydrated }, 0.2f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Fed, Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Two cheap actions at 0.2 each beat one at 0.5"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Drink, Eat")));
	TestEqual(TEXT("The plan costs 0.4"), Result.TotalCost, 0.4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanRegressionTest_DanglingParents, "EcoSim.Planner.Regression.DanglingParents", EcoPlannerTests::TestFlags)

bool FEcoPlanRegressionTest_DanglingParents::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	// Twenty costly dead ends come first, so the root's 21 children outgrow the node array's reservation.
	TArray<FEcoActionDef> Actions;
	for (int32 Index = 1; Index <= 20; ++Index)
	{
		const FEcoFactId DeadEnd = Hydrated + Index;
		Actions.Add({ NAME_None, { DeadEnd }, { Hydrated }, 10.f + Index });
	}
	Actions.Add({ GoToWater, { KnowsWater }, { AtWater }, 1.f });
	Actions.Add({ Drink, { AtWater }, { Hydrated }, 1.f });

	FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxNodes = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The plan is rebuilt correctly after the node array grew"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("GoToWater, Drink")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanRegressionTest_ChildKeepsCurrentFacts, "EcoSim.Planner.Regression.ChildKeepsCurrentFacts", EcoPlannerTests::TestFlags)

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

	const TArray<FEcoActionDef> Actions = {
		{ Step1, { F0 }, { F1 }, 1.f },
		{ Step2, { F1 }, { F2 }, 1.f },
		{ Step3, { F2 }, { F3 }, 1.f },
		{ Shortcut, {}, { F1 }, 10.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ F0 }), FEcoGoal{ { F3 } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A precondition three steps deep is satisfied by the current state"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Step1, Step2, Step3")));
	TestEqual(TEXT("The plan costs 1 + 1 + 1"), Result.TotalCost, 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanRegressionTest_UsesRequestState, "EcoSim.Planner.Regression.UsesRequestState", EcoPlannerTests::TestFlags)

bool FEcoPlanRegressionTest_UsesRequestState::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Explore, {}, { KnowsWater }, 5.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	const FEcoPlanRequest UnknownRequest{ FEcoWorldState(), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	const FEcoPlanRequest AtWaterRequest{ EcoPlannerTests::MakeState({ AtWater }), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Unknown = EcoPlanner::Plan(UnknownRequest);
	const FEcoPlanResult AtWaterAlready = EcoPlanner::Plan(AtWaterRequest);

	TestEqual(TEXT("With nothing known, the full plan is needed"), EcoPlannerTests::PlanNames(Unknown, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("The request's own state shortens the plan"), EcoPlannerTests::PlanNames(AtWaterAlready, Actions), FString(TEXT("Drink")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanRegressionTest_ClearedFactIsUnsatisfied, "EcoSim.Planner.Regression.ClearedFactIsUnsatisfied", EcoPlannerTests::TestFlags)

bool FEcoPlanRegressionTest_ClearedFactIsUnsatisfied::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Explore(TEXT("Explore"));
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Explore, {}, { KnowsWater }, 5.f },
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	FEcoWorldState Current;
	Current.Set(KnowsWater, true);
	Current.Set(KnowsWater, false);
	const FEcoPlanRequest Request{ Current, FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A fact set back to false must be made true again"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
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
		uint64 Preconditions = 0;
		uint64 Effects = 0;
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
			const bool bApplicable = (State & Action.Preconditions) == Action.Preconditions;
			const bool bAddsAFact = (Action.Effects & ~State) != 0; // Effects only add facts, so an action adding nothing never helps.
			if (!bApplicable || !bAddsAFact)
			{
				continue;
			}

			const float Rest = ExhaustiveCheapestCost(Actions, State | Action.Effects, Goal, StepsLeft - 1);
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

	/**
	 * Plans 200 seeded random domains and checks each against ExhaustiveCheapestCost: same answer, same cost, and a
	 * plan that replays forward. Whole-number costs are 1-4; fractional costs are 0.1-4.0 regardless of the number
	 * of effects. Reports the first mismatch with its seed.
	 */
	void CheckAgainstExhaustiveSearch(FAutomationTestBase& Test, const EOracleCosts Costs)
	{
		constexpr int32 NumDomains = 200;
		constexpr int32 NumFacts = 6;
		constexpr int32 NumActions = 7;
		constexpr int32 MaxDepth = 4;
		constexpr float CostTolerance = 1.e-4f; // Sums of the same costs in a different order may differ in the last bits.

		for (int32 Seed = 1; Seed <= NumDomains; ++Seed)
		{
			FRandomStream Stream(Seed);

			TArray<FEcoActionDef> Actions;
			for (int32 Index = 0; Index < NumActions; ++Index)
			{
				FEcoActionDef Action;
				const int32 NumEffects = Stream.RandRange(1, 2);
				while (Action.Effects.Num() < NumEffects)
				{
					Action.Effects.AddUnique(Stream.RandRange(0, NumFacts - 1));
				}
				const int32 NumPreconditions = Stream.RandRange(0, 2);
				for (int32 Precondition = 0; Precondition < NumPreconditions; ++Precondition)
				{
					const FEcoFactId Fact = Stream.RandRange(0, NumFacts - 1);
					if (!Action.Effects.Contains(Fact))
					{
						Action.Preconditions.AddUnique(Fact);
					}
				}
				Action.Cost = Costs == EOracleCosts::Fractional ? Stream.RandRange(1, 40) / 10.f : static_cast<float>(Stream.RandRange(1, 4));
				Actions.Add(Action);
			}

			TArray<FEcoFactId> CurrentFacts;
			for (FEcoFactId Fact = 0; Fact < NumFacts; ++Fact)
			{
				if (Stream.FRand() < 0.3f)
				{
					CurrentFacts.Add(Fact);
				}
			}
			TArray<FEcoFactId> GoalFacts;
			const int32 NumGoalFacts = Stream.RandRange(1, 2);
			while (GoalFacts.Num() < NumGoalFacts)
			{
				GoalFacts.AddUnique(Stream.RandRange(0, NumFacts - 1));
			}

			// 6 facts at depths 0-4 allow at most 64 × 5 = 320 states, so MaxNodes never cuts the search.
			FEcoPlanRequest Request{ EcoPlannerTests::MakeState(CurrentFacts), FEcoGoal{ GoalFacts }, Actions, FEcoPlanBudget() };
			Request.Budget.MaxDepth = MaxDepth;
			Request.Budget.MaxNodes = 1000;

			const FEcoPlanResult Result = EcoPlanner::Plan(Request);

			TArray<FOracleAction> OracleActions;
			for (const FEcoActionDef& Action : Actions)
			{
				OracleActions.Add({ OracleMask(Action.Preconditions), OracleMask(Action.Effects), Action.Cost });
			}
			const uint64 GoalMask = OracleMask(GoalFacts);
			const float OracleCost = ExhaustiveCheapestCost(OracleActions, OracleMask(CurrentFacts), GoalMask, MaxDepth);

			const bool bOracleFound = OracleCost >= 0.f;
			const bool bPlannerFound = Result.Status == EEcoPlanStatus::Found;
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
				const FEcoActionDef& Action = Actions[Index];
				const uint64 Preconditions = OracleMask(Action.Preconditions);
				bEveryPreconditionHolds = bEveryPreconditionHolds && (State & Preconditions) == Preconditions;
				State |= OracleMask(Action.Effects);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_MatchesExhaustiveSearch, "EcoSim.Planner.Search.MatchesExhaustiveSearch", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_MatchesExhaustiveSearch::RunTest(const FString& Parameters)
{
	CheckAgainstExhaustiveSearch(*this, EOracleCosts::WholeNumbers);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_MatchesExhaustiveSearchFractionalCosts, "EcoSim.Planner.Search.MatchesExhaustiveSearchFractionalCosts", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_MatchesExhaustiveSearchFractionalCosts::RunTest(const FString& Parameters)
{
	CheckAgainstExhaustiveSearch(*this, EOracleCosts::Fractional);
	return true;
}

#endif
