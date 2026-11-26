// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoActionDef.h"
#include "EcoPlannerTests.h"
#include "EcoPlanSearch.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	// Fact ids used directly: the search needs no registry, and the registry has its own tests.
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;

	const FName NAME_Explore(TEXT("Explore"));
	const FName NAME_GoToWater(TEXT("GoToWater"));
	const FName NAME_Drink(TEXT("Drink"));
	const FName NAME_DrinkFromPuddle(TEXT("DrinkFromPuddle"));
	const FName NAME_Idle(TEXT("Idle"));
	const FName NAME_Start(TEXT("Start"));
	const FName NAME_Direct(TEXT("Direct"));
	const FName NAME_Long1(TEXT("Long1"));
	const FName NAME_Long2(TEXT("Long2"));
	const FName NAME_Long3(TEXT("Long3"));
	const FName NAME_Finish(TEXT("Finish"));

	/** Explore {} -> {KnowsWater} 5, GoToWater {KnowsWater} -> {AtWater} 2, Drink {AtWater} -> {Hydrated} 1. */
	TArray<FEcoActionDef> MakeRabbitActions()
	{
		return {
			{ NAME_Explore, {}, { KnowsWater }, 5.f },
			{ NAME_GoToWater, { KnowsWater }, { AtWater }, 2.f },
			{ NAME_Drink, { AtWater }, { Hydrated }, 1.f },
		};
	}

	/** A state where exactly these facts are true. */
	FEcoWorldState MakeState(const TArray<FEcoFactId>& TrueFacts)
	{
		FEcoWorldState State;
		for (const FEcoFactId Fact : TrueFacts)
		{
			State.Set(Fact, true);
		}
		return State;
	}

	/** A request for the goal Hydrated with the default budget. */
	FEcoPlanRequest MakeHydratedRequest(const FEcoWorldState& Current, const TArray<FEcoActionDef>& Actions)
	{
		return { Current, FEcoGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	}

	/** The plan as "GoToWater, Drink", for readable test messages. */
	FString Names(const FEcoPlanResult& Result, const TArray<FEcoActionDef>& Actions)
	{
		TArray<FString> PlanNames;
		for (const FEcoActionIndex Index : Result.ActionIndices)
		{
			PlanNames.Add(Actions.IsValidIndex(Index) ? Actions[Index].DebugName.ToString() : TEXT("<invalid index>"));
		}
		return FString::Join(PlanNames, TEXT(", "));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DrinkWhenWaterKnown, "EcoSim.Planner.Search.DrinkWhenWaterKnown", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DrinkWhenWaterKnown::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> Actions = MakeRabbitActions();

	const FEcoPlanResult Result = EcoPlanner::Plan(MakeHydratedRequest(MakeState({ KnowsWater }), Actions));

	TestTrue(TEXT("A plan is found"), Result.Status == EEcoPlanStatus::Found);
	TestEqual(TEXT("A rabbit that knows where water is goes there and drinks"), Names(Result, Actions), FString(TEXT("GoToWater, Drink")));
	TestEqual(TEXT("The plan costs 2 + 1"), Result.TotalCost, 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_ExploreThenDrinkWhenUnknown, "EcoSim.Planner.Search.ExploreThenDrinkWhenUnknown", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_ExploreThenDrinkWhenUnknown::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> Actions = MakeRabbitActions();

	const FEcoPlanResult Result = EcoPlanner::Plan(MakeHydratedRequest(FEcoWorldState(), Actions));

	TestTrue(TEXT("A plan is found"), Result.Status == EEcoPlanStatus::Found);
	TestEqual(TEXT("A rabbit that doesn't know where water is explores first"), Names(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("The plan costs 5 + 2 + 1"), Result.TotalCost, 8.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_CheaperPlanWins, "EcoSim.Planner.Search.CheaperPlanWins", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_CheaperPlanWins::RunTest(const FString& Parameters)
{
	TArray<FEcoActionDef> Actions = MakeRabbitActions();
	Actions.Add({ NAME_DrinkFromPuddle, { KnowsWater }, { Hydrated }, 2.f });

	const FEcoPlanResult Result = EcoPlanner::Plan(MakeHydratedRequest(MakeState({ KnowsWater }), Actions));

	TestEqual(TEXT("A puddle at cost 2 beats GoToWater, Drink at cost 3"), Names(Result, Actions), FString(TEXT("DrinkFromPuddle")));
	TestEqual(TEXT("The puddle's cost is returned"), Result.TotalCost, 2.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_CostlierShortcutLoses, "EcoSim.Planner.Search.CostlierShortcutLoses", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_CostlierShortcutLoses::RunTest(const FString& Parameters)
{
	TArray<FEcoActionDef> Actions = MakeRabbitActions();
	Actions.Add({ NAME_DrinkFromPuddle, { KnowsWater }, { Hydrated }, 4.f });

	const FEcoPlanResult Result = EcoPlanner::Plan(MakeHydratedRequest(MakeState({ KnowsWater }), Actions));

	TestEqual(TEXT("A one-action plan at cost 4 loses to a two-action plan at cost 3"), Names(Result, Actions), FString(TEXT("GoToWater, Drink")));
	TestEqual(TEXT("The cheaper plan's cost is returned"), Result.TotalCost, 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_MultipleGoalFacts, "EcoSim.Planner.Search.MultipleGoalFacts", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_MultipleGoalFacts::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> Actions = MakeRabbitActions();
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Hydrated, KnowsWater } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("One plan makes both goal facts true"), Names(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("Explore serves both facts and is paid once"), Result.TotalCost, 8.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_UnreachableGoal, "EcoSim.Planner.Search.UnreachableGoal", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_UnreachableGoal::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> OnlyExplore = { MakeRabbitActions()[0] };

	const FEcoPlanResult Result = EcoPlanner::Plan(MakeHydratedRequest(FEcoWorldState(), OnlyExplore));

	TestTrue(TEXT("No action makes Hydrated true, so there is no plan"), Result.Status == EEcoPlanStatus::NoPlan);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_GoalAlreadySatisfied, "EcoSim.Planner.Search.GoalAlreadySatisfied", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_GoalAlreadySatisfied::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> Actions = MakeRabbitActions();

	const FEcoPlanResult Result = EcoPlanner::Plan(MakeHydratedRequest(MakeState({ Hydrated }), Actions));

	TestTrue(TEXT("A goal that already holds is found"), Result.Status == EEcoPlanStatus::Found);
	TestTrue(TEXT("Its plan is empty"), Result.ActionIndices.IsEmpty());
	TestEqual(TEXT("An empty plan costs nothing"), Result.TotalCost, 0.f);
	TestEqual(TEXT("No node is expanded"), Result.NodesExpanded, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DoesNotRepeatSatisfiedEffect, "EcoSim.Planner.Search.DoesNotRepeatSatisfiedEffect", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DoesNotRepeatSatisfiedEffect::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> Actions = MakeRabbitActions();

	const FEcoPlanResult Result = EcoPlanner::Plan(MakeHydratedRequest(MakeState({ AtWater }), Actions));

	TestEqual(TEXT("A rabbit already at water only drinks, though it doesn't know where water is"), Names(Result, Actions), FString(TEXT("Drink")));
	TestTrue(TEXT("The search stays small"), Result.NodesExpanded < 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_IgnoresActionsWithoutEffects, "EcoSim.Planner.Search.IgnoresActionsWithoutEffects", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_IgnoresActionsWithoutEffects::RunTest(const FString& Parameters)
{
	TArray<FEcoActionDef> Actions = MakeRabbitActions();
	Actions.Add({ NAME_Idle, {}, {}, 0.1f });

	const FEcoPlanResult Result = EcoPlanner::Plan(MakeHydratedRequest(MakeState({ KnowsWater }), Actions));

	TestEqual(TEXT("A cheap action that changes nothing never enters the plan"), Names(Result, Actions), FString(TEXT("GoToWater, Drink")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_InvalidGoalFactsReadAsSatisfied, "EcoSim.Planner.Search.InvalidGoalFactsReadAsSatisfied", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_InvalidGoalFactsReadAsSatisfied::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> Actions = MakeRabbitActions();
	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { INDEX_NONE } }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A goal made only of invalid ids reads as already satisfied"), Result.Status == EEcoPlanStatus::Found);
	TestTrue(TEXT("Its plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DepthBudgetExhausted, "EcoSim.Planner.Search.DepthBudgetExhausted", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DepthBudgetExhausted::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> Actions = MakeRabbitActions();
	FEcoPlanRequest Request = MakeHydratedRequest(FEcoWorldState(), Actions);
	Request.Budget.MaxDepth = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A three-action plan with MaxDepth 2 exhausts the budget"), Result.Status == EEcoPlanStatus::BudgetExhausted);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DepthBudgetExactlyEnough, "EcoSim.Planner.Search.DepthBudgetExactlyEnough", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DepthBudgetExactlyEnough::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> Actions = MakeRabbitActions();
	FEcoPlanRequest Request = MakeHydratedRequest(FEcoWorldState(), Actions);
	Request.Budget.MaxDepth = 3;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A three-action plan fits MaxDepth 3"), Names(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NodeBudgetExhausted, "EcoSim.Planner.Search.NodeBudgetExhausted", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NodeBudgetExhausted::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> Actions = MakeRabbitActions();
	FEcoPlanRequest Request = MakeHydratedRequest(FEcoWorldState(), Actions);
	Request.Budget.MaxNodes = 2;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestTrue(TEXT("A plan that needs three expansions with MaxNodes 2 exhausts the budget"), Result.Status == EEcoPlanStatus::BudgetExhausted);
	TestTrue(TEXT("The plan is empty"), Result.ActionIndices.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_NodeBudgetExactlyEnough, "EcoSim.Planner.Search.NodeBudgetExactlyEnough", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_NodeBudgetExactlyEnough::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> Actions = MakeRabbitActions();
	FEcoPlanRequest Request = MakeHydratedRequest(FEcoWorldState(), Actions);
	Request.Budget.MaxNodes = 3;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("A plan that needs three expansions fits MaxNodes 3"), Names(Result, Actions), FString(TEXT("Explore, GoToWater, Drink")));
	TestEqual(TEXT("All three expansions are used"), Result.NodesExpanded, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanSearchTest_DeadEndAtMaxDepthIsNoPlan, "EcoSim.Planner.Search.DeadEndAtMaxDepthIsNoPlan", EcoPlannerTests::TestFlags)

bool FEcoPlanSearchTest_DeadEndAtMaxDepthIsNoPlan::RunTest(const FString& Parameters)
{
	const TArray<FEcoActionDef> RabbitActions = MakeRabbitActions();
	const TArray<FEcoActionDef> WithoutExplore = { RabbitActions[1], RabbitActions[2] };
	FEcoPlanRequest Request = MakeHydratedRequest(FEcoWorldState(), WithoutExplore);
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

	// Two ways from Z to Y: Direct (1 action, cost 10) or Long1..3 (3 actions, cost 3).
	const TArray<FEcoActionDef> Actions = {
		{ NAME_Start, {}, { Z }, 1.f },
		{ NAME_Direct, { Z }, { Y }, 10.f },
		{ NAME_Long1, { Z }, { W2 }, 1.f },
		{ NAME_Long2, { W2 }, { W1 }, 1.f },
		{ NAME_Long3, { W1 }, { Y }, 1.f },
		{ NAME_Finish, { Y }, { Goal }, 1.f },
	};
	FEcoPlanRequest Request{ FEcoWorldState(), FEcoGoal{ { Goal } }, Actions, FEcoPlanBudget() };
	Request.Budget.MaxDepth = 4;

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);

	TestEqual(TEXT("The 5-action cheapest plan is too deep, so the 3-action plan that fits is returned"), Names(Result, Actions), FString(TEXT("Start, Direct, Finish")));
	return true;
}

#endif
