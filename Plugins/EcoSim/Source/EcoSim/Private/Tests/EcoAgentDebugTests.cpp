// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Curves/RichCurve.h"
#include "EcoAgentDebug.h"
#include "EcoAgentState.h"
#include "EcoGoalSelection.h"
#include "EcoSimTests.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Thirst, "Need.Test.AgentDebug.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Drink, "Goal.Test.AgentDebug.Drink");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Explore, "Goal.Test.AgentDebug.Explore");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesNeedsByName, "EcoSim.Agents.Debug.DescribesNeedsByName", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesNeedsByName::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit;
	Rabbit.Definitions.Needs.AddDefaulted();
	Rabbit.Definitions.Needs[0].Tag = TAG_AgentDebugTest_Thirst.GetTag();
	Rabbit.Definitions.Needs[0].StartingValue = 0.3f;
	FRichCurve* const Curve = Rabbit.Definitions.Needs[0].UrgencyCurve.GetRichCurve();
	Curve->Reset();
	Curve->AddKey(0.f, 0.f);
	Curve->AddKey(1.f, 0.5f);
	Rabbit.Needs.Add({ Rabbit.Definitions.Needs[0].Tag, Rabbit.Definitions.Needs[0].MakeState(0.0) });

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 0.0);

	if (!TestEqual(TEXT("One line per need"), Info.Needs.Num(), 1))
	{
		return true;
	}

	TestEqual(TEXT("The need is shown by its tag name, never an id"), Info.Needs[0].Name, FString(TEXT("Need.Test.AgentDebug.Thirst")));
	TestNearlyEqual(TEXT("Its value now"), Info.Needs[0].Value, 0.3f);
	TestNearlyEqual(TEXT("Its urgency from the need's curve, not the raw value: half of 0.3"), Info.Needs[0].Urgency, 0.15f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesGoalsInRankOrder, "EcoSim.Agents.Debug.DescribesGoalsInRankOrder", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesGoalsInRankOrder::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit;
	Rabbit.Definitions.Needs.AddDefaulted();
	Rabbit.Definitions.Needs[0].Tag = TAG_AgentDebugTest_Thirst.GetTag();
	Rabbit.Definitions.Goals.AddDefaulted(3);
	Rabbit.Definitions.Goals[0].Tag = TAG_AgentDebugTest_Explore.GetTag();
	Rabbit.Definitions.Goals[1].Tag = TAG_AgentDebugTest_Drink.GetTag();
	Rabbit.Definitions.Goals[1].Need = TAG_AgentDebugTest_Thirst.GetTag();
	Rabbit.LastEvaluation.Ranked.AddDefaulted(3);
	Rabbit.LastEvaluation.Ranked[0] = { 1, 0.5f, 10.f, 1.25f, 1.f, 6.25f };
	Rabbit.LastEvaluation.Ranked[1] = { 0, 1.f, 0.2f, 1.f, 1.f, 0.2f };
	Rabbit.LastEvaluation.Ranked[2] = { 2, 1.f, 1.f, 1.f, 1.f, 0.f, true };
	Rabbit.GoalMemory.CurrentGoal = 1;
	Rabbit.NextEvaluationTime = 10.25;

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 10.0);

	if (!TestEqual(TEXT("One line per scored goal"), Info.Goals.Num(), 3))
	{
		return true;
	}

	TestEqual(TEXT("Goals are listed best first, by tag name"), Info.Goals[0].Name, FString(TEXT("Goal.Test.AgentDebug.Drink")));
	TestTrue(TEXT("The goal being pursued is marked"), Info.Goals[0].bIsCurrent);
	TestEqual(TEXT("Its driving need is named"), Info.Goals[0].NeedName, FString(TEXT("Need.Test.AgentDebug.Thirst")));
	TestNearlyEqual(TEXT("Every factor behind the score is kept"), Info.Goals[0].Inertia, 1.25f);
	TestNearlyEqual(TEXT("And the score itself"), Info.Goals[0].Score, 6.25f);
	TestFalse(TEXT("Other goals are not marked"), Info.Goals[1].bIsCurrent);
	TestEqual(TEXT("A goal with no need says it is a fallback"), Info.Goals[1].NeedName, FString(TEXT("(fallback)")));
	TestEqual(TEXT("A goal with no tag still gets a readable name"), Info.Goals[2].Name, FString(TEXT("(goal 2, no tag)")));
	TestTrue(TEXT("A met goal says so, which is why it scores 0"), Info.Goals[2].bIsMet);
	TestFalse(TEXT("A goal that is not met does not"), Info.Goals[0].bIsMet);
	TestNearlyEqual(TEXT("The next re-score is a quarter of a second away"), Info.SecondsToNextEvaluation, 0.25);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_OverdueRescoreShowsZero, "EcoSim.Agents.Debug.OverdueRescoreShowsZero", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_OverdueRescoreShowsZero::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit;
	Rabbit.NextEvaluationTime = 5.0;

	TestNearlyEqual(TEXT("A re-score that is due shows 0 seconds, never a negative time"), EcoDebug::DescribeAgent(Rabbit, 6.0).SecondsToNextEvaluation, 0.0);
	return true;
}

#endif
