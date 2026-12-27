// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Components/SceneComponent.h"
#include "Curves/RichCurve.h"
#include "EcoAgentDebug.h"
#include "EcoAgentState.h"
#include "EcoFakeLocomotion.h"
#include "EcoGoalSelection.h"
#include "EcoSimTests.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Targets/EcoTargetList.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_ECOSIM_DEBUG

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Thirst, "Need.Test.AgentDebug.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Drink, "Goal.Test.AgentDebug.Drink");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Explore, "Goal.Test.AgentDebug.Explore");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Plant, "Target.Test.AgentDebug.Plant");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Water, "Target.Test.AgentDebug.Water");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_Puddle, "Target.Test.AgentDebug.Puddle");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_AtPlant, "Fact.Test.AgentDebug.AtPlant");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentDebugTest_AtWater, "Fact.Test.AgentDebug.AtWater");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesNeedsByName, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesNeedsByName", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesNeedsByName::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit;
	Rabbit.Definitions.Needs.AddDefaulted();
	Rabbit.Definitions.Needs[0].Tag = TAG_AgentDebugTest_Thirst.GetTag();
	Rabbit.Definitions.Needs[0].StartingValue = 0.3f;
	Rabbit.Definitions.Needs[0].SecondsToDesperate = 100.f;
	FRichCurve* const Curve = Rabbit.Definitions.Needs[0].UrgencyCurve.GetRichCurve();
	Curve->Reset();
	Curve->AddKey(0.f, 0.f);
	Curve->AddKey(1.f, 0.5f);
	Rabbit.Needs.Add({ Rabbit.Definitions.Needs[0].Tag, Rabbit.Definitions.Needs[0].MakeState(0.0) });

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 20.0, FEcoTargetList());

	if (!TestEqual(TEXT("One line per need"), Info.Needs.Num(), 1))
	{
		return true;
	}

	TestEqual(TEXT("The need is shown by its tag name, never an id"), Info.Needs[0].Name, FString(TEXT("Need.Test.AgentDebug.Thirst")));
	TestNearlyEqual(TEXT("Its value now, 0.2 above where it started"), Info.Needs[0].Value, 0.5f);
	TestNearlyEqual(TEXT("Its urgency from the need's curve, not the raw value: half of 0.5"), Info.Needs[0].Urgency, 0.25f);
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
	Rabbit.LastEvaluation.Ranked[0] = { 1, 0.5f, 10.f, 1.25f, 0.8f, 5.f };
	Rabbit.LastEvaluation.Ranked[1] = { 0, 1.f, 0.2f, 1.f, 1.f, 0.2f };
	Rabbit.LastEvaluation.Ranked[2] = { 2, 1.f, 1.f, 1.f, 1.f, 0.f, true };
	Rabbit.LastEvaluation.Ranked[0].bIsUrgencyHeld = true;
	Rabbit.GoalMemory.CurrentGoal = 1;
	Rabbit.NextEvaluationTime = 10.25;

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 10.0, FEcoTargetList());

	if (!TestEqual(TEXT("One line per scored goal"), Info.Goals.Num(), 3))
	{
		return true;
	}

	TestEqual(TEXT("Goals are listed best first, by tag name"), Info.Goals[0].Name, FString(TEXT("Goal.Test.AgentDebug.Drink")));
	TestTrue(TEXT("The goal being pursued is marked"), Info.Goals[0].bIsCurrent);
	TestEqual(TEXT("Its driving need is named"), Info.Goals[0].NeedName, FString(TEXT("Need.Test.AgentDebug.Thirst")));
	TestNearlyEqual(TEXT("Every factor behind the score is kept: its urgency"), Info.Goals[0].Urgency, 0.5f);
	TestNearlyEqual(TEXT("Its weight"), Info.Goals[0].Weight, 10.f);
	TestNearlyEqual(TEXT("Its inertia"), Info.Goals[0].Inertia, 1.25f);
	TestNearlyEqual(TEXT("Its discouragement"), Info.Goals[0].Discouragement, 0.8f);
	TestNearlyEqual(TEXT("And the score itself"), Info.Goals[0].Score, 5.f);
	TestTrue(TEXT("An urgency held by the running plan says so"), Info.Goals[0].bIsUrgencyHeld);
	TestFalse(TEXT("One read from its need does not"), Info.Goals[1].bIsUrgencyHeld);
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

	TestNearlyEqual(TEXT("A re-score that is due shows 0 seconds, never a negative time"), EcoDebug::DescribeAgent(Rabbit, 6.0, FEcoTargetList()).SecondsToNextEvaluation, 0.0);
	return true;
}

namespace
{
	/** A rabbit with the goals Drink and Explore and the actions GoToWater and Drink, all with names. */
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
	// The list has the actions in the opposite order to the plan, so a step's index is never its action's index.
	Rabbit.Planning.Actions.Swap(0, 1);
	Plan.Append({ 1, 0 });
	// The walk added 0.63 to its Cost of 1 when the plan was made. The drink added nothing to its Cost of 2.
	Rabbit.Planning.Actions[0].Cost = 2.f;

