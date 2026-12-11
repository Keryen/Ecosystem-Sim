// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Curves/RichCurve.h"
#include "EcoAgentState.h"
#include "EcoGoalDefinition.h"
#include "EcoNeedDefinition.h"
#include "EcoSimTests.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GoalDefinitionTest_Thirst, "Need.Test.GoalDefinition.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GoalDefinitionTest_Hunger, "Need.Test.GoalDefinition.Hunger");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalDefinitionTest_UrgencyFollowsDrivingNeed, EcoSimTests::FTestBase, "EcoSim.Goals.Definition.UrgencyFollowsDrivingNeed", EcoSimTests::TestFlags)

bool FEcoGoalDefinitionTest_UrgencyFollowsDrivingNeed::RunTest(const FString& Parameters)
{
	TArray<FEcoNeedDefinition> Needs;
	Needs.AddDefaulted();
	Needs[0].Tag = TAG_GoalDefinitionTest_Thirst.GetTag();
	Needs[0].SecondsToDesperate = 100.f;
	Needs[0].StartingValue = 0.2f;

	FEcoAgentState Rabbit;
	Rabbit.Needs.Add({ Needs[0].Tag, Needs[0].MakeState(0.0) });

	FEcoGoalDefinition Drink;
	Drink.Need = TAG_GoalDefinitionTest_Thirst.GetTag();

	TestNearlyEqual(TEXT("With the default straight curve, urgency equals the need: 0.2 + 30 s at 0.01 per second"), Drink.GetUrgency(Rabbit, Needs, 30.0), 0.5f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalDefinitionTest_UrgencyUsesNeedCurve, EcoSimTests::FTestBase, "EcoSim.Goals.Definition.UrgencyUsesNeedCurve", EcoSimTests::TestFlags)

bool FEcoGoalDefinitionTest_UrgencyUsesNeedCurve::RunTest(const FString& Parameters)
{
	TArray<FEcoNeedDefinition> Needs;
	Needs.AddDefaulted();
	Needs[0].Tag = TAG_GoalDefinitionTest_Hunger.GetTag();
	Needs[0].StartingValue = 0.75f;
	FRichCurve* const Curve = Needs[0].UrgencyCurve.GetRichCurve();
	Curve->Reset();
	Curve->AddKey(0.f, 0.f);
	Curve->AddKey(0.5f, 0.1f);
	Curve->AddKey(1.f, 1.f);

	FEcoAgentState Fox;
	Fox.Needs.Add({ Needs[0].Tag, Needs[0].MakeState(0.0) });

	FEcoGoalDefinition Hunt;
	Hunt.Need = TAG_GoalDefinitionTest_Hunger.GetTag();

	TestNearlyEqual(TEXT("A need of 0.75 on a curve bent at (0.5, 0.1) gives urgency 0.55, not 0.75"), Hunt.GetUrgency(Fox, Needs, 0.0), 0.55f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalDefinitionTest_GoalWithoutNeedHasFullUrgency, EcoSimTests::FTestBase, "EcoSim.Goals.Definition.GoalWithoutNeedHasFullUrgency", EcoSimTests::TestFlags)

bool FEcoGoalDefinitionTest_GoalWithoutNeedHasFullUrgency::RunTest(const FString& Parameters)
{
	const FEcoAgentState Rabbit;
	const FEcoGoalDefinition Explore;

	TestNearlyEqual(TEXT("A goal with no driving need has urgency 1, so its score is its weight"), Explore.GetUrgency(Rabbit, {}, 0.0), 1.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalDefinitionTest_MissingNeedGivesNoUrgency, EcoSimTests::FTestBase, "EcoSim.Goals.Definition.MissingNeedGivesNoUrgency", EcoSimTests::TestFlags)

bool FEcoGoalDefinitionTest_MissingNeedGivesNoUrgency::RunTest(const FString& Parameters)
{
	TArray<FEcoNeedDefinition> Needs;
	Needs.AddDefaulted();
	Needs[0].Tag = TAG_GoalDefinitionTest_Thirst.GetTag();

	FEcoAgentState Rabbit;
	Rabbit.Needs.Add({ Needs[0].Tag, Needs[0].MakeState(0.0) });

	FEcoGoalDefinition Hunt;
	Hunt.Need = TAG_GoalDefinitionTest_Hunger.GetTag();

	TestNearlyEqual(TEXT("A goal driven by a need the creature does not have is never urgent"), Hunt.GetUrgency(Rabbit, Needs, 0.0), 0.f);
	return true;
}

#endif
