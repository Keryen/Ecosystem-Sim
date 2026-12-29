// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoGoalSelection.h"
#include "EcoNeedState.h"
#include "EcoPlanExecution.h"
#include "EcoPlanExecutionTestHelpers.h"
#include "EcoPlanTypes.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	using EcoSimTests::GetPlanStatus;
	using EcoSimTests::GetTestTargets;
	using EcoSimTests::MakeActionCosting;
	using EcoSimTests::MakeActionMaking;
	using EcoSimTests::MakeCreatureChoosingGoal;
	using EcoSimTests::MakeGoal;

	/** Why Goal was not searched at the agent's last re-score; None if it was searched or not reached. */
	EEcoGoalSkip GetSkip(const FEcoAgentState& State, const int32 Goal)
	{
		const FEcoGoalScore* const Score = State.LastEvaluation.Ranked.FindByPredicate([Goal](const FEcoGoalScore& Entry) { return Entry.Goal == Goal; });
		return Score ? Score->Skip : EEcoGoalSkip::None;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_GoalWithoutPlanFallsThrough, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.GoalWithoutPlanFallsThrough", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_GoalWithoutPlanFallsThrough::RunTest(const FString& Parameters)
{
	ExpectGoalNoPlanCanReach();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 2.f), MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Calls, TAG_ExecutionTest_Hydrated, 1) });
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());

	TestEqual(TEXT("Nothing makes Fed true, so the creature follows a plan for the next-ranked goal"), Rabbit.RunningPlan.Goal, 1);
	TestTrue(TEXT("That plan is running"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Running);
	TestEqual(TEXT("And that goal is the one the creature pursues, so it gets the inertia bonus"), Rabbit.GoalMemory.CurrentGoal, 1);
	TestEqual(TEXT("Having no plan is not a failure: the goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 0.0, Rabbit.Definitions.GoalSelection), 1.f);
	TestTrue(TEXT("Searched now, not skipped"), GetSkip(Rabbit, 0) == EEcoGoalSkip::None);
	TestTrue(TEXT("The debugger can tell it had no plan"), GetPlanStatus(Rabbit, 0) == TOptional(EEcoPlanSearchStatus::NoPlan));
	TestTrue(TEXT("And that the next goal had one"), GetPlanStatus(Rabbit, 1) == TOptional(EEcoPlanSearchStatus::Found));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_NoGoalWhenNoScoringGoalHasAPlan, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.NoGoalWhenNoScoringGoalHasAPlan", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_NoGoalWhenNoScoringGoalHasAPlan::RunTest(const FString& Parameters)
{
	ExpectGoalNoPlanCanReach();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f), MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Calls, TAG_ExecutionTest_Hydrated, 1) }, FGameplayTagContainer(TAG_ExecutionTest_Hydrated));
	// Its last plan, which made Hydrated true, has finished.
	Rabbit.RunningPlan.Goal = 1;
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());

	TestEqual(TEXT("The only goal scoring above 0 has no plan, so the creature pursues no goal"), Rabbit.GoalMemory.CurrentGoal, INDEX_NONE);
	TestEqual(TEXT("It follows no plan"), Rabbit.RunningPlan.Goal, INDEX_NONE);
	TestTrue(TEXT("And runs nothing"), Rabbit.RunningPlan.Cursor.GetProgress() != EEcoPlanProgress::Running);
	TestEqual(TEXT("Having no plan is not a failure: the goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 0.0, Rabbit.Definitions.GoalSelection), 1.f);
	TestTrue(TEXT("The debugger can tell it had no plan"), GetPlanStatus(Rabbit, 0) == TOptional(EEcoPlanSearchStatus::NoPlan));
	TestEqual(TEXT("Both goals were scored"), Rabbit.LastEvaluation.Ranked.Num(), 2);
	TestFalse(TEXT("The met goal below it scores 0, so it is never planned"), GetPlanStatus(Rabbit, 1).IsSet());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_EmptyPlanCountsAsMet, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.EmptyPlanCountsAsMet", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_EmptyPlanCountsAsMet::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	FEcoGoalDefinition Fallback;
	Fallback.Weight = 0.2f;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ Fallback }, { MakeActionMaking(Calls, TAG_ExecutionTest_Hydrated, 1) });
	const double NextEvaluationTime = Rabbit.NextEvaluationTime;
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());

	TestEqual(TEXT("A fallback with nothing to do is still the creature's goal"), Rabbit.GoalMemory.CurrentGoal, 0);
	TestEqual(TEXT("Its plan serves that goal"), Rabbit.RunningPlan.Goal, 0);
	TestTrue(TEXT("The plan is empty, so it has already completed"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed);
	TestEqual(TEXT("No action runs"), Calls.Starts, 0);
	TestEqual(TEXT("It is not a failure: the goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 0.0, Rabbit.Definitions.GoalSelection), 1.f);
	TestEqual(TEXT("And no re-score is asked for, so the creature waits for its timer instead of re-planning every frame"), Rabbit.NextEvaluationTime, NextEvaluationTime);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_RunningPlanKeptWhileItsGoalLeads, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.RunningPlanKeptWhileItsGoalLeads", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_RunningPlanKeptWhileItsGoalLeads::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());

	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());

	TestTrue(TEXT("The goal still leads, so its running Drink is neither ended nor restarted"), Drink.Starts == 1 && Drink.Ends == 0);
	TestTrue(TEXT("The plan keeps running"), Rabbit.RunningPlan.Goal == 0 && Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Running);
	TestFalse(TEXT("And the goal is not planned again"), GetPlanStatus(Rabbit, 0).IsSet());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_BetterGoalAbortsRunningAction, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.BetterGoalAbortsRunningAction", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_BetterGoalAbortsRunningAction::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 2.f) },
		{ MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10), MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 10) }, FGameplayTagContainer(TAG_ExecutionTest_Fed));
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Fed), false);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());

	TestEqual(TEXT("Fed turned false, so the better-ranked Eat goal has a plan and the running Drink ends once"), Drink.Ends, 1);
	TestTrue(TEXT("As aborted"), Drink.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("While its instance data still existed"), Drink.bHadInstanceDataAtEnd);
	TestFalse(TEXT("Then the data is dropped"), Rabbit.RunningPlan.InstanceData.IsValid());
	TestEqual(TEXT("The creature follows the Eat goal's plan"), Rabbit.RunningPlan.Goal, 1);
	TestFalse(TEXT("Whose first action has not started yet"), Rabbit.RunningPlan.bActionStarted);
	TestEqual(TEXT("An abort is not a failure: the Drink goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 1.0, Rabbit.Definitions.GoalSelection), 1.f);

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
	TestEqual(TEXT("The next tick starts Eat"), Eat.Starts, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_GoalWithoutPlanDoesNotInterrupt, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.GoalWithoutPlanDoesNotInterrupt", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_GoalWithoutPlanDoesNotInterrupt::RunTest(const FString& Parameters)
{
	ExpectGoalNoPlanCanReach();
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 20.f) }, { MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());

	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());

	TestTrue(TEXT("The Fed goal ranks first"), Rabbit.LastEvaluation.Ranked[0].Goal == 1);
	TestTrue(TEXT("Its facts have not changed, so it still has no plan"), GetPlanStatus(Rabbit, 1) == TOptional(EEcoPlanSearchStatus::NoPlan));
	TestTrue(TEXT("So the running Drink is neither ended nor restarted"), Drink.Starts == 1 && Drink.Ends == 0);
	TestEqual(TEXT("And the Drink goal stays the one pursued"), Rabbit.GoalMemory.CurrentGoal, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_GoalWithoutPlanInterruptsOnceItsFactsChange, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.GoalWithoutPlanInterruptsOnceItsFactsChange", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_GoalWithoutPlanInterruptsOnceItsFactsChange::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	TInstancedStruct<FEcoAction> EatAction = MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 10);
	EatAction.GetMutable().PreconditionsTrue.AddTag(TAG_ExecutionTest_KnowsFood);
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 2.f) },
		{ MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10), MoveTemp(EatAction) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());
	TestEqual(TEXT("The rabbit knows no food, so the Fed goal has no plan and it drinks"), Rabbit.RunningPlan.Goal, 0);

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_KnowsFood), true);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());

	TestTrue(TEXT("It sees food while drinking, so the Fed goal is searched again and has a plan"), GetPlanStatus(Rabbit, 1) == TOptional(EEcoPlanSearchStatus::Found));
	TestTrue(TEXT("Which interrupts the Drink at once"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestEqual(TEXT("The creature follows the Fed goal's plan"), Rabbit.RunningPlan.Goal, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_GoalDroppingToZeroAbortsRunningAction,EcoSimTests::FTestBase, "EcoSim.Actions.Execution.GoalDroppingToZeroAbortsRunningAction", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_GoalDroppingToZeroAbortsRunningAction::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated), true);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());

	TestTrue(TEXT("Hydrated became true another way, so the goal is met and its running Drink is aborted"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestEqual(TEXT("The creature pursues no goal"), Rabbit.GoalMemory.CurrentGoal, INDEX_NONE);
	TestTrue(TEXT("And follows no plan"), Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.RunningPlan.Cursor.GetProgress() != EEcoPlanProgress::Running);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ANearTieGoesToTheCheaperPlan, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ANearTieGoesToTheCheaperPlan", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ANearTieGoesToTheCheaperPlan::RunTest(const FString& Parameters)
{
	// Follows the first plan of an agent whose goal 0 scores 1 and whose goal 1 scores SecondScore.
	FEcoTestActionCalls Calls;
	FEcoPlanScratch Scratch;
	const auto Choose = [&Calls, &Scratch](const float SecondScore, const float FirstCost, const float SecondCost, const float Margin)
	{
		FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f), MakeGoal(TAG_ExecutionTest_Hydrated, SecondScore) },
			{ MakeActionCosting(Calls, TAG_ExecutionTest_Fed, FirstCost), MakeActionCosting(Calls, TAG_ExecutionTest_Hydrated, SecondCost) });
		Rabbit.Definitions.GoalSelection.NearTieMargin = Margin;

		// Goals without a need are all equally urgent, so this shows whose urgency the plan holds.
		Rabbit.LastEvaluation.Ranked[1].Urgency = 0.5f;
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
		return Rabbit;
	};
	const float Default = FEcoGoalSelectionSettings().NearTieMargin;

	FEcoAgentState Rabbit = Choose(0.95f, 5.f, 1.f, Default);
	TestTrue(TEXT("Scoring almost the same, the goal with the cheaper plan is followed"), Rabbit.RunningPlan.Goal == 1 && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1);
	TestEqual(TEXT("It is the one the agent pursues"), Rabbit.GoalMemory.CurrentGoal, 1);
	TestEqual(TEXT("Its own urgency is held"), Rabbit.RunningPlan.HeldUrgency, 0.5f);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());
	TestEqual(TEXT("And its inertia keeps it at the next re-score"), Rabbit.RunningPlan.Goal, 1);
	const auto HasTiedGoal = [](const FEcoAgentState& State, const int32 Goal, const float Cost, const EEcoTieLoss Loss)
	{
		const TArray<FEcoTiedGoal>& Tied = State.RunningPlan.TiedGoals;
		return Tied.Num() == 1 && Tied[0].Goal == Goal && Tied[0].Cost == Cost && Tied[0].Loss == Loss;
	};
	TestTrue(TEXT("While it goes on, the debugger can tell which goal it tied with, what that one's plan cost and why it lost"), HasTiedGoal(Rabbit, 0, 5.f, EEcoTieLoss::CostsMore));
	Rabbit.LastEvaluation.Ranked = { { .Goal = 0, .Score = 5.f } };
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 2.0, nullptr, GetTestTargets());
	TestTrue(TEXT("A new plan that tied with none does not keep the old one's"), Rabbit.RunningPlan.Goal == 0 && Rabbit.RunningPlan.TiedGoals.IsEmpty());

	FEcoAgentState BestWins = Choose(0.95f, 1.f, 5.f, Default);
	TestEqual(TEXT("The best goal is followed when its plan is the cheaper one"), BestWins.RunningPlan.Goal, 0);
	TestTrue(TEXT("The debugger can tell that this was a tie too"), HasTiedGoal(BestWins, 1, 5.f, EEcoTieLoss::CostsMore));
	EcoPlanExecution::Abort(BestWins, 0.0, nullptr);
	TestTrue(TEXT("Until the plan is dropped"), BestWins.RunningPlan.TiedGoals.IsEmpty());
	const FEcoAgentState SameCost = Choose(0.95f, 1.f, 1.f, Default);
	TestTrue(TEXT("And when both cost the same, as the other ranks lower"), SameCost.RunningPlan.Goal == 0 && HasTiedGoal(SameCost, 1, 1.f, EEcoTieLoss::RanksLower));

	const FEcoAgentState Behind = Choose(0.85f, 5.f, 1.f, Default);
	TestEqual(TEXT("A goal clearly ahead is followed whatever it costs"), Behind.RunningPlan.Goal, 0);
	TestFalse(TEXT("And the other is not even planned"), GetPlanStatus(Behind, 1).IsSet());
	TestEqual(TEXT("A wider margin ties them"), Choose(0.85f, 5.f, 1.f, 0.18f).RunningPlan.Goal, 1);
	TestEqual(TEXT("A margin of 0 compares nothing, even between equal scores"), Choose(1.f, 5.f, 1.f, 0.f).RunningPlan.Goal, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_TiesAreMeasuredFromTheBestGoalWithAPlan, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.TiesAreMeasuredFromTheBestGoalWithAPlan", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_TiesAreMeasuredFromTheBestGoalWithAPlan::RunTest(const FString& Parameters)
{
	ExpectGoalNoPlanCanReach();
	// Nothing makes Never or Thirsty true. The last goal scores within a tenth of the second, but not of the first.
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal(
		{ MakeGoal(TAG_ExecutionTest_Never, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 0.92f), MakeGoal(TAG_ExecutionTest_Thirsty, 0.9f), MakeGoal(TAG_ExecutionTest_Hydrated, 0.85f) },
		{ MakeActionCosting(Calls, TAG_ExecutionTest_Fed, 5.f), MakeActionCosting(Calls, TAG_ExecutionTest_Hydrated, 1.f) });
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());

	TestTrue(TEXT("Neither the best goal nor a tied one has to have a plan"), GetPlanStatus(Rabbit, 0) == TOptional(EEcoPlanSearchStatus::NoPlan) && GetPlanStatus(Rabbit, 2) == TOptional(EEcoPlanSearchStatus::NoPlan));
	TestEqual(TEXT("The goal tied with the best one that has a plan is followed"), Rabbit.RunningPlan.Goal, 3);

	// Each goal scores within a tenth of the one before it, and has a cheaper plan.
	FEcoAgentState InARow = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Never, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 0.92f), MakeGoal(TAG_ExecutionTest_Hydrated, 0.84f) },
		{ MakeActionCosting(Calls, TAG_ExecutionTest_Never, 5.f), MakeActionCosting(Calls, TAG_ExecutionTest_Fed, 4.f), MakeActionCosting(Calls, TAG_ExecutionTest_Hydrated, 1.f) });
	FEcoAgentState AllTied = InARow;
	EcoPlanExecution::UpdatePlan(InARow, Scratch, 0.0, nullptr, GetTestTargets());
	TestEqual(TEXT("A goal that ties only with a tied one is not"), InARow.RunningPlan.Goal, 1);

	AllTied.Definitions.GoalSelection.NearTieMargin = 0.18f;
	EcoPlanExecution::UpdatePlan(AllTied, Scratch, 0.0, nullptr, GetTestTargets());
	const TArray<FEcoTiedGoal>& Tied = AllTied.RunningPlan.TiedGoals;
	TestTrue(TEXT("Of three tied goals, the debugger can tell both that lost, the best first"),
		AllTied.RunningPlan.Goal == 2 && Tied.Num() == 2 && Tied[0].Goal == 0 && Tied[0].Cost == 5.f && Tied[1].Goal == 1 && Tied[1].Cost == 4.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AnAgentLeavingItsPlanComparesTheGoalsAboveIt, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AnAgentLeavingItsPlanComparesTheGoalsAboveIt", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AnAgentLeavingItsPlanComparesTheGoalsAboveIt::RunTest(const FString& Parameters)
{
	// The agent rests until two other goals become urgent, at 2 and 1.9. They tie, and the second's plan is cheaper.
	FEcoTestActionCalls Calls;
	FEcoPlanScratch Scratch;
	const auto Interrupt = [&Calls, &Scratch](const float RestWeight, const bool bRestIsMet)
	{
		FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 2.f), MakeGoal(TAG_ExecutionTest_Hydrated, 1.9f), MakeGoal(TAG_ExecutionTest_Never, RestWeight) },
			{ MakeActionCosting(Calls, TAG_ExecutionTest_Fed, 5.f), MakeActionCosting(Calls, TAG_ExecutionTest_Hydrated, 1.f), MakeActionMaking(Calls, TAG_ExecutionTest_Never, 10) },
			FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{ TAG_ExecutionTest_Fed, TAG_ExecutionTest_Hydrated }));
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
		EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());

		const FEcoFactRegistry& Registry = Rabbit.Planning.Registry;
		Rabbit.Planning.Facts.Set(Registry.Find(TAG_ExecutionTest_Fed), false);
		Rabbit.Planning.Facts.Set(Registry.Find(TAG_ExecutionTest_Hydrated), false);
		Rabbit.Planning.Facts.Set(Registry.Find(TAG_ExecutionTest_Never), bRestIsMet);
		EcoGoals::UpdateIfDue(Rabbit, 1.0);
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());
		return Rabbit;
	};

	TestEqual(TEXT("Leaving its plan for a better goal, the agent takes the cheaper of the tied ones"), Interrupt(0.2f, false).RunningPlan.Goal, 1);

	// With its inertia, the running plan's goal scores 1.95, which is between the two.
	const FEcoAgentState Between = Interrupt(1.56f, false);
	TestEqual(TEXT("A goal below the running plan's does not take its place, though it ties with the best"), Between.RunningPlan.Goal, 0);
	TestFalse(TEXT("And is not even planned"), GetPlanStatus(Between, 1).IsSet());
	TestEqual(TEXT("Once the plan's goal is met, it holds back no other"), Interrupt(1.56f, true).RunningPlan.Goal, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_FailedGoalWaitsOneIntervalBeforeRetry, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.FailedGoalWaitsOneIntervalBeforeRetry", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_FailedGoalWaitsOneIntervalBeforeRetry::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 1, true) });
	// Shorter than the default, so a retry that waits for the default time comes too late.
	Rabbit.Definitions.GoalSelection.EvaluationSeconds = 0.2f;
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.1, 0.1f, nullptr, GetTestTargets());

	EcoGoals::UpdateIfDue(Rabbit, 0.1);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.1, nullptr, GetTestTargets());
	TestFalse(TEXT("The goal that just failed is not planned again at the re-score its failure asked for"), GetPlanStatus(Rabbit, 0).IsSet());
	TestTrue(TEXT("The debugger can tell it waits to retry"), GetSkip(Rabbit, 0) == EEcoGoalSkip::WaitingToRetry);
	TestEqual(TEXT("With no other way to it, it is discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 0.1, Rabbit.Definitions.GoalSelection), Rabbit.Definitions.GoalSelection.FailureDiscouragement);
	TestEqual(TEXT("With nothing else to pursue, the creature idles"), Rabbit.GoalMemory.CurrentGoal, INDEX_NONE);

	EcoPlanExecution::Tick(Rabbit, 0.2, 0.1f, nullptr, GetTestTargets());
	TestEqual(TEXT("So the failing action does not start again every frame"), Drink.Starts, 1);

	const double NextEvaluationTime = Rabbit.NextEvaluationTime;
	EcoGoals::UpdateIfDue(Rabbit, NextEvaluationTime);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, NextEvaluationTime, nullptr, GetTestTargets());
	TestTrue(TEXT("At the next regular re-score, one interval later, the goal is planned again"), GetPlanStatus(Rabbit, 0) == TOptional(EEcoPlanSearchStatus::Found));
	TestTrue(TEXT("And the new plan runs"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Running);
	TestEqual(TEXT("The failure stays on record for the debugger after the new plan starts"), Rabbit.GoalMemory.LastPlanFailure.Reason, FName(TEXT("TestFailure")));

	const double SecondFailureTime = NextEvaluationTime + 0.1;
	EcoPlanExecution::Tick(Rabbit, NextEvaluationTime, 0.1f, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, SecondFailureTime, 0.1f, nullptr, GetTestTargets());
	EcoGoals::UpdateIfDue(Rabbit, SecondFailureTime);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, SecondFailureTime, nullptr, GetTestTargets());
	TestTrue(TEXT("Failing again while still discouraged makes it wait again"), GetSkip(Rabbit, 0) == EEcoGoalSkip::WaitingToRetry);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AnInterruptedActionIsPlannedAgainAtOnce, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AnInterruptedActionIsPlannedAgainAtOnce", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AnInterruptedActionIsPlannedAgainAtOnce::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	TInstancedStruct<FEcoAction> Interrupted = MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 1);
	Interrupted.GetMutable<FEcoTestAction>().bIsInterrupted = true;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { Interrupted });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.1, 0.1f, nullptr, GetTestTargets());

	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("The action ends as aborted"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("The plan is stopped, for the action's reason"), Stopped.Goal == 0 && Stopped.Action == 0 && Stopped.InterruptReason == TEXT("TestFailure") && Stopped.Time == 0.1);
	TestTrue(TEXT("Nothing counts as failed"), Rabbit.GoalMemory.LastPlanFailure.Goal == INDEX_NONE && Rabbit.FailedActions.IsEmpty());

	EcoGoals::UpdateIfDue(Rabbit, 0.1);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.1, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.2, 0.1f, nullptr, GetTestTargets());
	TestEqual(TEXT("The same action starts again"), Drink.Starts, 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_HeldBackGoalSaysWhy, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.HeldBackGoalSaysWhy", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_HeldBackGoalSaysWhy::RunTest(const FString& Parameters)
{
	// Fed (weight 20) fails as its Chase starts. Hydrated (weight 1) has a long Drink.
	FEcoTestActionCalls Chase;
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 20.f), MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Chase, TAG_ExecutionTest_Fed, 0, true), MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 100) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());
	EcoGoals::UpdateIfDue(Rabbit, 0.1);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.1, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.1, 0.1f, nullptr, GetTestTargets());

	// Fed no longer waits to retry but is still discouraged. It outranks the Drink's goal, at about 2.6 against 1.25.
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());

	TestTrue(TEXT("Fed ranks first"), Rabbit.LastEvaluation.Ranked[0].Goal == 0);
	TestTrue(TEXT("But is held back from interrupting the Drink, and the debugger can tell"), GetSkip(Rabbit, 0) == EEcoGoalSkip::HeldBackWhileBusy);
	TestFalse(TEXT("So it is not searched"), GetPlanStatus(Rabbit, 0).IsSet());
	TestTrue(TEXT("And the Drink runs on"), Drink.Starts == 1 && Drink.Ends == 0);
	return true;
}

