// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoNeedState.h"
#include "EcoSimTests.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedStateTest_GrowsAtItsRate, EcoSimTests::FTestBase, "EcoSim.Needs.State.GrowsAtItsRate", EcoSimTests::TestFlags)

bool FEcoNeedStateTest_GrowsAtItsRate::RunTest(const FString& Parameters)
{
	const FEcoNeedState Thirst(0.2f, 0.01f, 100.0);

	TestNearlyEqual(TEXT("At the time it was set, the need has its starting value"), Thirst.GetValue(100.0), 0.2f);
	TestNearlyEqual(TEXT("Ten seconds later it has grown by 10 × 0.01"), Thirst.GetValue(110.0), 0.3f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedStateTest_StaysInRange, EcoSimTests::FTestBase, "EcoSim.Needs.State.StaysInRange", EcoSimTests::TestFlags)

bool FEcoNeedStateTest_StaysInRange::RunTest(const FString& Parameters)
{
	const FEcoNeedState Hunger(0.5f, 0.1f, 0.0);
	const FEcoNeedState Fatigue(0.5f, -0.1f, 0.0);
	const FEcoNeedState TooHigh(1.5f, 0.f, 0.0);

	TestNearlyEqual(TEXT("A growing need stops at 1"), Hunger.GetValue(60.0), 1.f);
	TestNearlyEqual(TEXT("A falling need stops at 0"), Fatigue.GetValue(60.0), 0.f);
	TestNearlyEqual(TEXT("A starting value above 1 is clamped"), TooHigh.GetValue(0.0), 1.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedStateTest_ReduceStartsFromValueNow, EcoSimTests::FTestBase, "EcoSim.Needs.State.ReduceStartsFromValueNow", EcoSimTests::TestFlags)

bool FEcoNeedStateTest_ReduceStartsFromValueNow::RunTest(const FString& Parameters)
{
	FEcoNeedState Thirst(0.f, 0.1f, 0.0);

	Thirst.Reduce(0.3f, 5.0);

	TestNearlyEqual(TEXT("Drinking at 5 s takes 0.3 off the 0.5 reached by then"), Thirst.GetValue(5.0), 0.2f);
	TestNearlyEqual(TEXT("The need keeps growing at its rate afterwards"), Thirst.GetValue(7.0), 0.4f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedStateTest_ReduceStopsAtZero, EcoSimTests::FTestBase, "EcoSim.Needs.State.ReduceStopsAtZero", EcoSimTests::TestFlags)

bool FEcoNeedStateTest_ReduceStopsAtZero::RunTest(const FString& Parameters)
{
	FEcoNeedState Hunger(0.25f, 0.05f, 10.0);

	Hunger.Reduce(1.f, 12.0);

	TestNearlyEqual(TEXT("Eating more than the deficit leaves the need satisfied, not below 0"), Hunger.GetValue(12.0), 0.f);
	TestNearlyEqual(TEXT("It grows again from 0"), Hunger.GetValue(14.0), 0.1f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedStateTest_NegativeReduceStaysInRange, EcoSimTests::FTestBase, "EcoSim.Needs.State.NegativeReduceStaysInRange", EcoSimTests::TestFlags)

bool FEcoNeedStateTest_NegativeReduceStaysInRange::RunTest(const FString& Parameters)
{
	FEcoNeedState Fear(0.9f, -0.1f, 0.0);

	// A scare raises the need by 0.6; stored unclamped, 1.5 would read 1 for five seconds before falling.
	Fear.Reduce(-0.6f, 0.0);

	TestNearlyEqual(TEXT("A negative amount raises the need, up to 1"), Fear.GetValue(0.0), 1.f);
	TestNearlyEqual(TEXT("Recovery starts from 1 at once"), Fear.GetValue(1.0), 0.9f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedStateTest_SetRateKeepsValue, EcoSimTests::FTestBase, "EcoSim.Needs.State.SetRateKeepsValue", EcoSimTests::TestFlags)

bool FEcoNeedStateTest_SetRateKeepsValue::RunTest(const FString& Parameters)
{
	FEcoNeedState Fatigue(0.f, 0.1f, 0.0);

	Fatigue.SetRate(0.5f, 2.0);

	TestNearlyEqual(TEXT("Changing the rate does not change the value at that moment"), Fatigue.GetValue(2.0), 0.2f);
	TestNearlyEqual(TEXT("The new rate applies from then on"), Fatigue.GetValue(3.0), 0.7f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedStateTest_SetRateStartsFromClampedValue, EcoSimTests::FTestBase, "EcoSim.Needs.State.SetRateStartsFromClampedValue", EcoSimTests::TestFlags)

bool FEcoNeedStateTest_SetRateStartsFromClampedValue::RunTest(const FString& Parameters)
{
	FEcoNeedState Fatigue(0.9f, 0.1f, 0.0);

	// By 5 s the unclamped value would be 1.4; resting must start from 1, not from 1.4.
	Fatigue.SetRate(-0.1f, 5.0);

	TestNearlyEqual(TEXT("One second of resting after reaching 1 gives 0.9"), Fatigue.GetValue(6.0), 0.9f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedStateTest_SecondsUntilThreshold, EcoSimTests::FTestBase, "EcoSim.Needs.State.SecondsUntilThreshold", EcoSimTests::TestFlags)

bool FEcoNeedStateTest_SecondsUntilThreshold::RunTest(const FString& Parameters)
{
	const FEcoNeedState Thirst(0.2f, 0.1f, 0.0);
	const FEcoNeedState Steady(0.4f, 0.f, 0.0);
	const FEcoNeedState Resting(0.6f, -0.2f, 0.0);

	const TOptional<double> UntilCritical = Thirst.GetSecondsUntil(0.8f, 1.0);
	if (TestTrue(TEXT("A growing need reaches a higher threshold"), UntilCritical.IsSet()))
	{
		TestNearlyEqual(TEXT("From 0.3 at 1 s, 0.8 is 5 s away"), UntilCritical.GetValue(), 5.0);
	}

	const TOptional<double> UntilRested = Resting.GetSecondsUntil(0.2f, 0.0);
	if (TestTrue(TEXT("A falling need reaches a lower threshold"), UntilRested.IsSet()))
	{
		TestNearlyEqual(TEXT("From 0.6 at -0.2 per second, 0.2 is 2 s away"), UntilRested.GetValue(), 2.0);
	}

	const TOptional<double> AlreadyThere = Thirst.GetSecondsUntil(0.3f, 1.0);
	if (TestTrue(TEXT("A need at the threshold has reached it"), AlreadyThere.IsSet()))
	{
		TestNearlyEqual(TEXT("It is 0 s away"), AlreadyThere.GetValue(), 0.0);
	}

	TestFalse(TEXT("A need with no rate never reaches another value"), Steady.GetSecondsUntil(0.8f, 0.0).IsSet());
	TestFalse(TEXT("A growing need never reaches a threshold below it"), Thirst.GetSecondsUntil(0.1f, 1.0).IsSet());
	TestFalse(TEXT("A threshold above 1 is never reached, since the need stops at 1"), Thirst.GetSecondsUntil(1.2f, 1.0).IsSet());
	return true;
}

#endif
