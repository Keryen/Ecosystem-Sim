// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Curves/RichCurve.h"
#include "EcoAgentDebug.h"
#include "EcoAgentState.h"
#include "EcoFakeLocomotion.h"
#include "EcoGoalSelection.h"
#include "EcoSimTests.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Thirst, "Need.Test.AgentDebug.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Drink, "Goal.Test.AgentDebug.Drink");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Explore, "Goal.Test.AgentDebug.Explore");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesNeedsByName, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesNeedsByName", EcoSimTests::TestFlags)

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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesGoalsInRankOrder, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesGoalsInRankOrder", EcoSimTests::TestFlags)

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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_OverdueRescoreShowsZero, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.OverdueRescoreShowsZero", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_OverdueRescoreShowsZero::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit;
	Rabbit.NextEvaluationTime = 5.0;

	TestNearlyEqual(TEXT("A re-score that is due shows 0 seconds, never a negative time"), EcoDebug::DescribeAgent(Rabbit, 6.0).SecondsToNextEvaluation, 0.0);
	return true;
}

namespace
{
	/** A rabbit with the goals Drink and Explore and the actions GoToWater and Drink, all named. */
	FEcoAgentState MakeRabbitWithNames()
	{
		FEcoAgentState Rabbit;
		Rabbit.Definitions.Goals.AddDefaulted(2);
		Rabbit.Definitions.Goals[0].Tag = TAG_AgentDebugTest_Drink.GetTag();
		Rabbit.Definitions.Goals[1].Tag = TAG_AgentDebugTest_Explore.GetTag();
		Rabbit.Planning.Actions.AddDefaulted(2);
		Rabbit.Planning.Actions[0].DebugName = TEXT("GoToWater");
		Rabbit.Planning.Actions[1].DebugName = TEXT("Drink");
		return Rabbit;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesRunningPlan, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesRunningPlan", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesRunningPlan::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	FEcoPlanActionIndices Plan;
	Plan.Append({ 0, 1 });
	Rabbit.RunningPlan = { .Goal = 0, .Cursor = FEcoPlanCursor(Plan) };
	Rabbit.RunningPlan.Cursor.Advance();

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 0.0);