namespace
{
	/** Adds a need at Value, and a goal of weight 1 that is driven by it and requires its satisfied fact. */
	void AddNeedWithGoal(FEcoAgentState& State, const FGameplayTag Need, const FGameplayTag SatisfiedFact, const float Value)
	{
		FEcoNeedDefinition& Definition = State.Definitions.Needs.AddDefaulted_GetRef();
		Definition.Tag = Need;
		Definition.StartingValue = Value;
		Definition.SatisfiedFact = SatisfiedFact;
		Definition.SatisfiedThreshold = 0.4f;
		State.Needs.Add({ Need, Definition.MakeState(0.0) });
		State.Definitions.Goals.Add_GetRef(MakeGoal(SatisfiedFact, 1.f)).Need = Need;
	}

	/**
	 * An agent whose goal 0 is driven by thirst, at Thirst, with a Drink of three ticks that makes Hydrated true.
	 * Its planning data is not built yet.
	 */
	FEcoAgentState MakeThirstyCreature(FEcoTestActionCalls& Drink, const float Thirst)
	{
		FEcoAgentState Rabbit;
		Rabbit.Definitions.Actions.Add(MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 3));
		AddNeedWithGoal(Rabbit, TAG_ExecutionTest_Thirst, TAG_ExecutionTest_Hydrated, Thirst);
		return Rabbit;
	}

	/** Builds the planning data, chooses the goal at time 0 and runs the first action of the plan for one tick. */
	void StartFirstPlan(FEcoAgentState& State, FEcoPlanScratch& Scratch)
	{
		State.Planning.Build(State.Definitions);
		EcoGoals::UpdateIfDue(State, 0.0);
		EcoPlanExecution::UpdatePlan(State, Scratch, 0.0, nullptr, GetTestTargets());
		EcoPlanExecution::Tick(State, 0.0, 0.1f, nullptr, GetTestTargets());
		EcoPlanExecution::Tick(State, 0.5, 0.1f, nullptr, GetTestTargets());
	}

	/** Re-scores the agent's goals at Now and updates its plan. */
	void Rescore(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now)
	{
		EcoGoals::RequestEvaluation(State, Now);
		EcoGoals::UpdateIfDue(State, Now);
		EcoPlanExecution::UpdatePlan(State, Scratch, Now, nullptr, GetTestTargets());
	}

	/** The entry of Goal in the agent's last evaluation. */
	const FEcoGoalScore& GetScore(const FEcoAgentState& State, const int32 Goal)
	{
		return *State.LastEvaluation.Ranked.FindByPredicate([Goal](const FEcoGoalScore& Score) { return Score.Goal == Goal; });
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ActionRelievingItsNeedEarlyStillFinishes, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ActionRelievingItsNeedEarlyStillFinishes", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ActionRelievingItsNeedEarlyStillFinishes::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeThirstyCreature(Drink, 0.8f);
	FEcoPlanScratch Scratch;
	StartFirstPlan(Rabbit, Scratch);

	// The Drink lowers thirst while it runs, and reaches 0 two ticks before it ends.
	Rabbit.FindNeed(TAG_ExecutionTest_Thirst)->Reduce(1.f, 1.0);
	Rescore(Rabbit, Scratch, 1.0);
	TestTrue(TEXT("Thirst is 0 but the goal is not met yet, so its urgency is held where it was when the plan was made"),
		GetScore(Rabbit, 0).Urgency == 0.8f && GetScore(Rabbit, 0).bIsUrgencyHeld && !GetScore(Rabbit, 0).bIsMet);
	TestEqual(TEXT("So the running Drink is not aborted"), Drink.Ends, 0);

	EcoPlanExecution::Tick(Rabbit, 1.1, 0.1f, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 1.2, 0.1f, nullptr, GetTestTargets());
	TestTrue(TEXT("It finishes and succeeds"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Succeeded);
	TestTrue(TEXT("And Hydrated turns true"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_HeldUrgencyRisesWithItsNeed, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.HeldUrgencyRisesWithItsNeed", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_HeldUrgencyRisesWithItsNeed::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	FEcoAgentState Rabbit = MakeThirstyCreature(Drink, 0.5f);
	AddNeedWithGoal(Rabbit, TAG_ExecutionTest_Hunger, TAG_ExecutionTest_Fed, 0.4f);
	Rabbit.Definitions.Actions.Add(MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 3));
	FEcoPlanScratch Scratch;
	StartFirstPlan(Rabbit, Scratch);

	// Both needs grow while the plan runs, as on a long walk to the water. Then the Drink lowers thirst.
	Rabbit.FindNeed(TAG_ExecutionTest_Thirst)->Reduce(-0.3f, 1.0);
	Rabbit.FindNeed(TAG_ExecutionTest_Hunger)->Reduce(-0.3f, 1.0);
	Rescore(Rabbit, Scratch, 1.0);
	Rabbit.FindNeed(TAG_ExecutionTest_Thirst)->Reduce(0.7f, 2.0);
	Rescore(Rabbit, Scratch, 2.0);

	TestTrue(TEXT("The urgency held is the highest since the plan was made, not the one it was made with"), GetScore(Rabbit, 0).bIsUrgencyHeld && GetScore(Rabbit, 0).Urgency >= 0.8f);
	TestTrue(TEXT("So hunger, which grew as much but was never more urgent, does not interrupt the Drink"), Drink.Ends == 0 && Rabbit.RunningPlan.Goal == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_MoreUrgentNeedInterruptsRelief, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.MoreUrgentNeedInterruptsRelief", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_MoreUrgentNeedInterruptsRelief::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	FEcoAgentState Rabbit = MakeThirstyCreature(Drink, 0.6f);
	AddNeedWithGoal(Rabbit, TAG_ExecutionTest_Hunger, TAG_ExecutionTest_Fed, 0.5f);
	Rabbit.Definitions.Actions.Add(MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 3));
	FEcoPlanScratch Scratch;
	StartFirstPlan(Rabbit, Scratch);

	Rabbit.FindNeed(TAG_ExecutionTest_Thirst)->Reduce(0.5f, 1.0);
	Rabbit.FindNeed(TAG_ExecutionTest_Hunger)->Reduce(-0.5f, 1.0);
	Rescore(Rabbit, Scratch, 1.0);
	TestTrue(TEXT("Hunger at 1 beats thirst held at 0.6 with its inertia, so it interrupts the Drink"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted && Rabbit.RunningPlan.Goal == 1);

	Rescore(Rabbit, Scratch, 1.5);
	TestTrue(TEXT("Its plan gone, the thirst goal is scored by its need again"), GetScore(Rabbit, 0).Urgency < 0.2f && !GetScore(Rabbit, 0).bIsUrgencyHeld);
	return true;
}

#endif
