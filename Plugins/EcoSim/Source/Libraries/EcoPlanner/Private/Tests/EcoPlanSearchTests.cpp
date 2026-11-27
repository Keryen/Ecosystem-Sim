// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoActionDef.h"
#include "EcoPlannerTests.h"
#include "EcoPlanSearch.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_InvalidGoalFactsReadAsSatisfied, "EcoSim.Planner.Search.InvalidGoalFactsReadAsSatisfied", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_InvalidGoalFactsReadAsSatisfied::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName Drink(TEXT("Drink"));

	const TArray<FEcoActionDef> Actions = {
		{ Drink, { AtWater }, { Hydrated }, 1.f },
	};
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { INDEX_NONE } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A goal made only of invalid ids reads as already satisfied"), Result.Status == EEcoPlanStatus::Found);
	TestTrue(TEXT("Its plan is empty"), Result.ActionIndices.IsEmpty());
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_EqualCostTieGoesToFirstNode, "EcoSim.Planner.Search.EqualCostTieGoesToFirstNode", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_EqualCostTieGoesToFirstNode::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	static const FName GoToWater(TEXT("GoToWater"));
	static const FName Drink(TEXT("Drink"));
	static const FName DrinkFromPuddle(TEXT("DrinkFromPuddle"));

	// The order matters here: it decides which node is created first.
	const TArray<FEcoActionDef> Actions = {
		{ GoToWater, { KnowsWater }, { AtWater }, 2.f },
		{ Drink, { AtWater }, { Hydrated }, 1.f },
		{ DrinkFromPuddle, { KnowsWater }, { Hydrated }, 3.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ KnowsWater }), FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Both plans cost 3; the puddle's node is created first, while the root is expanded"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromPuddle")));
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

#endif
