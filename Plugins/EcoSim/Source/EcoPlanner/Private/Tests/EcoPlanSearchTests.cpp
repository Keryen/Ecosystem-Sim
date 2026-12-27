// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanAction.h"
#include "EcoPlanCheck.h"
#include "EcoPlannerTests.h"
#include "EcoPlanSearch.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

// Each test has its own facts and actions, with different ids, order and costs.
// A pass then does not depend on one set of data.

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
	// Uses the highest fact ids, up to bit 63, and lists the actions in reverse.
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DepthBudget, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.DepthBudget", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DepthBudget::RunTest(const FString& Parameters)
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

	Request.Budget.MaxDepth = 2;
	const FEcoPlanResult TooDeep = EcoPlanner::Plan(Request);
	TestTrue(TEXT("A three-action plan does not fit MaxDepth 2"), TooDeep.Status == EEcoPlanSearchStatus::DepthLimit);
	TestTrue(TEXT("The plan is empty"), TooDeep.ActionIndices.IsEmpty());

	Request.Budget.MaxDepth = 3;
	TestEqual(TEXT("It fits MaxDepth 3"), EcoPlannerTests::PlanNames(EcoPlanner::Plan(Request), Actions), FString(TEXT("Explore, GoToWater, Drink")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NodeBudget, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.NodeBudget", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NodeBudget::RunTest(const FString& Parameters)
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

	Request.Budget.MaxNodes = 2;
	const FEcoPlanResult Stopped = EcoPlanner::Plan(Request);
	TestTrue(TEXT("A plan that needs three expansions with MaxNodes 2 stops at the node limit"), Stopped.Status == EEcoPlanSearchStatus::NodeLimit);
	TestTrue(TEXT("The plan is empty"), Stopped.ActionIndices.IsEmpty());

	Request.Budget.MaxNodes = 3;
	const FEcoPlanResult Found = EcoPlanner::Plan(Request);
	TestEqual(TEXT("It fits MaxNodes 3"), EcoPlannerTests::PlanNames(Found, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("All three expansions are used"), Found.NodesExpanded, 3);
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

	// Only a tired rabbit can walk to the water, but a tired rabbit cannot drink.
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

	// Two ways from Z to Y: Direct (1 action, cost 10) or Long1 to Long3 (3 actions, cost 3).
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

	// Nothing makes AtWater true, but the search could add leaving and entering the burrow forever.
	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { AtWater, Outside }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .PreconditionsTrue = { Inside }, .EffectsTrue = { Outside }, .EffectsFalse = { Inside }, .Cost = 1.f },
		{ .PreconditionsTrue = { Outside }, .EffectsTrue = { Inside }, .EffectsFalse = { Outside }, .Cost = 1.f },
	};
	FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ Outside }), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("Going out again reaches a state already reached with fewer actions, so the search ends knowing there is no plan"), Result.Status == EEcoPlanSearchStatus::NoPlan);
	TestEqual(TEXT("After the goal, the Drink and one trip out"), Result.NodesExpanded, 3);

	// The only next action is to enter the burrow again, which leads back to a state already reached.
	Request.Budget.MaxDepth = 2;
	TestTrue(TEXT("A depth cut that hides no new state is no depth limit: a longer plan cannot exist either"), EcoPlanner::Plan(Request).Status == EEcoPlanSearchStatus::NoPlan);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NodeLimitWinsOverADepthCut, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.NodeLimitWinsOverADepthCut", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NodeLimitWinsOverADepthCut::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Hydrated = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId AtPuddle = 2;

	// The river costs less, so its node is cut at MaxDepth first. The puddle's node then hits the node limit.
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

	// Both actions need AtWater, which nothing makes true. The one that costs more is tried first,
	// so its node is already queued when the cheaper one reaches the same state.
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

	// Two ways from Shared to Goal: Long1 to Long3 (cost 3) or Short1 and Short2 (cost 7.5).
	// The search reaches Shared by the long way first, and by the short way while that node is still queued.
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

	// Nothing makes Shared true. The search reaches it in this order:
	// 3 actions, cost 3 (through A and B);
	// 2 actions, cost 7.5 (through C);
	// 3 actions, cost 4 (through A and D), which only the first path beats;
	// 2 actions, cost 8 (through E), which only the second path beats.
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

	// Nothing makes Shared true. The search reaches it in this order:
	// 3 actions, cost 5 (through A and D);
	// 4 actions, cost 4 (through A, B and C);
	// 2 actions, cost 5 (through E), which replaces the first path but not the second, which is cheaper.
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_EqualCostTiePrefersFewerActions, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.EqualCostTiePrefersFewerActions", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_EqualCostTiePrefersFewerActions::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId Goal = 0;
	constexpr FEcoFactId X = 1;
	constexpr FEcoFactId Y = 2;
	constexpr FEcoFactId Z = 3;
	constexpr FEcoFactId V = 4;
	constexpr FEcoFactId W = 5;
	constexpr FEcoFactId HoldsNow = 6;
	static const FName B1(TEXT("B1"));
	static const FName B2(TEXT("B2"));
	static const FName B3(TEXT("B3"));
	static const FName B4(TEXT("B4"));
	static const FName A1(TEXT("A1"));
	static const FName A2(TEXT("A2"));
	static const FName A3(TEXT("A3"));

	// Both plans cost 5. The one with four actions is listed first and stays cheaper until its last node,
	// so that node is created first. The two last nodes need different facts, so neither replaces the other
	// and only the tie-break can choose the shorter plan.
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = B4, .PreconditionsTrue = { Z }, .EffectsTrue = { Goal }, .Cost = 1.f },
		{ .DebugName = B3, .PreconditionsTrue = { Y }, .EffectsTrue = { Z }, .Cost = 1.f },
		{ .DebugName = B2, .PreconditionsTrue = { X }, .EffectsTrue = { Y }, .Cost = 1.f },
		{ .DebugName = B1, .PreconditionsTrue = { HoldsNow }, .EffectsTrue = { X }, .Cost = 2.f },
		{ .DebugName = A3, .PreconditionsTrue = { W }, .EffectsTrue = { Goal }, .Cost = 3.f },
		{ .DebugName = A2, .PreconditionsTrue = { V }, .EffectsTrue = { W }, .Cost = 1.f },
		{ .DebugName = A1, .EffectsTrue = { V }, .Cost = 1.f },
	};
	const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ HoldsNow }), FEcoPlanGoal{ { Goal } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("Of two plans costing 5, the one with three actions wins"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("A1, A2, A3")));
	TestEqual(TEXT("It costs 5"), Result.TotalCost, 5.f);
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

	// These actions cost less than 1 per effect.
	// An estimate that only counted facts would be too high and would choose EatAndDrink, at 0.5.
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

	// Twenty expensive dead ends give the root 21 children, more than the node array reserved.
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

	// Going to one place means leaving the other, so the rabbit must return to the burrow before it rests.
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_FalseFactsAreNotEstimatedTooHigh, EcoPlannerTests::FTestBase, "EcoSim.Planner.Search.FalseFactsAreNotEstimatedTooHigh", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_FalseFactsAreNotEstimatedTooHigh::RunTest(const FString& Parameters)
{
	static const FName Nap(TEXT("Nap"));
	static const FName Hunt(TEXT("Hunt"));
	static const FName Scavenge(TEXT("Scavenge"));

	// In both cases the nap fixes two facts for a cost of 3, so Nap and Hunt cost 6 and scavenging costs 7.
	// If the estimate counted the nap twice, the hunt would seem to cost 9 and scavenging would win.
	{
		constexpr FEcoFactId Rested = 0;
		constexpr FEcoFactId Startled = 1;
		constexpr FEcoFactId Fed = 2;
		const TArray<FEcoPlanAction> Actions = {
			{ .DebugName = Nap, .EffectsTrue = { Rested }, .EffectsFalse = { Startled }, .Cost = 3.f },
			{ .DebugName = Hunt, .PreconditionsTrue = { Rested }, .PreconditionsFalse = { Startled }, .EffectsTrue = { Fed }, .Cost = 3.f },
			{ .DebugName = Scavenge, .EffectsTrue = { Fed }, .Cost = 7.f },
		};
		const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ Startled }), FEcoPlanGoal{ { Fed } }, Actions, FEcoPlanBudget() };
		const FEcoPlanResult Result = EcoPlanner::Plan(Request);
		TestEqual(TEXT("One action can make a fact true and another false, so the two are not added up"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Nap, Hunt")));
	}

	{
		constexpr FEcoFactId Fed = 5;
		constexpr FEcoFactId Tired = 6;
		constexpr FEcoFactId Startled = 7;
		const TArray<FEcoPlanAction> Actions = {
			{ .DebugName = Scavenge, .EffectsTrue = { Fed }, .Cost = 7.f },
			{ .DebugName = Hunt, .PreconditionsFalse = { Tired, Startled }, .EffectsTrue = { Fed }, .Cost = 3.f },
			{ .DebugName = Nap, .EffectsFalse = { Tired, Startled }, .Cost = 3.f },
		};
		const FEcoPlanRequest Request{ EcoPlannerTests::MakeState({ Tired, Startled }), FEcoPlanGoal{ { Fed } }, Actions, FEcoPlanBudget() };
		const FEcoPlanResult Result = EcoPlanner::Plan(Request);
		TestEqual(TEXT("One action can make two facts false, so each counts for half its cost"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("Nap, Hunt")));
	}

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

	// The warning is logged every time, so it is counted. The ensure fires once per session, so it is only silenced.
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

	// The warning is logged every time, so it is counted. The ensure fires once per session, so it is only silenced.
	AddExpectedMessagePlain(TEXT("negative budget (MaxNodes -1, MaxDepth -1) read as 0"), ELogVerbosity::Warning);
	const FEnsureScope BudgetGuard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("negative budget")) != nullptr; });
	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A negative budget is read as 0 instead of crashing, so nothing is expanded"), Result.Status, EEcoPlanSearchStatus::NodeLimit);
	TestEqual(TEXT("No node was expanded"), Result.NodesExpanded, 0);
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
	const FEcoPlanResult Result = EcoPlanner::Plan({ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), RiverLeftOut });
	TestEqual(TEXT("The cheaper river is left out, so the puddle is used"), EcoPlannerTests::PlanNames(Result, Actions), FString(TEXT("DrinkFromPuddle")));

	const TArray<bool> BothLeftOut = { true, true };
	const FEcoPlanResult NoneLeft = EcoPlanner::Plan({ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), BothLeftOut });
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

	// The warning is logged every time, so it is counted. The ensure fires once per session, so it is only silenced.
	AddExpectedMessagePlain(TEXT("1 left-out flags for 2 actions, so none is left out"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("3 left-out flags for 2 actions, so none is left out"), ELogVerbosity::Warning);
	const FEnsureScope FlagsGuard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("left-out flags")) != nullptr; });
	const FEcoPlanResult TooFew = EcoPlanner::Plan({ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), OneFlag });
	const FEcoPlanResult TooMany = EcoPlanner::Plan({ FEcoWorldState(), FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget(), ThreeFlags });

	TestEqual(TEXT("Fewer flags than actions are ignored, so the river is used"), EcoPlannerTests::PlanNames(TooFew, Actions), FString(TEXT("DrinkFromRiver")));
	TestEqual(TEXT("More flags than actions are ignored too"), EcoPlannerTests::PlanNames(TooMany, Actions), FString(TEXT("DrinkFromRiver")));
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

	// The warning is logged every time, so it is counted. The ensure fires once per session, so it is only silenced.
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

	// The warning is logged every time, so it is counted. The ensure fires once per session, so it is only silenced.
	AddExpectedMessagePlain(TEXT("action DrinkFromRiver costs 0 (from the request), so this search never uses it; a cost must be above 0"), ELogVerbosity::Warning);
	const FEnsureScope CostGuard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("a cost must be above 0")) != nullptr; });
	const FEcoPlanResult Free = EcoPlanner::Plan(Request);
	TestEqual(TEXT("The request's cost of 0 makes the river unusable, though its own cost is valid"), EcoPlannerTests::PlanNames(Free, Actions), FString(TEXT("DrinkFromPuddle")));

	AddExpectedMessagePlain(TEXT("action DrinkFromRiver costs -5 (from the request), so this search never uses it"), ELogVerbosity::Warning);
	const TArray<float> NegativeRiver = { -5.f, 3.f };
	Request.Costs = NegativeRiver;
	const FEcoPlanResult Negative = EcoPlanner::Plan(Request);
	TestEqual(TEXT("And so does a negative one"), EcoPlannerTests::PlanNames(Negative, Actions), FString(TEXT("DrinkFromPuddle")));

	// When the request just repeats the action's own invalid cost, the warning blames the action.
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

