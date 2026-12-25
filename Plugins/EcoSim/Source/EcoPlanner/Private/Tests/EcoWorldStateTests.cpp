// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoFactRegistry.h"
#include "EcoPlannerTests.h"
#include "EcoWorldState.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWorldStateTest_DefaultsToFalse, EcoPlannerTests::FTestBase, "EcoSim.Planner.WorldState.DefaultsToFalse", EcoPlannerTests::TestFlags)

bool FEcoWorldStateTest_DefaultsToFalse::RunTest(const FString& Parameters)
{
	const FEcoWorldState State;

	TestFalse(TEXT("A fresh state has every fact false"), State.Get(0));
	TestFalse(TEXT("The last fact is false too"), State.Get(FEcoFactRegistry::MaxFacts - 1));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWorldStateTest_SetThenGet, EcoPlannerTests::FTestBase, "EcoSim.Planner.WorldState.SetThenGet", EcoPlannerTests::TestFlags)

bool FEcoWorldStateTest_SetThenGet::RunTest(const FString& Parameters)
{
	FEcoWorldState State;
	State.Set(33, true);

	TestTrue(TEXT("A fact set to true reads true"), State.Get(33));
	TestFalse(TEXT("Its neighbour stays false"), State.Get(32));
	TestFalse(TEXT("So does the fact 32 places before, which a 32-bit mask would confuse with it"), State.Get(1));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWorldStateTest_ClearFact, EcoPlannerTests::FTestBase, "EcoSim.Planner.WorldState.ClearFact", EcoPlannerTests::TestFlags)

bool FEcoWorldStateTest_ClearFact::RunTest(const FString& Parameters)
{
	FEcoWorldState State;
	State.Set(3, true);
	State.Set(3, false);

	TestFalse(TEXT("A fact set back to false reads false"), State.Get(3));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWorldStateTest_IgnoresInvalidIds, EcoPlannerTests::FTestBase, "EcoSim.Planner.WorldState.IgnoresInvalidIds", EcoPlannerTests::TestFlags)

bool FEcoWorldStateTest_IgnoresInvalidIds::RunTest(const FString& Parameters)
{
	FEcoWorldState State;
	State.Set(INDEX_NONE, true);
	State.Set(FEcoFactRegistry::MaxFacts, true);

	TestTrue(TEXT("Setting invalid ids leaves the state unchanged"), State == FEcoWorldState());
	TestFalse(TEXT("Get with INDEX_NONE reads false"), State.Get(INDEX_NONE));
	TestFalse(TEXT("Get past MaxFacts reads false"), State.Get(FEcoFactRegistry::MaxFacts));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWorldStateTest_EqualityAndHash, EcoPlannerTests::FTestBase, "EcoSim.Planner.WorldState.EqualityAndHash", EcoPlannerTests::TestFlags)

bool FEcoWorldStateTest_EqualityAndHash::RunTest(const FString& Parameters)
{
	FEcoWorldState First;
	FEcoWorldState Second;
	First.Set(1, true);
	First.Set(5, true);
	Second.Set(5, true);
	Second.Set(1, true);

	TestTrue(TEXT("States with the same facts are equal, whatever the order they were set in"), First == Second);
	TestEqual(TEXT("Equal states hash equal"), GetTypeHash(First), GetTypeHash(Second));

	Second.Set(7, true);
	TestFalse(TEXT("States differ after one more fact"), First == Second);
	return true;
}

#endif
