// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanCheck.h"
#include "EcoPlannerTests.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** "none" when the steps still work, otherwise who needs which fact and its value, for readable test messages. */
	FString DescribeUnmetFact(const TOptional<FEcoUnmetFact>& Unmet)
	{
		return Unmet.IsSet()
			? FString::Printf(TEXT("action %d needs fact %d %s"), Unmet->Action, Unmet->Fact, Unmet->bNeededValue ? TEXT("true") : TEXT("false"))
			: FString(TEXT("none"));
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckTest_NamesTheFirstUnmetFact, EcoPlannerTests::FTestBase, "EcoSim.Planner.Check.NamesTheFirstUnmetFact", EcoPlannerTests::TestFlags)

bool FEcoPlanCheckTest_NamesTheFirstUnmetFact::RunTest(const FString& Parameters)
{
	const FEcoFactId Awake = 0, HasSeed = 1, Fed = 2;
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = "GatherSeed", .PreconditionsTrue = { Awake }, .EffectsTrue = { HasSeed } },
		{ .DebugName = "EatSeed", .PreconditionsTrue = { HasSeed, Awake }, .EffectsTrue = { Fed }, .EffectsFalse = { HasSeed } } };
	const TArray<FEcoActionIndex> Both = { 0, 1 };
	const auto Check = [&Actions](const TArray<FEcoFactId>& TrueFacts, const TArray<FEcoActionIndex>& StepsLeft)
	{
		return DescribeUnmetFact(EcoPlanner::FindUnmetFact(EcoPlannerTests::MakeState(TrueFacts), Actions, StepsLeft, EEcoFirstStep::NotStarted, FEcoWorldState()));
	};

	TestEqual(TEXT("Each step finds what it needs, the seed from the step before"), Check({ Awake }, Both), TEXT("none"));
	TestEqual(TEXT("Asleep: the first step cannot start"), Check({}, Both), TEXT("action 0 needs fact 0 true"));
	TestEqual(TEXT("The seed is gone with only the eating left"), Check({ Awake }, { 1 }), TEXT("action 1 needs fact 1 true"));
	TestEqual(TEXT("With no steps left, nothing is in the way"), Check({}, {}), TEXT("none"));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckTest_AnUnknownFactIsFalse, EcoPlannerTests::FTestBase, "EcoSim.Planner.Check.AnUnknownFactIsFalse", EcoPlannerTests::TestFlags)

bool FEcoPlanCheckTest_AnUnknownFactIsFalse::RunTest(const FString& Parameters)
{
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = "NeedsItTrue", .PreconditionsTrue = { INDEX_NONE } },
		{ .DebugName = "NeedsItFalse", .PreconditionsFalse = { INDEX_NONE } } };
	const auto Check = [&Actions](const FEcoActionIndex Step)
	{
		return DescribeUnmetFact(EcoPlanner::FindUnmetFact(FEcoWorldState(), Actions, TArray<FEcoActionIndex>{ Step }, EEcoFirstStep::NotStarted, FEcoWorldState()));
	};

	TestEqual(TEXT("A step that needs it true cannot be done"), Check(0), TEXT("action 0 needs fact -1 true"));
	TestEqual(TEXT("One that needs it false can"), Check(1), TEXT("none"));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckTest_FactsNeededFalse, EcoPlannerTests::FTestBase, "EcoSim.Planner.Check.FactsNeededFalse", EcoPlannerTests::TestFlags)