namespace
{
	/** The facts as a bit mask, built without the planner's helpers. */
	uint64 OracleMask(const TArray<FEcoFactId>& Facts)
	{
		uint64 Mask = 0;
		for (const FEcoFactId Fact : Facts)
		{
			Mask |= static_cast<uint64>(1) << Fact;
		}

		return Mask;
	}

	/** An action as bit masks, for the exhaustive search below. */
	struct FOracleAction
	{
		uint64 PreconditionsTrue = 0;
		uint64 PreconditionsFalse = 0;
		uint64 EffectsTrue = 0;
		uint64 EffectsFalse = 0;
		float Cost = 0.f;
	};

	/**
	 * The lowest cost of making every Goal fact true
	 * from State in at most StepsLeft actions, or -1 if it is not possible.
	 * It tries every sequence forwards, so it shares no logic with the planner and can be used to check it.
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

	/** The kind of costs the random actions get. */
	enum class EOracleCosts : uint8
	{
		WholeNumbers,
		Fractional,
	};

	/** The kind of facts the random actions use. */
	enum class EOracleFacts : uint8
	{
		PositiveOnly,
		WithFalseFacts,
	};

	/** Number of random domains that each randomized test plans. */
	constexpr int32 NumRandomDomains = 200;

	/** The most actions a plan can have in a random domain. */
	constexpr int32 RandomDomainMaxDepth = 4;