	// Three actions not in the plan: one that added 0.42, one with no target and one that only another goal can use.
	Rabbit.Planning.Actions.AddDefaulted(3);
	Rabbit.Planning.Actions[2].DebugName = TEXT("Graze");
	Rabbit.Planning.Actions[3].DebugName = TEXT("GoHome");
	Rabbit.Planning.Actions[4].DebugName = TEXT("Wander");
	// The plan is for the second goal, so its goal is not the first of the list either.
	Rabbit.Definitions.Goals.Swap(0, 1);
	Rabbit.Planning.GoalMeans = { { .Actions = { false, false, false, false, true } }, { .Actions = { true, true, true, true, false } } };
	Rabbit.RunningPlan = { .Goal = 1, .Cursor = FEcoPlanCursor(Plan), .ActionCosts = { 2.f, 1.63f, 1.42f, 1.f, 1.f }, .LeftOutActions = { false, false, false, true, false } };
	Rabbit.RunningPlan.Cursor.Advance();
	const auto DescribeLeftOutAction = [&Rabbit]
	{
		const TArray<FEcoActionCostDebugLine> OtherActions = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).OtherActions;
		return OtherActions.IsValidIndex(1) ? OtherActions[1].Cost : FString();
	};

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());

	TestEqual(TEXT("The plan names the goal it serves"), Info.PlanGoal, FString(TEXT("Goal.Test.AgentDebug.Drink")));
	TestNearlyEqual(TEXT("The plan shows what it cost, the finished step included"), Info.PlanCost, 3.63f);
	if (TestEqual(TEXT("Its steps are listed, the finished one included"), Info.PlanSteps.Num(), 2))
	{
		TestEqual(TEXT("By action name"), Info.PlanSteps[0].Name, FString(TEXT("GoToWater")));
		TestEqual(TEXT("In order"), Info.PlanSteps[1].Name, FString(TEXT("Drink")));
		TestEqual(TEXT("A step that added to its Cost shows both parts"), Info.PlanSteps[0].Cost, FString(TEXT("1.63 (1.00 + 0.63)")));
		TestEqual(TEXT("One that added nothing shows its Cost alone"), Info.PlanSteps[1].Cost, FString(TEXT("2.00")));
	}

	TestEqual(TEXT("The running step is the second"), Info.CurrentStep, 1);
	if (TestEqual(TEXT("The other actions its goal can use are listed, but not another goal's"), Info.OtherActions.Num(), 2))
	{
		TestEqual(TEXT("By name"), Info.OtherActions[0].Name, FString(TEXT("Graze")));
		TestEqual(TEXT("With what each cost"), Info.OtherActions[0].Cost, FString(TEXT("1.42 (1.00 + 0.42)")));
		TestEqual(TEXT("In the list's order"), Info.OtherActions[1].Name, FString(TEXT("GoHome")));
		TestEqual(TEXT("One left out says why instead"), Info.OtherActions[1].Cost, FString(TEXT("no target")));
	}

	Rabbit.RunningPlan.FailedTargetActions = { false, false, false, true, false };
	TestEqual(TEXT("One whose target exists but failed says that, not that it has none"), DescribeLeftOutAction(), FString(TEXT("target failed recently")));
	Rabbit.RunningPlan.FailedTargetActions = { true, true, true, false, true };
	TestEqual(TEXT("One with no target says so, though others' targets failed"), DescribeLeftOutAction(), FString(TEXT("no target")));
	Rabbit.RunningPlan.LeftOutForFailing = { false, false, false, true, false };
	TestEqual(TEXT("One that failed itself says so"), DescribeLeftOutAction(), FString(TEXT("failed recently")));

	TestTrue(TEXT("A creature with a plan gives no reason for having none"), Info.NoPlanReason.IsEmpty());

	// As for an agent whose actions have no Target Kinds.
	Rabbit.RunningPlan.LeftOutActions.Reset();
	const FEcoAgentDebugInfo NoneLeftOut = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());
	if (TestEqual(TEXT("With none left out, the same actions are listed"), NoneLeftOut.OtherActions.Num(), 2))
	{
		TestEqual(TEXT("Each with its cost"), NoneLeftOut.OtherActions[1].Cost, FString(TEXT("1.00")));
	}

	Rabbit.RunningPlan.ActionCosts.SetNum(1);
	const FEcoAgentDebugInfo WithoutCost = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());
	if (TestEqual(TEXT("A step whose cost was not kept is still listed"), WithoutCost.PlanSteps.Num(), 2))
	{
		TestEqual(TEXT("And says so, instead of showing a cost the total leaves out"), WithoutCost.PlanSteps[0].Cost, FString(TEXT("(missing cost)")));
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_ComparesThePlanWithOtherWays, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.ComparesThePlanWithOtherWays", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_ComparesThePlanWithOtherWays::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	Rabbit.LastPlanComparison = { .Goal = 0, .CostLeft = 2.5f, .OtherCost = 2.126f, .Margin = 0.5f };
	Rabbit.LastPlanComparison.OtherSteps.Append({ 0, 1 });
	TestTrue(TEXT("With no plan there is nothing to compare"), EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).PlanComparison.IsEmpty());

	FEcoPlanActionIndices Plan;
	Plan.Add(1);
	Rabbit.RunningPlan = { .Goal = 0, .Cursor = FEcoPlanCursor(Plan) };
	const auto Describe = [&Rabbit](const EEcoPlanComparisonOutcome Outcome, const EEcoPlanSearchStatus Status = EEcoPlanSearchStatus::Found)
	{
		Rabbit.LastPlanComparison.Outcome = Outcome;
		Rabbit.LastPlanComparison.SearchStatus = Status;
		return EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).PlanComparison;
	};
	const FString NotYet = TEXT("other ways not compared yet");
	TestEqual(TEXT("Before its first action starts"), Describe(EEcoPlanComparisonOutcome::NotStarted), NotYet);
	TestEqual(TEXT("After a change, the comparison was the old plan's"), Describe(EEcoPlanComparisonOutcome::ChangedForCheaper), NotYet);
	TestEqual(TEXT("Also when a target had failed"), Describe(EEcoPlanComparisonOutcome::ChangedForFailedTarget), NotYet);
	TestEqual(TEXT("Or an action had"), Describe(EEcoPlanComparisonOutcome::ChangedForFailedAction), NotYet);
	TestEqual(TEXT("An action that is finished first"), Describe(EEcoPlanComparisonOutcome::MustFinishAction), FString(TEXT("other ways not compared: the running action must finish first")));
	TestEqual(TEXT("The running plan is the cheapest"), Describe(EEcoPlanComparisonOutcome::StillCheapest), FString(TEXT("cost left 2.50; still the cheapest way")));
	TestTrue(TEXT("Which names no other way"), EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).OtherPlan.IsEmpty());
	TestEqual(TEXT("Another is not cheaper by enough: its cost and the margin"), Describe(EEcoPlanComparisonOutcome::NotClearlyCheaper),
		FString(TEXT("cost left 2.50; another way costs 2.13, not cheaper by more than 0.5")));
	TestEqual(TEXT("And its actions, apart"), EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).OtherPlan, FString(TEXT("GoToWater, Drink")));
	TestEqual(TEXT("No other way"), Describe(EEcoPlanComparisonOutcome::NoOtherWay, EEcoPlanSearchStatus::NoPlan), FString(TEXT("cost left 2.50; no other way")));
	TestEqual(TEXT("None short enough"), Describe(EEcoPlanComparisonOutcome::NoOtherWay, EEcoPlanSearchStatus::DepthLimit), FString(TEXT("cost left 2.50; no other way short enough")));
	TestEqual(TEXT("A search that stopped early"), Describe(EEcoPlanComparisonOutcome::NoOtherWay, EEcoPlanSearchStatus::NodeLimit), FString(TEXT("cost left 2.50; the search for another way hit its node limit")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesTheLastChangeOfPlan, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesTheLastChangeOfPlan", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesTheLastChangeOfPlan::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	TestTrue(TEXT("With no plan ever changed there is none"), EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).ChangedPlanGoal.IsEmpty());

	Rabbit.LastCheaperPlan = { .Outcome = EEcoPlanComparisonOutcome::ChangedForCheaper, .Goal = 0, .CostLeft = 3.f, .OtherCost = 1.9f, .Margin = 1.f, .Time = 2.0 };
	Rabbit.LastCheaperPlan.StepsLeft.Append({ 0, 1 });
	Rabbit.LastCheaperPlan.OtherSteps.Add(1);
	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 5.5, FEcoTargetList());
	TestEqual(TEXT("It names the goal, also once the plan has ended"), Info.ChangedPlanGoal, FString(TEXT("Goal.Test.AgentDebug.Drink")));
	TestEqual(TEXT("What was left of the old plan, with its cost"), Info.ChangedPlanFrom, FString(TEXT("GoToWater, Drink (cost left 3.00)")));
	TestEqual(TEXT("The new plan with its own"), Info.ChangedPlanTo, FString(TEXT("Drink (cost 1.90)")));
	TestEqual(TEXT("Why, with the margin it beat"), Info.ChangedPlanReason, FString(TEXT("cheaper by more than 1")));
	TestEqual(TEXT("And how long ago"), Info.SecondsSinceChangedPlan, 3.5);

	Rabbit.LastCheaperPlan.Outcome = EEcoPlanComparisonOutcome::ChangedForFailedTarget;
	TestEqual(TEXT("A failed target is another reason"), EcoDebug::DescribeAgent(Rabbit, 5.5, FEcoTargetList()).ChangedPlanReason, FString(TEXT("the old one used a target that failed recently")));
	Rabbit.LastCheaperPlan.Outcome = EEcoPlanComparisonOutcome::ChangedForFailedAction;
	TestEqual(TEXT("And a failed action"), EcoDebug::DescribeAgent(Rabbit, 5.5, FEcoTargetList()).ChangedPlanReason, FString(TEXT("the old one used an action that failed recently")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_NoPlanSaysWhy, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.NoPlanSaysWhy", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_NoPlanSaysWhy::RunTest(const FString& Parameters)
{
	const FEcoAgentDebugInfo NoGoals = EcoDebug::DescribeAgent(FEcoAgentState(), 0.0, FEcoTargetList());
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	const FEcoAgentDebugInfo NotScored = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());

	Rabbit.LastEvaluation.Ranked = { { .Goal = 0 }, { .Goal = 1 } };
	const FEcoAgentDebugInfo Calm = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());

	Rabbit.LastEvaluation.Ranked[0].Score = 2.f;
	Rabbit.LastEvaluation.Ranked[0].PlanStatus = EEcoPlanSearchStatus::NoPlan;
	const FEcoAgentDebugInfo Stuck = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());

	// Stopping a plan asks for a re-score at that time, which comes at the next update.
	Rabbit.GoalMemory.LastStoppedPlan = { .Goal = 0, .Action = 0, .LostTargetAction = 0, .Time = 2.0 };
	Rabbit.NextEvaluationTime = 2.0;
	const FEcoAgentDebugInfo Stopped = EcoDebug::DescribeAgent(Rabbit, 2.0, FEcoTargetList());
	Rabbit.NextEvaluationTime = 2.6;
	const FEcoAgentDebugInfo ScoredSince = EcoDebug::DescribeAgent(Rabbit, 2.1, FEcoTargetList());

	// The planner gives a plan with no steps to a goal that requires nothing.
	Rabbit.RunningPlan = { .Goal = 1 };
	const FEcoAgentDebugInfo Idle = EcoDebug::DescribeAgent(Rabbit, 2.1, FEcoTargetList());

	TestTrue(TEXT("With no plan, no steps are listed"), Calm.PlanSteps.IsEmpty() && Calm.CurrentStep == INDEX_NONE && Calm.PlanGoal.IsEmpty());
	TestEqual(TEXT("When no goal scores above 0, it says so"), Calm.NoPlanReason, FString(TEXT("no goal scores above 0")));
	TestEqual(TEXT("When goals score but none has a plan, it says so"), Stuck.NoPlanReason, FString(TEXT("no goal above 0 has a plan")));
	TestEqual(TEXT("When its plan was just stopped, it says so"), Stopped.NoPlanReason, FString(TEXT("its plan was stopped; it chooses again at the next update")));
	TestEqual(TEXT("But not once its goals were scored again"), ScoredSince.NoPlanReason, FString(TEXT("no goal above 0 has a plan")));
	TestEqual(TEXT("When its goal requires nothing, it says so"), Idle.NoPlanReason, FString(TEXT("Goal.Test.AgentDebug.Explore needs no action; it chooses again at the next re-score")));
	TestEqual(TEXT("Before its first re-score, it says the goals are not scored yet"), NotScored.NoPlanReason, FString(TEXT("goals not scored yet")));
	TestEqual(TEXT("A creature with no goals says so"), NoGoals.NoPlanReason, FString(TEXT("the creature has no goals")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesHowEachGoalWasPlanned, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesHowEachGoalWasPlanned", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesHowEachGoalWasPlanned::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	Rabbit.Definitions.Goals.AddDefaulted(9);
	FEcoPlanActionIndices Plan;
	Plan.Add(1);
	Rabbit.RunningPlan = { .Goal = 7, .Cursor = FEcoPlanCursor(Plan) };
	Rabbit.LastEvaluation.Ranked = {
		{ .Goal = 0, .PlanStatus = EEcoPlanSearchStatus::Found },
		{ .Goal = 1, .PlanStatus = EEcoPlanSearchStatus::NoPlan },
		{ .Goal = 2, .PlanStatus = EEcoPlanSearchStatus::NodeLimit },
		{ .Goal = 3, .PlanStatus = EEcoPlanSearchStatus::NoPlan, .Skip = EEcoGoalSkip::NothingChanged },
		{ .Goal = 4, .Skip = EEcoGoalSkip::WaitingToRetry },
		{ .Goal = 5, .Skip = EEcoGoalSkip::HeldBackWhileBusy },
		{ .Goal = 6 },
		{ .Goal = 7 },
		{ .Goal = 8, .PlanStatus = EEcoPlanSearchStatus::NodeLimit, .Skip = EEcoGoalSkip::NothingChanged },
		{ .Goal = 9, .PlanStatus = EEcoPlanSearchStatus::DepthLimit },
		{ .Goal = 10, .PlanStatus = EEcoPlanSearchStatus::DepthLimit, .Skip = EEcoGoalSkip::NothingChanged } };

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());

	if (!TestEqual(TEXT("One line per goal"), Info.Goals.Num(), 11))
	{
		return true;
	}

	TestEqual(TEXT("A plan was found"), Info.Goals[0].Planning, FString(TEXT("plan found")));
	TestEqual(TEXT("Searched, no plan"), Info.Goals[1].Planning, FString(TEXT("no plan")));
	TestEqual(TEXT("Searched, the node limit was hit"), Info.Goals[2].Planning, FString(TEXT("search hit its node limit")));
	TestEqual(TEXT("Searched, every plan is too long"), Info.Goals[9].Planning, FString(TEXT("no plan short enough")));
	TestEqual(TEXT("Not searched again with nothing changed"), Info.Goals[3].Planning, FString(TEXT("no plan; nothing changed, not searched again")));
	TestEqual(TEXT("Waiting to retry"), Info.Goals[4].Planning, FString(TEXT("failed; waits one re-score before retrying")));
	TestEqual(TEXT("Held back"), Info.Goals[5].Planning, FString(TEXT("failed recently; may not take over from a plan that runs or just failed")));
	TestTrue(TEXT("Never reached, as a better goal had a plan"), Info.Goals[6].Planning.IsEmpty());
	TestEqual(TEXT("The running plan's goal, kept without a search"), Info.Goals[7].Planning, FString(TEXT("following its plan")));
	Rabbit.LastPlanComparison.Outcome = EEcoPlanComparisonOutcome::ChangedForCheaper;
	const FEcoAgentDebugInfo Cheaper = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());
	TestEqual(TEXT("Its plan was just changed for a cheaper one"), Cheaper.Goals[7].Planning, FString(TEXT("changed to a cheaper plan")));
	TestTrue(TEXT("Only its goal says so"), Cheaper.Goals[6].Planning.IsEmpty());
	Rabbit.LastPlanComparison.Outcome = EEcoPlanComparisonOutcome::ChangedForFailedTarget;
	TestEqual(TEXT("Or for one without a target that failed"), EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).Goals[7].Planning, FString(TEXT("changed to a plan without the failed target")));
	Rabbit.LastPlanComparison.Outcome = EEcoPlanComparisonOutcome::ChangedForFailedAction;
	TestEqual(TEXT("Or for one without an action that failed"), EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).Goals[7].Planning, FString(TEXT("changed to a plan without the failed action")));
	TestEqual(TEXT("Not searched again after hitting the node limit with nothing changed"), Info.Goals[8].Planning, FString(TEXT("search hit its node limit; nothing changed, not searched again")));
	TestEqual(TEXT("Not searched again when every plan was too long, with nothing changed"), Info.Goals[10].Planning, FString(TEXT("no plan short enough; nothing changed, not searched again")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_ShowsANearTie, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.ShowsANearTie", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_ShowsANearTie::RunTest(const FString& Parameters)
{
	// Exploring scored less than drinking and won because it costs less. The third goal has no tag.
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	Rabbit.Definitions.Goals.AddDefaulted();
	FEcoPlanActionIndices Plan;
	Plan.Append({ 0, 1 });
	Rabbit.RunningPlan = { .Goal = 1, .Cursor = FEcoPlanCursor(Plan), .ActionCosts = { 1.4f, 1.f }, .TiedGoals = { { .Goal = 0, .Cost = 3.2f, .Loss = EEcoTieLoss::CostsMore }, { .Goal = 2, .Cost = 2.4f, .Loss = EEcoTieLoss::RanksLower } } };
	Rabbit.LastEvaluation.Ranked = { { .Goal = 0, .PlanStatus = EEcoPlanSearchStatus::Found }, { .Goal = 1, .PlanStatus = EEcoPlanSearchStatus::Found }, { .Goal = 2, .PlanStatus = EEcoPlanSearchStatus::Found } };
	const auto Describe = [&Rabbit] { return EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()); };

	const FEcoAgentDebugInfo Info = Describe();
	TestEqual(TEXT("A goal that lost says what its plan cost and why it lost"), Info.Goals[0].Planning, FString(TEXT("tied; its plan costs 3.20, which is more")));
	TestEqual(TEXT("Also when the costs do not say it"), Info.Goals[2].Planning, FString(TEXT("tied; its plan costs 2.40, the same, and it ranks lower")));
	TestEqual(TEXT("The one that won says why"), Info.Goals[1].Planning, FString(TEXT("tied; its plan costs 2.40, none costs less")));
	const FString Tied = TEXT("Goal.Test.AgentDebug.Drink, cost 3.20, which is more; (goal 2, no tag), cost 2.40, the same, and it ranks lower");
	TestEqual(TEXT("The plan names the goals it beat"), Info.TiedGoals, Tied);

	// The next re-score keeps the plan.
	Rabbit.LastEvaluation.Ranked = { { .Goal = 1 }, { .Goal = 0 }, { .Goal = 2 } };
	const FEcoAgentDebugInfo Later = Describe();
	TestEqual(TEXT("Later its goal only says that the plan goes on"), Later.Goals[0].Planning, FString(TEXT("following its plan")));
	TestTrue(TEXT("And the others nothing"), Later.Goals[1].Planning.IsEmpty());
	TestEqual(TEXT("But the plan still names the goals it beat"), Later.TiedGoals, Tied);

	// The plan that lost is cheaper, so it did not lose for its cost.
	Rabbit.RunningPlan.TiedGoals = { { .Goal = 0, .Cost = 1.f, .Loss = EEcoTieLoss::UsesFailedAction }, { .Goal = 2, .Cost = 1.5f, .Loss = EEcoTieLoss::UsesFailedTarget } };
	Rabbit.LastEvaluation.Ranked = { { .Goal = 0, .PlanStatus = EEcoPlanSearchStatus::Found }, { .Goal = 1, .PlanStatus = EEcoPlanSearchStatus::Found }, { .Goal = 2, .PlanStatus = EEcoPlanSearchStatus::Found } };
	const FEcoAgentDebugInfo WithFailure = Describe();
	TestEqual(TEXT("A goal can lose for an action that failed"), WithFailure.Goals[0].Planning, FString(TEXT("tied; its plan costs 1.00, but it uses an action that failed recently")));
	TestEqual(TEXT("Or for a target that did"), WithFailure.Goals[2].Planning, FString(TEXT("tied; its plan costs 1.50, but it uses a target that failed recently")));
	TestEqual(TEXT("The one that won then does not say that none costs less"), WithFailure.Goals[1].Planning, FString(TEXT("tied; its plan costs 2.40, another lost for something that failed recently")));

	Rabbit.RunningPlan.TiedGoals.Reset();
	Rabbit.LastEvaluation.Ranked = { { .Goal = 1, .PlanStatus = EEcoPlanSearchStatus::Found } };
	const FEcoAgentDebugInfo NoTie = Describe();
	TestEqual(TEXT("With no tie, the goal says only that it has a plan"), NoTie.Goals[0].Planning, FString(TEXT("plan found")));
	TestTrue(TEXT("And the plan names no other goal"), NoTie.TiedGoals.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesLastFailure, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesLastFailure", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesLastFailure::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	const FEcoAgentDebugInfo NeverFailed = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());
	Rabbit.GoalMemory.LastPlanFailure = { .Goal = 0, .Action = 1, .Reason = TEXT("NeedNotRelieved"), .Time = 2.0 };

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 5.25, FEcoTargetList());

	TestTrue(TEXT("A creature that never failed shows no failure"), NeverFailed.FailedGoal.IsEmpty());
	TestEqual(TEXT("The failure names its goal"), Info.FailedGoal, FString(TEXT("Goal.Test.AgentDebug.Drink")));
	TestEqual(TEXT("Its action"), Info.FailedAction, FString(TEXT("Drink")));
	TestEqual(TEXT("Its reason"), Info.FailureReason, FString(TEXT("NeedNotRelieved")));
	TestNearlyEqual(TEXT("And how long ago it happened"), Info.SecondsSinceFailure, 3.25);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesLastStoppedPlan, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesLastStoppedPlan", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesLastStoppedPlan::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	Rabbit.Planning.Registry.Register(TAG_AgentDebugTest_AtPlant);
	const FEcoFactId AtWater = Rabbit.Planning.Registry.Register(TAG_AgentDebugTest_AtWater);
	const FEcoAgentDebugInfo NeverStopped = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());
	Rabbit.GoalMemory.LastPlanFailure = { .Goal = 1, .Action = 0, .Reason = TEXT("NoPath"), .Time = 1.0 };
	Rabbit.GoalMemory.LastStoppedPlan = { .Goal = 0, .Action = 0, .LostTargetAction = 1, .Time = 2.0 };

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 5.25, FEcoTargetList());
	TestTrue(TEXT("An agent whose plans were never stopped shows none"), NeverStopped.StoppedGoal.IsEmpty());
	TestEqual(TEXT("The stopped plan names its goal"), Info.StoppedGoal, FString(TEXT("Goal.Test.AgentDebug.Drink")));
	TestEqual(TEXT("The action it was on"), Info.StoppedAction, FString(TEXT("GoToWater")));
	TestEqual(TEXT("The action whose target is gone, which can be a later one"), Info.StopReason, FString(TEXT("the target of Drink no longer exists")));
	TestNearlyEqual(TEXT("And how long ago it was"), Info.SecondsSinceStopped, 3.25);

	for (const bool bNeededValue : { true, false })
	{
		Rabbit.GoalMemory.LastStoppedPlan = { .Goal = 0, .Action = 0, .UnmetFact = FEcoUnmetFact{ .Action = 1, .Fact = AtWater, .bNeededValue = bNeededValue }, .Time = 2.0 };
		TestEqual(TEXT("Stopped by a fact, it names the fact, the action that needs it, and how"), EcoDebug::DescribeAgent(Rabbit, 5.25, FEcoTargetList()).StopReason,
			FString(bNeededValue ? TEXT("Drink needs Fact.Test.AgentDebug.AtWater to be true") : TEXT("Drink needs Fact.Test.AgentDebug.AtWater to be false")));
	}

	TestEqual(TEXT("The last failure stays, as it can still hold its goal back"), Info.FailureReason, FString(TEXT("NoPath")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_ShowsTheLatestMove, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.ShowsTheLatestMove", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_ShowsTheLatestMove::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	FEcoAgentState Rabbit;
	const FEcoAgentDebugInfo Rooted = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());
	TestEqual(TEXT("A creature with no locomotion says so"), Rooted.MoveStatus, FString(TEXT("no locomotion")));
	TestEqual(TEXT("With no move id"), Rooted.MoveId, 0u);

	Rabbit.Locomotion = Legs.Get();
	TestEqual(TEXT("Before its first move, it has none"), EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).MoveStatus, FString(TEXT("none yet")));

	const FEcoMoveId First = Legs->MoveTo(FEcoMoveRequest());
	const FEcoAgentDebugInfo Walking = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());
	TestEqual(TEXT("A move shows its id"), Walking.MoveId, First.Value);
	TestEqual(TEXT("And that it is under way"), Walking.MoveStatus, FString(TEXT("Moving")));

	Legs->Fail(First, EcoMoveFailure::Stuck);
	TestEqual(TEXT("A failed move shows its reason"), EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).MoveStatus, FString(TEXT("Failed, Stuck")));

	const FEcoMoveId Second = Legs->MoveTo(FEcoMoveRequest());
	Legs->Arrive(Second);
	const FEcoAgentDebugInfo There = EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList());
	TestEqual(TEXT("The latest order is the one shown, so an id climbing fast shows orders replacing each other"), There.MoveId, Second.Value);
	TestEqual(TEXT("An arrival shows as such"), There.MoveStatus, FString(TEXT("Arrived")));
	return true;
}