bool FEcoPlanCheckTest_FactsNeededFalse::RunTest(const FString& Parameters)
{
	const FEcoFactId CarriesTwig = 0, NestBuilt = 1, Rested = 2;
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = "DropTwig", .EffectsFalse = { CarriesTwig } },
		{ .DebugName = "Sleep", .PreconditionsFalse = { CarriesTwig }, .EffectsTrue = { Rested } },
		{ .DebugName = "TakeTwig", .EffectsTrue = { CarriesTwig, NestBuilt }, .EffectsFalse = { NestBuilt } },
		{ .DebugName = "Hide", .PreconditionsTrue = { NestBuilt } } };
	const auto Check = [&Actions](const TArray<FEcoActionIndex>& StepsLeft)
	{
		return DescribeUnmetFact(EcoPlanner::FindUnmetFact(EcoPlannerTests::MakeState({ 0 }), Actions, StepsLeft, EEcoFirstStep::NotStarted, FEcoWorldState()));
	};

	TestEqual(TEXT("Carrying a twig, it cannot sleep"), Check({ 1 }), TEXT("action 1 needs fact 0 false"));
	TestEqual(TEXT("Unless a step drops it first"), Check({ 0, 1 }), TEXT("none"));
	TestEqual(TEXT("A step in between can take one again"), Check({ 0, 2, 1 }), TEXT("action 1 needs fact 0 false"));
	TestEqual(TEXT("A fact an action makes both false and true ends up true"), Check({ 2, 3 }), TEXT("none"));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckTest_AStartedStepIsNotAskedAgain, EcoPlannerTests::FTestBase, "EcoSim.Planner.Check.AStartedStepIsNotAskedAgain", EcoPlannerTests::TestFlags)

bool FEcoPlanCheckTest_AStartedStepIsNotAskedAgain::RunTest(const FString& Parameters)
{
	const FEcoFactId Calm = 0, AtFood = 1, Fed = 2;
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = "GoToFood", .PreconditionsTrue = { Calm }, .EffectsTrue = { AtFood } },
		{ .DebugName = "Eat", .PreconditionsTrue = { AtFood }, .EffectsTrue = { Fed } },
		{ .DebugName = "EatCalmly", .PreconditionsTrue = { AtFood, Calm }, .EffectsTrue = { Fed } } };
	const auto Check = [&Actions](const EEcoFirstStep FirstStep, const TArray<FEcoActionIndex>& StepsLeft)
	{
		return DescribeUnmetFact(EcoPlanner::FindUnmetFact(FEcoWorldState(), Actions, StepsLeft, FirstStep, FEcoWorldState()));
	};

	TestEqual(TEXT("No longer calm, the walk cannot start"), Check(EEcoFirstStep::NotStarted, { 0, 1 }), TEXT("action 0 needs fact 0 true"));
	TestEqual(TEXT("Under way it goes on, and its effect counts for the next step"), Check(EEcoFirstStep::Started, { 0, 1 }), TEXT("none"));
	TestEqual(TEXT("Only the first step can be under way"), Check(EEcoFirstStep::Started, { 0, 2 }), TEXT("action 2 needs fact 0 true"));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckTest_FactsNotCheckedAreNeverReported, EcoPlannerTests::FTestBase, "EcoSim.Planner.Check.FactsNotCheckedAreNeverReported", EcoPlannerTests::TestFlags)

bool FEcoPlanCheckTest_FactsNotCheckedAreNeverReported::RunTest(const FString& Parameters)
{
	const FEcoFactId AtWater = 0, AtNest = 1, Rested = 2, Hydrated = 3;
	const TArray<FEcoPlanAction> Actions = {
		{ .DebugName = "Drink", .PreconditionsTrue = { AtWater, Rested }, .PreconditionsFalse = { AtNest }, .EffectsTrue = { Hydrated } } };
	const FEcoWorldState Places = EcoPlannerTests::MakeState({ AtWater, AtNest });
	const auto Check = [&Actions, &Places](const TArray<FEcoFactId>& TrueFacts)
	{
		return DescribeUnmetFact(EcoPlanner::FindUnmetFact(EcoPlannerTests::MakeState(TrueFacts), Actions, TArray<FEcoActionIndex>{ 0 }, EEcoFirstStep::NotStarted, Places));
	};

	TestEqual(TEXT("Neither place has the value the step needs, and neither is reported"), Check({ AtNest, Rested }), TEXT("none"));
	TestEqual(TEXT("Any other fact still is"), Check({ AtNest }), TEXT("action 0 needs fact 2 true"));
	return true;
}

#endif