	/** Random actions with the facts that are true now and those the goal needs. */
	struct FRandomDomain
	{
		TArray<FEcoPlanAction> Actions;
		TArray<FEcoFactId> CurrentFacts;
		TArray<FEcoFactId> GoalFacts;
	};

	/**
	 * Makes a domain of 7 random actions over facts 0 to 5. The same seed always gives the same domain.
	 * Whole costs go from 1 to 4 and fractional ones from 0.1 to 4. With false facts,
	 * an action can also make facts false and need facts false, including ones it makes true or needs true.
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
	 * A budget that never stops the search early. Each of the 6 facts can be needed true,
	 * needed false or not needed, at depths 0 to 4, which gives at most 3^6 × 5 = 3645 states.
	 */
	FEcoPlanBudget MakeRandomDomainBudget()
	{
		return FEcoPlanBudget{ .MaxNodes = 5000, .MaxDepth = RandomDomainMaxDepth };
	}

	/**
	 * Plans every random domain and compares the result with ExhaustiveCheapestCost:
	 * both must agree on whether there is a plan and on its cost. The plan must also work when it is replayed forwards.
	 */
	void CheckAgainstExhaustiveSearch(FAutomationTestBase& Test, const EOracleCosts Costs, const EOracleFacts Facts)
	{
		// Adding the same costs in a different order can change the last bits.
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

			// Each action's preconditions must hold when it runs, and the goal must hold at the end.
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
	// Every plan must pass the check with the facts it was made from.
	// Then each fact is flipped in turn, and the check must agree with replaying the plan by hand.
	int32 NumPlans = 0;
	int32 NumBroken = 0;
	for (int32 Seed = 1; Seed <= NumRandomDomains; ++Seed)
	{
		const FRandomDomain Domain = MakeRandomDomain(Seed, EOracleCosts::Fractional, EOracleFacts::WithFalseFacts);
		const FEcoWorldState Current = EcoPlannerTests::MakeState(Domain.CurrentFacts);
		const FEcoPlanResult Plan = EcoPlanner::Plan({ Current, FEcoPlanGoal{ Domain.GoalFacts }, Domain.Actions, MakeRandomDomainBudget() });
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

			NumBroken += bWorks ? 0 : 1;

			const bool bCheckPasses = !EcoPlanner::FindUnmetFact(Facts, Domain.Actions, Plan.ActionIndices, EEcoFirstStep::NotStarted, FEcoWorldState()).IsSet();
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
	// Plans each domain with its own costs and with other ones.
	// Unless the node limit stops a search, costs must never change whether a plan exists.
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
	// Plans each domain with its own costs. Then gives the actions other costs,
	// and passes the original ones in the request.
	// Any difference means that the search read an action's own cost somewhere.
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