namespace
{
	/** An agent that senses up to 20 m, with NumSets sets of target kinds: the plant, then water and puddles. */
	FEcoAgentState MakeCreatureWithTargetKinds(const int32 NumSets)
	{
		FEcoAgentState Rabbit;
		Rabbit.Definitions.SenseRange = 2000.f;
		FGameplayTagContainer WaterOrPuddle(TAG_AgentDebugTest_Water);
		WaterOrPuddle.AddTag(TAG_AgentDebugTest_Puddle);
		Rabbit.Planning.TargetKinds.Init(WaterOrPuddle, NumSets);
		Rabbit.Planning.TargetKinds[0] = FGameplayTagContainer(TAG_AgentDebugTest_Plant);
		return Rabbit;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesEachSetsSelection, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesEachSetsSelection", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesEachSetsSelection::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_AgentDebugTest_Plant, .Location = FVector(420.0, 0.0, 0.0) });
	const FEcoTargetHandle FarPond = Targets.Add({ .Kind = TAG_AgentDebugTest_Water, .Location = FVector(2500.0, 0.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithTargetKinds(2);
	Rabbit.TargetSelections = {
		{ .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = Clover, .Distance = 420.0, .Priority = 0.35f },
		{ .Outcome = EEcoTargetSelectionOutcome::NoneInRange, .FailureReason = EcoTargetFailure::NoneInRange, .NearestOutOfRange = 2500.0, .NearestOutOfRangeHandle = FarPond } };

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 0.0, Targets);

	TestEqual(TEXT("The Sense Range is shown"), Info.SenseRange, 2000.f);
	if (!TestEqual(TEXT("One line per set of kinds"), Info.Targets.Num(), 2))
	{
		return true;
	}

	TestEqual(TEXT("A set is named by its kinds"), Info.Targets[0].Kinds, FString(TEXT("Target.Test.AgentDebug.Plant")));
	TestTrue(TEXT("Its selection chose a target"), Info.Targets[0].bChosen);
	TestEqual(TEXT("The chosen target, here with no actor, with its distance and priority at the selection"), Info.Targets[0].Selection, FString(TEXT("(no actor), 4.2 m, priority 0.35")));
	TestEqual(TEXT("A set of several kinds names them all"), Info.Targets[1].Kinds, FString(TEXT("Target.Test.AgentDebug.Water, Target.Test.AgentDebug.Puddle")));
	TestFalse(TEXT("Its selection chose none"), Info.Targets[1].bChosen);
	TestEqual(TEXT("Why, with the nearest target and its distance to compare with the range"), Info.Targets[1].Selection, FString(TEXT("NoneInRange, nearest (no actor), 25.0 m")));
	TestTrue(TEXT("Both were looked for"), Info.Targets[0].bLookedFor && Info.Targets[1].bLookedFor);
	TestFalse(TEXT("Nothing reads CannotTell, so the selection is the last re-score's"), Info.bRetryingSelection);

	Rabbit.TargetSelections[0].bFailedRecently = true;
	const FEcoAgentDebugInfo Retrying = EcoDebug::DescribeAgent(Rabbit, 0.0, Targets);
	TestEqual(TEXT("A chosen target that failed recently says so"), Retrying.Targets[0].Selection, FString(TEXT("(no actor), 4.2 m, priority 0.35, failed recently")));

	Rabbit.TargetSelections[0].bFailedRecently = false;
	Rabbit.TargetSelections[0].NearestUnreachableHandle = FarPond;
	Rabbit.TargetSelections[0].NearestUnreachableReason = EcoMoveFailure::NoPath;
	const FEcoAgentDebugInfo PassedOver = EcoDebug::DescribeAgent(Rabbit, 0.0, Targets);
	TestEqual(TEXT("A better target passed over as out of reach is named, with why"), PassedOver.Targets[0].Selection, FString(TEXT("(no actor), 4.2 m, priority 0.35; out of reach: (no actor), NoPath")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_ListsTheFailedTargets, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.ListsTheFailedTargets", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_ListsTheFailedTargets::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_AgentDebugTest_Plant });
	const FEcoTargetHandle Eaten = Targets.Add({ .Kind = TAG_AgentDebugTest_Plant });
	Targets.Remove(Eaten);
	FEcoAgentState Rabbit;
	Rabbit.Definitions.FailureMemorySeconds = 45.f;
	Rabbit.Planning.Actions.AddDefaulted_GetRef().DebugName = TEXT("GoToFood");
	TestTrue(TEXT("With none, the list is empty"), EcoDebug::DescribeAgent(Rabbit, 0.0, Targets).FailedTargets.IsEmpty());

	Rabbit.RecordFailedTarget(Clover, 0, EcoMoveFailure::Stuck, 4.0);
	Rabbit.RecordFailedTarget(Eaten, 0, EcoMoveFailure::NoPath, 9.0);
	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 10.0, Targets);
	TestEqual(TEXT("How long they are tried last is shown"), Info.FailureMemorySeconds, 45.f);
	if (!TestEqual(TEXT("One line per target"), Info.FailedTargets.Num(), 2))
	{
		return true;
	}

	const FEcoFailedTargetDebugLine Expected{ .Target = TEXT("(no actor)"), .Action = TEXT("GoToFood"), .Reason = TEXT("Stuck"), .SecondsSinceFailure = 6.0 };
	TestTrue(TEXT("With the target, the action, its reason and how long ago"), Info.FailedTargets[0] == Expected);
	TestEqual(TEXT("One that no longer exists is said to be removed"), Info.FailedTargets[1].Target, FString(TEXT("(removed)")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_ListsTheFailedActions, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.ListsTheFailedActions", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_ListsTheFailedActions::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeRabbitWithNames();
	TestTrue(TEXT("With none, the list is empty"), EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).FailedActions.IsEmpty());

	Rabbit.RecordFailedAction(1, TEXT("TestSpilled"), 4.0);
	Rabbit.RecordFailedAction(0, EcoMoveFailure::Stuck, 9.0);
	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 10.0, FEcoTargetList());
	const TArray<FEcoFailedActionDebugLine> Expected = {
		{ .Action = TEXT("Drink"), .Reason = TEXT("TestSpilled"), .SecondsSinceFailure = 6.0 },
		{ .Action = TEXT("GoToWater"), .Reason = TEXT("Stuck"), .SecondsSinceFailure = 1.0 } };
	TestTrue(TEXT("One line per action, with its reason and how long ago"), Info.FailedActions == Expected);
	TestTrue(TEXT("They are not failed targets"), Info.FailedTargets.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_ShowsTheLastSwitch, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.ShowsTheLastSwitch", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_ShowsTheLastSwitch::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Far = Targets.Add({ .Kind = TAG_AgentDebugTest_Plant });
	const FEcoTargetHandle Near = Targets.Add({ .Kind = TAG_AgentDebugTest_Plant });
	Targets.Remove(Far);
	FEcoAgentState Rabbit = MakeCreatureWithTargetKinds(2);
	TestTrue(TEXT("Before the first selection there is none"), EcoDebug::DescribeAgent(Rabbit, 0.0, Targets).Targets[1].SwitchedFrom.IsEmpty());

	Rabbit.LastTargetSwitches.SetNum(2);
	Rabbit.LastTargetSwitches[1] = { .OldTargetHandle = Far, .NewTargetHandle = Near, .OldPriority = 0.0025f, .NewPriority = 0.8f, .Reason = EEcoTargetSwitchReason::Better, .Inertia = 1.5f, .Time = 4.0 };
	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 6.5, Targets);
	const FEcoTargetDebugLine& Line = Info.Targets[1];
	TestTrue(TEXT("A set whose target never changed shows none"), Info.Targets[0].SwitchedFrom.IsEmpty());
	TestEqual(TEXT("The old target with its priority, small ones not rounded to 0"), Line.SwitchedFrom, FString(TEXT("(removed) (priority 0.0025)")));
	TestEqual(TEXT("The new one with its own"), Line.SwitchedTo, FString(TEXT("(no actor) (priority 0.8)")));
	TestEqual(TEXT("Why, with the inertia it beat"), Line.SwitchReason, FString(TEXT("more than 1.5 times as good")));
	TestEqual(TEXT("And how long ago"), Line.SecondsSinceSwitch, 2.5);

	const auto DescribeReason = [&Rabbit, &Targets](const EEcoTargetSwitchReason Reason)
	{
		Rabbit.LastTargetSwitches[1].Reason = Reason;
		return EcoDebug::DescribeAgent(Rabbit, 6.5, Targets).Targets[1].SwitchReason;
	};
	TestEqual(TEXT("An old target that failed"), DescribeReason(EEcoTargetSwitchReason::OldFailedRecently), FString(TEXT("the old one failed recently")));
	TestEqual(TEXT("One out of reach"), DescribeReason(EEcoTargetSwitchReason::OldOutOfReach), FString(TEXT("the old one is out of reach")));
	TestEqual(TEXT("One the agent had not set off for"), DescribeReason(EEcoTargetSwitchReason::NotStarted), FString(TEXT("not on its way yet")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_SaysWhyASetWasNotLookedFor, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.SaysWhyASetWasNotLookedFor", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_SaysWhyASetWasNotLookedFor::RunTest(const FString& Parameters)
{
	// Both goals can use the second set, and neither can use the first.
	FEcoAgentState Rabbit = MakeCreatureWithTargetKinds(2);
	Rabbit.Definitions.Goals.AddDefaulted(2);
	Rabbit.Definitions.Goals[0].Tag = TAG_AgentDebugTest_Explore.GetTag();
	Rabbit.Definitions.Goals[1].Tag = TAG_AgentDebugTest_Drink.GetTag();
	Rabbit.Planning.GoalMeans = { { .TargetKinds = { 1 } }, { .TargetKinds = { 1 } } };
	Rabbit.TargetSelections.SetNum(2);
	const auto Describe = [&Rabbit](const int32 Set, const FEcoGoalScore& Drink)
	{
		Rabbit.LastEvaluation.Ranked = { Drink, { .Goal = 0, .bIsMet = true } };
		return EcoDebug::DescribeAgent(Rabbit, 0.0, FEcoTargetList()).Targets[Set];
	};

	const FEcoTargetDebugLine Unreached = Describe(1, { .Goal = 1, .Score = 2.f });
	TestFalse(TEXT("A set not looked for says so"), Unreached.bLookedFor);
	TestFalse(TEXT("It chose no target"), Unreached.bChosen);
	TestEqual(TEXT("Its best goal, not its first, was never reached"), Unreached.Selection, FString(TEXT("not looked for: a goal ranked above Goal.Test.AgentDebug.Drink had a plan")));
	TestEqual(TEXT("Its goal waits"), Describe(1, { .Goal = 1, .Score = 2.f, .Skip = EEcoGoalSkip::WaitingToRetry }).Selection, FString(TEXT("not looked for: Goal.Test.AgentDebug.Drink failed and waits to retry")));
	TestEqual(TEXT("Its goal is held back"), Describe(1, { .Goal = 1, .Score = 2.f, .Skip = EEcoGoalSkip::HeldBackWhileBusy }).Selection, FString(TEXT("not looked for: Goal.Test.AgentDebug.Drink failed recently and may not take over from a plan that runs or just failed")));
	TestEqual(TEXT("Its goal is met"), Describe(1, { .Goal = 1, .bIsMet = true }).Selection, FString(TEXT("not looked for: Goal.Test.AgentDebug.Drink is met")));
	TestEqual(TEXT("Its goal is not met but scores 0"), Describe(1, { .Goal = 1 }).Selection, FString(TEXT("not looked for: Goal.Test.AgentDebug.Drink scores 0")));
	TestEqual(TEXT("No goal can use it"), Describe(0, { .Goal = 1, .Score = 2.f }).Selection, FString(TEXT("not looked for: no goal can use it")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_DescribesWhyNoTargetWasChosen, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.DescribesWhyNoTargetWasChosen", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_DescribesWhyNoTargetWasChosen::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_AgentDebugTest_Plant });
	FEcoAgentState Rabbit = MakeCreatureWithTargetKinds(6);
	Rabbit.TargetSelections = {
		{ .Outcome = EEcoTargetSelectionOutcome::NoLocation, .FailureReason = EcoTargetFailure::NoLocation },
		{ .Outcome = EEcoTargetSelectionOutcome::NoneOfKind, .FailureReason = EcoTargetFailure::NoneOfKind },
		{ .Outcome = EEcoTargetSelectionOutcome::NoneReachable, .FailureReason = EcoTargetFailure::NoneReachable, .NearestUnreachableHandle = Clover, .NearestUnreachableReason = TEXT("NoPath"), .ReachTests = 3 },
		{ .Outcome = EEcoTargetSelectionOutcome::CannotTell, .FailureReason = TEXT("NavDataMissing") },
		{ .Outcome = EEcoTargetSelectionOutcome::CannotTell, .FailureReason = EcoTargetFailure::MissingReason } };

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 0.0, Targets);

	if (!TestEqual(TEXT("One line per set, selected or not"), Info.Targets.Num(), 6))
	{
		return true;
	}

	TestEqual(TEXT("No location"), Info.Targets[0].Selection, FString(TEXT("NoLocation")));
	TestEqual(TEXT("None of the kinds"), Info.Targets[1].Selection, FString(TEXT("NoneOfKind")));
	TestEqual(TEXT("None reachable names the nearest, its reason and how many were tested"), Info.Targets[2].Selection, FString(TEXT("NoneReachable, nearest (no actor): NoPath, 3 tested")));
	TestEqual(TEXT("A locomotion that cannot tell, with its reason"), Info.Targets[3].Selection, FString(TEXT("CannotTell, NavDataMissing")));
	TestEqual(TEXT("Or without one"), Info.Targets[4].Selection, FString(TEXT("CannotTell, MissingReason")));
	TestEqual(TEXT("A set the creature has not selected for yet"), Info.Targets[5].Selection, FString(TEXT("not selected yet")));
	TestTrue(TEXT("A CannotTell with a reason makes every set selected again at each update"), Info.bRetryingSelection);

	Rabbit.TargetSelections[3].FailureReason = EcoTargetFailure::MissingReason;
	TestFalse(TEXT("Not one without a reason, as the update does not retry it"), EcoDebug::DescribeAgent(Rabbit, 0.0, Targets).bRetryingSelection);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_ShowsThePlansTargets, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.ShowsThePlansTargets", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_ShowsThePlansTargets::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_AgentDebugTest_Plant });
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_AgentDebugTest_Water });
	Targets.Remove(Pond);
	// The puddle reuses the pond's slot, so only the generation tells them apart.
	const FEcoTargetHandle Puddle = Targets.Add({ .Kind = TAG_AgentDebugTest_Puddle });
	FEcoAgentState Rabbit = MakeCreatureWithTargetKinds(2);
	Rabbit.TargetSelections = {
		{ .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = Clover, .Distance = 100.0, .Priority = 0.35f },
		{ .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = Puddle, .Distance = 200.0, .Priority = 0.35f } };
	Rabbit.RunningPlan.Cursor = FEcoPlanCursor({ 0 });
	Rabbit.RunningPlan.TargetHandles = { Clover, Pond };

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 0.0, Targets);
	if (!TestEqual(TEXT("One line per set"), Info.Targets.Num(), 2))
	{
		return true;
	}

	TestTrue(TEXT("The plan holds the target its set chose"), Info.Targets[0].bPlanHoldsSelection && Info.Targets[0].PlanTarget.IsEmpty());
	TestFalse(TEXT("The plan holds another target than the set chose"), Info.Targets[1].bPlanHoldsSelection);
	TestEqual(TEXT("So it is named, here one removed since the plan was made"), Info.Targets[1].PlanTarget, FString(TEXT("(removed)")));

	Rabbit.RunningPlan.Cursor.Advance();
	const FEcoAgentDebugInfo Done = EcoDebug::DescribeAgent(Rabbit, 0.0, Targets);
	TestTrue(TEXT("A plan no longer running holds no target the debugger shows"), !Done.Targets[0].bPlanHoldsSelection && Done.Targets[1].PlanTarget.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_ShowsWhenTheCreatureIsAtItsTarget, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.ShowsWhenTheCreatureIsAtItsTarget", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_ShowsWhenTheCreatureIsAtItsTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_AgentDebugTest_Plant });
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_AgentDebugTest_Water });
	FEcoAgentState Rabbit = MakeCreatureWithTargetKinds(3);
	FEcoFactRegistry& Registry = Rabbit.Planning.Registry;
	// In a different order from the sets, so a fact's id is never the index of its set.
	const FEcoFactId AtWater = Registry.AddUntagged();
	const FEcoFactId AtPlant = Registry.AddUntagged();
	Rabbit.Planning.ArrivalFacts = { { .Fact = AtPlant, .TargetKinds = 0 }, { .Fact = AtWater, .TargetKinds = 1 } };
	Rabbit.TargetSelections = {
		{ .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = Clover, .Distance = 80.0, .Priority = 0.35f, .bIsAtTarget = true },
		{ .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = Pond, .Distance = 600.0, .Priority = 0.35f },
		{ .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = Pond, .Distance = 80.0, .Priority = 0.35f, .bIsAtTarget = true } };
	Rabbit.UpdateArrivalFacts();

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 0.0, Targets);
	if (!TestEqual(TEXT("One line per set"), Info.Targets.Num(), 3))
	{
		return true;
	}

	TestTrue(TEXT("An agent at its target is said to be there"), Info.Targets[0].bIsAtTarget);
	TestFalse(TEXT("One away from its target is not"), Info.Targets[1].bIsAtTarget);
	TestFalse(TEXT("Where nothing is done, being there means nothing to the planner"), Info.Targets[2].bIsAtTarget);
	TestEqual(TEXT("The selection says only what it chose"), Info.Targets[0].Selection, FString(TEXT("(no actor), 0.8 m, priority 0.35")));

	// A walk that succeeds makes its fact true and those of the other places false, before the next selection.
	Rabbit.Planning.Facts.Set(AtWater, true);
	Rabbit.Planning.Facts.Set(AtPlant, false);
	const FEcoAgentDebugInfo Later = EcoDebug::DescribeAgent(Rabbit, 0.0, Targets);
	TestTrue(TEXT("It is shown as the planner sees it now"), Later.Targets[1].bIsAtTarget && !Later.Targets[0].bIsAtTarget);
	TestEqual(TEXT("While the target is shown as the selection found it"), Later.Targets[1].Selection, FString(TEXT("(no actor), 6.0 m, priority 0.35")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_ShowsAnActorAwayFromItsTarget, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.ShowsAnActorAwayFromItsTarget", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_ShowsAnActorAwayFromItsTarget::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	AActor* const Clover = TestWorld.World->SpawnActor<AActor>();
	USceneComponent* const Root = NewObject<USceneComponent>(Clover);
	Clover->SetRootComponent(Root);
	Root->RegisterComponent();
	Clover->SetActorLocation(FVector(300.0, 0.0, 0.0));

	FEcoTargetList Targets;
	const FEcoTargetHandle Moved = Targets.Add({ .Kind = TAG_AgentDebugTest_Plant, .Location = FVector(100.0, 0.0, 0.0), .Actor = Clover });
	const FEcoTargetHandle Still = Targets.Add({ .Kind = TAG_AgentDebugTest_Plant, .Location = FVector(300.0, 0.0, 0.5), .Actor = Clover });
	FEcoAgentState Rabbit = MakeCreatureWithTargetKinds(3);
	Rabbit.TargetSelections = {
		{ .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = Moved, .Distance = 100.0, .Priority = 0.35f },
		{ .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = Still, .Distance = 300.0, .Priority = 0.35f },
		{ .Outcome = EEcoTargetSelectionOutcome::NoneInRange, .FailureReason = EcoTargetFailure::NoneInRange, .NearestOutOfRange = 2500.0, .NearestOutOfRangeHandle = Moved } };

	const FEcoAgentDebugInfo Info = EcoDebug::DescribeAgent(Rabbit, 0.0, Targets);
	if (!TestEqual(TEXT("One line per set"), Info.Targets.Num(), 3))
	{
		return true;
	}

	const FString Name = Clover->GetActorNameOrLabel();
	TestEqual(TEXT("A target is named by its actor, with how far the actor stands from where the target is stored"),
		Info.Targets[0].Selection, FString::Printf(TEXT("%s (actor 2.00 m from its stored location), 1.0 m, priority 0.35"), *Name));
	TestEqual(TEXT("Under 1 cm away, the distance is left out"), Info.Targets[1].Selection, FString::Printf(TEXT("%s, 3.0 m, priority 0.35"), *Name));
	TestEqual(TEXT("The nearest target out of range is named too, so an actor moved next to the creature without Update Location shows"),
		Info.Targets[2].Selection, FString::Printf(TEXT("NoneInRange, nearest %s (actor 2.00 m from its stored location), 25.0 m"), *Name));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentDebugTest_SurvivesSerialization, EcoSimTests::FTestBase, "EcoSim.Agents.Debug.SurvivesSerialization", EcoSimTests::TestFlags)

bool FEcoAgentDebugTest_SurvivesSerialization::RunTest(const FString& Parameters)
{
	// No field has its default value, so one that the serializer leaves out comes back different.
	FEcoAgentDebugInfo Info;
	Info.Needs = { { .Name = TEXT("Need.Thirst"), .Value = 0.4f, .Urgency = 0.6f } };
	Info.Goals = { { .Name = TEXT("Goal.Drink"), .NeedName = TEXT("Need.Thirst"), .Urgency = 0.6f, .Weight = 10.f, .Inertia = 1.25f, .Discouragement = 0.5f, .Score = 3.75f, .bIsUrgencyHeld = true, .bIsCurrent = true, .bIsMet = true, .Planning = TEXT("plan found") } };
	Info.SecondsToNextEvaluation = 0.3;
	Info.PlanGoal = TEXT("Goal.Drink");
	Info.PlanCost = 2.63f;
	Info.TiedGoals = TEXT("Goal.Eat, cost 3.20");
	Info.PlanSteps = { { .Name = TEXT("GoToWater"), .Cost = TEXT("1.63 (1.00 + 0.63)") }, { .Name = TEXT("Drink"), .Cost = TEXT("1.00") } };
	Info.CurrentStep = 1;
	Info.PlanComparison = TEXT("cost left 1.63; still the cheapest way");
	Info.OtherPlan = TEXT("Graze");
	Info.OtherActions = { { .Name = TEXT("GoHome"), .Cost = TEXT("no target") } };
	Info.NoPlanReason = TEXT("no goal scores above 0");
	Info.SenseRange = 1500.f;
	Info.Targets = { { .Kinds = TEXT("Target.Plant"), .bLookedFor = true, .bChosen = true, .Selection = TEXT("Clover_3, 4.2 m"), .bPlanHoldsSelection = true, .PlanTarget = TEXT("(removed)"), .bIsAtTarget = true,
		.SwitchedFrom = TEXT("Clover_4 (priority 0.35)"), .SwitchedTo = TEXT("Clover_7 (priority 0.8)"), .SwitchReason = TEXT("more than 1.5 times as good"), .SecondsSinceSwitch = 2.5 } };
	Info.bRetryingSelection = true;
	Info.FailureMemorySeconds = 45.f;
	Info.FailedTargets = { { .Target = TEXT("Clover_4"), .Action = TEXT("GoToFood"), .Reason = TEXT("NoPath"), .SecondsSinceFailure = 8.5 } };
	Info.FailedActions = { { .Action = TEXT("Eat"), .Reason = TEXT("NeedNotRelieved"), .SecondsSinceFailure = 5.5 } };
	Info.FailedGoal = TEXT("Goal.Eat");
	Info.FailedAction = TEXT("GoToFood");
	Info.FailureReason = TEXT("Stuck");
	Info.SecondsSinceFailure = 12.5;
	Info.StoppedGoal = TEXT("Goal.Drink");
	Info.StoppedAction = TEXT("GoToWater");
	Info.StopReason = TEXT("the target of Drink no longer exists");
	Info.SecondsSinceStopped = 3.5;
	Info.ChangedPlanGoal = TEXT("Goal.Eat");
	Info.ChangedPlanFrom = TEXT("GoToFood, Eat (cost left 3.00)");
	Info.ChangedPlanTo = TEXT("Graze (cost 1.90)");
	Info.ChangedPlanReason = TEXT("cheaper by more than 0.5");
	Info.SecondsSinceChangedPlan = 4.5;
	Info.MoveId = 12;
	Info.MoveStatus = TEXT("Failed, Stuck");

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Writer << Info;
	FEcoAgentDebugInfo Copy;
	FMemoryReader Reader(Bytes);
	Reader << Copy;

	// A networked viewer is sent what was collected, so both must match.
	TestTrue(TEXT("Every field comes back as it was written"), Copy == Info);
	return true;
}

#endif
