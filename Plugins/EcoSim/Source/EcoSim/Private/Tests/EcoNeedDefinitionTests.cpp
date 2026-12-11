// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Curves/RichCurve.h"
#include "EcoNeedDefinition.h"
#include "EcoNeedState.h"
#include "EcoSimTests.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedDefinitionTest_RateComesFromSecondsToDesperate, EcoSimTests::FTestBase, "EcoSim.Needs.Definition.RateComesFromSecondsToDesperate", EcoSimTests::TestFlags)

bool FEcoNeedDefinitionTest_RateComesFromSecondsToDesperate::RunTest(const FString& Parameters)
{
	FEcoNeedDefinition Thirst;
	Thirst.SecondsToDesperate = 120.f;
	Thirst.StartingValue = 0.25f;

	const FEcoNeedState State = Thirst.MakeState(50.0);

	TestNearlyEqual(TEXT("A new creature starts at the starting value"), State.GetValue(50.0), 0.25f);
	TestNearlyEqual(TEXT("After 60 of the 120 seconds, half the range has been added"), State.GetValue(50.0 + 60.0), 0.75f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedDefinitionTest_ZeroSecondsUsesMinimum, EcoSimTests::FTestBase, "EcoSim.Needs.Definition.ZeroSecondsUsesMinimum", EcoSimTests::TestFlags)

bool FEcoNeedDefinitionTest_ZeroSecondsUsesMinimum::RunTest(const FString& Parameters)
{
	FEcoNeedDefinition Panic;
	Panic.SecondsToDesperate = 0.f;

	const FEcoNeedState State = Panic.MakeState(0.0);
	const float SecondsAtMinimum = FEcoNeedDefinition::MinSecondsToDesperate;

	TestNearlyEqual(TEXT("Zero seconds does not divide by zero: the need starts at its starting value"), State.GetValue(0.0), 0.f);
	TestNearlyEqual(TEXT("Halfway through the minimum time the need is at 0.5"), State.GetValue(SecondsAtMinimum / 2.0), 0.5f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedDefinitionTest_DefaultUrgencyIsLinear, EcoSimTests::FTestBase, "EcoSim.Needs.Definition.DefaultUrgencyIsLinear", EcoSimTests::TestFlags)

bool FEcoNeedDefinitionTest_DefaultUrgencyIsLinear::RunTest(const FString& Parameters)
{
	const FEcoNeedDefinition Hunger;

	TestNearlyEqual(TEXT("A satisfied need has no urgency"), Hunger.GetUrgency(0.f), 0.f);
	TestNearlyEqual(TEXT("Until designers change the curve, urgency equals the need"), Hunger.GetUrgency(0.3f), 0.3f);
	TestNearlyEqual(TEXT("A desperate need has full urgency"), Hunger.GetUrgency(1.f), 1.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedDefinitionTest_UrgencyFollowsCurve, EcoSimTests::FTestBase, "EcoSim.Needs.Definition.UrgencyFollowsCurve", EcoSimTests::TestFlags)

bool FEcoNeedDefinitionTest_UrgencyFollowsCurve::RunTest(const FString& Parameters)
{
	FEcoNeedDefinition Fatigue;
	FRichCurve* const Curve = Fatigue.UrgencyCurve.GetRichCurve();
	Curve->Reset();
	Curve->AddKey(0.f, 0.f);
	Curve->AddKey(0.5f, 0.1f);
	Curve->AddKey(1.f, 1.f);

	TestNearlyEqual(TEXT("Below the bend, urgency stays low"), Fatigue.GetUrgency(0.25f), 0.05f);
	TestNearlyEqual(TEXT("Above the bend, urgency climbs fast"), Fatigue.GetUrgency(0.75f), 0.55f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNeedDefinitionTest_UrgencyStaysInRange, EcoSimTests::FTestBase, "EcoSim.Needs.Definition.UrgencyStaysInRange", EcoSimTests::TestFlags)

bool FEcoNeedDefinitionTest_UrgencyStaysInRange::RunTest(const FString& Parameters)
{
	FEcoNeedDefinition Thirst;
	FRichCurve* const Curve = Thirst.UrgencyCurve.GetRichCurve();
	Curve->Reset();
	Curve->AddKey(0.f, -0.5f);
	Curve->AddKey(1.f, 1.5f);

	TestNearlyEqual(TEXT("A curve drawn below 0 gives urgency 0"), Thirst.GetUrgency(0.f), 0.f);
	TestNearlyEqual(TEXT("A curve drawn above 1 gives urgency 1"), Thirst.GetUrgency(1.f), 1.f);
	return true;
}

#endif