	TestEqual(TEXT("The plan names the goal it serves"), Info.PlanGoal, FString(TEXT("Goal.Test.AgentDebug.Drink")));
	TestTrue(TEXT("Its steps are listed by action name, the finished one included"), Info.PlanSteps == TArray<FString>({ TEXT("GoToWater"), TEXT("Drink") }));
	TestEqual(TEXT("The running step is the second"), Info.CurrentStep, 1);
	TestTrue(TEXT("A creature with a plan gives no reason for having none"), Info.NoPlanReason.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_NoPlanSaysWhy, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.NoPlanSaysWhy", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_NoPlanSaysWhy::RunTest(const FString& Parameters)
{
	const FEcoAgentDebugInfo NoGoals = EcoDebug::DescribeAgent(FEcoAgentState(), 0.0);
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	const FEcoAgentDebugInfo NotScored = EcoDebug::DescribeAgent(Rabbit, 0.0);

	Rabbit.LastEvaluation.Ranked = { { .Goal = 0 }, { .Goal = 1 } };
	const FEcoAgentDebugInfo Calm = EcoDebug::DescribeAgent(Rabbit, 0.0);

	Rabbit.LastEvaluation.Ranked[0].Score = 2.f;
	Rabbit.LastEvaluation.Ranked[0].PlanStatus = EEcoPlanSearchStatus::NoPlan;
	const FEcoAgentDebugInfo Stuck = EcoDebug::DescribeAgent(Rabbit, 0.0);

	TestTrue(TEXT("With no plan, no steps are listed"), Calm.PlanSteps.IsEmpty() && Calm.CurrentStep == INDEX_NONE && Calm.PlanGoal.IsEmpty());
	TestEqual(TEXT("When no goal scores above 0, it says so"), Calm.NoPlanReason, FString(TEXT("no goal scores above 0")));
	TestEqual(TEXT("When goals score but none has a plan, it says so"), Stuck.NoPlanReason, FString(TEXT("no goal above 0 has a plan")));
	TestEqual(TEXT("Before its first re-score, it says the goals are not scored yet"), NotScored.NoPlanReason, FString(TEXT("goals not scored yet")));
	TestEqual(TEXT("A creature with no goals says so"), NoGoals.NoPlanReason, FString(TEXT("the creature has no goals")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesHowEachGoalWasPlanned, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesHowEachGoalWasPlanned", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesHowEachGoalWasPlanned::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	Rabbit.Definitions.Goals.AddDefaulted(7);
	FEcoPlanActionIndices Plan;
	Plan.Add(1);
	Rabbit.RunningPlan = { .Goal = 7, .Cursor = FEcoPlanCursor(Plan) };
	Rabbit.LastEvaluation.Ranked = {
		{ .Goal = 0, .PlanStatus = EEcoPlanSearchStatus::Found },
		{ .Goal = 1, .PlanStatus = EEcoPlanSearchStatus::NoPlan },
		{ .Goal = 2, .PlanStatus = EEcoPlanSearchStatus::BudgetExhausted },
		{ .Goal = 3, .PlanStatus = EEcoPlanSearchStatus::NoPlan, .Skip = EEcoGoalSkip::NothingChanged },
		{ .Goal = 4, .Skip = EEcoGoalSkip::WaitingToRetry },
		{ .Goal = 5, .Skip = EEcoGoalSkip::HeldBackWhileBusy },
		{ .Goal = 6 },
		{ .Goal = 7 },
		{ .Goal = 8, .PlanStatus = EEcoPlanSearchStatus::BudgetExhausted, .Skip = EEcoGoalSkip::NothingChanged } };

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 0.0);

	if (!TestEqual(TEXT("One line per goal"), Info.Goals.Num(), 9))
	{
		return true;
	}

	TestEqual(TEXT("A plan was found"), Info.Goals[0].Planning, FString(TEXT("plan found")));
	TestEqual(TEXT("Searched, no plan"), Info.Goals[1].Planning, FString(TEXT("no plan")));
	TestEqual(TEXT("Searched, the budget ran out"), Info.Goals[2].Planning, FString(TEXT("search ran out of budget")));
	TestEqual(TEXT("Not searched again with nothing changed"), Info.Goals[3].Planning, FString(TEXT("no plan; nothing changed, not searched again")));
	TestEqual(TEXT("Waiting to retry"), Info.Goals[4].Planning, FString(TEXT("failed; waits one re-score before retrying")));
	TestEqual(TEXT("Held back"), Info.Goals[5].Planning, FString(TEXT("failed recently; may not interrupt the running plan")));
	TestTrue(TEXT("Never reached, as a better goal had a plan"), Info.Goals[6].Planning.IsEmpty());
	TestEqual(TEXT("The running plan's goal, kept without a search"), Info.Goals[7].Planning, FString(TEXT("following its plan")));
	TestEqual(TEXT("Not searched again after running out of budget with nothing changed"), Info.Goals[8].Planning, FString(TEXT("search ran out of budget; nothing changed, not searched again")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesLastFailure, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesLastFailure", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesLastFailure::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	const FEcoAgentDebugInfo NeverFailed = EcoDebug::DescribeAgent(Rabbit, 0.0);
	Rabbit.GoalMemory.LastPlanFailure = { .Goal = 0, .Action = 1, .Reason = TEXT("NeedNotRelieved"), .Time = 2.0 };

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 5.25);

	TestTrue(TEXT("A creature that never failed shows no failure"), NeverFailed.FailedGoal.IsEmpty());
	TestEqual(TEXT("The failure names its goal"), Info.FailedGoal, FString(TEXT("Goal.Test.AgentDebug.Drink")));
	TestEqual(TEXT("Its action"), Info.FailedAction, FString(TEXT("Drink")));
	TestEqual(TEXT("Its reason"), Info.FailureReason, FString(TEXT("NeedNotRelieved")));
	TestNearlyEqual(TEXT("And how long ago it happened"), Info.SecondsSinceFailure, 3.25);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_ShowsTheLatestMove, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.ShowsTheLatestMove", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_ShowsTheLatestMove::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	FEcoAgentState Rabbit;
	const FEcoAgentDebugInfo Rooted = EcoDebug::DescribeAgent(Rabbit, 0.0);
	TestEqual(TEXT("A creature with no locomotion says so"), Rooted.MoveStatus, FString(TEXT("no locomotion")));
	TestEqual(TEXT("With no move id"), Rooted.MoveId, 0u);

	Rabbit.Locomotion = Legs.Get();
	TestEqual(TEXT("Before its first move, it has none"), EcoDebug::DescribeAgent(Rabbit, 0.0).MoveStatus, FString(TEXT("none yet")));

	const FEcoMoveId First = Legs->MoveTo(FEcoMoveRequest());
	const FEcoAgentDebugInfo Walking = EcoDebug::DescribeAgent(Rabbit, 0.0);
	TestEqual(TEXT("A move shows its id"), Walking.MoveId, First.Value);
	TestEqual(TEXT("And that it is under way"), Walking.MoveStatus, FString(TEXT("Moving")));

	Legs->Fail(First, EcoMoveFailure::Stuck);
	TestEqual(TEXT("A failed move shows its reason"), EcoDebug::DescribeAgent(Rabbit, 0.0).MoveStatus, FString(TEXT("Failed, Stuck")));

	const FEcoMoveId Second = Legs->MoveTo(FEcoMoveRequest());
	Legs->Arrive(Second);
	const FEcoAgentDebugInfo There = EcoDebug::DescribeAgent(Rabbit, 0.0);
	TestEqual(TEXT("The latest order is the one shown, so an id climbing fast shows orders replacing each other"), There.MoveId, Second.Value);
	TestEqual(TEXT("An arrival shows as such"), There.MoveStatus, FString(TEXT("Arrived")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_SurvivesSerialization, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.SurvivesSerialization", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_SurvivesSerialization::RunTest(const FString& Parameters)
{
	// Every field set away from its default, so one the serializer misses comes back different.
	FEcoAgentDebugInfo Info;
	Info.Needs = { { .Name = TEXT("Need.Thirst"), .Value = 0.4f, .Urgency = 0.6f } };
	Info.Goals = { { .Name = TEXT("Goal.Drink"), .NeedName = TEXT("Need.Thirst"), .Urgency = 0.6f, .Weight = 10.f, .Inertia = 1.25f, .Discouragement = 0.5f, .Score = 3.75f, .bIsCurrent = true, .bIsMet = true, .Planning = TEXT("plan found") } };
	Info.SecondsToNextEvaluation = 0.3;
	Info.PlanGoal = TEXT("Goal.Drink");
	Info.PlanSteps = { TEXT("GoToWater"), TEXT("Drink") };
	Info.CurrentStep = 1;
	Info.NoPlanReason = TEXT("no goal scores above 0");
	Info.FailedGoal = TEXT("Goal.Eat");
	Info.FailedAction = TEXT("GoToFood");
	Info.FailureReason = TEXT("TargetGone");
	Info.SecondsSinceFailure = 12.5;
	Info.MoveId = 12;
	Info.MoveStatus = TEXT("Failed, Stuck");

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << Info;
	FEcoAgentDebugInfo Copy;
	FMemoryReader Reader(Bytes);
	Reader << Copy;

	// What the debugger sends a networked viewer is what it collected.
	TestTrue(TEXT("Every field comes back as it was written"), Copy == Info);
	return true;
}

#endif
