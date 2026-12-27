// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoFakeLocomotion.h"
#include "EcoPlanExecution.h"
#include "EcoSimTests.h"
#include "EcoTargetTestHelpers.h"
#include "EcoTestAction.h"
#include "Misc/AutomationTest.h"
#include "Targets/EcoTargetList.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	using EcoSimTests::GetHeldTarget;
	using EcoSimTests::MakeActionFor;
	using EcoSimTests::MakeAgentWithFallback;
	using EcoSimTests::MakeCreatureAtOrigin;
	using EcoSimTests::MakePlanningCreature;
	using EcoSimTests::MakePlantAt;
	using EcoSimTests::MakePondAt;
	using EcoSimTests::MakeWayTo;
	using EcoSimTests::RunRescore;
	using EcoSimTests::RunTargetFrames;

	/** An action that would make Fact true where the agent stands, but fails at its first tick and blames no target. */
	FEcoTestAction MakeBroken(FEcoTestActionCalls& Calls, const FGameplayTag Fact, const float Cost)
	{
		FEcoTestAction Broken = MakeActionFor(Calls, Fact, 1, false);
		Broken.bFails = true;
		Broken.Cost = Cost;
		return Broken;
	}

	/** An action that makes Fact true where the agent stands, after TicksToFinish ticks. */
	FEcoTestAction MakeWorking(FEcoTestActionCalls& Calls, const FGameplayTag Fact, const float Cost, const int32 TicksToFinish)
	{
		FEcoTestAction Working = MakeActionFor(Calls, Fact, TicksToFinish, false);
		Working.Cost = Cost;
		return Working;
	}

	/** True if entry Index of the plan's tied goals is Goal, and it lost because of Loss. */
	bool HasLoser(const FEcoAgentState& State, const int32 Index, const int32 Goal, const EEcoTieLoss Loss)
	{
		const TArray<FEcoTiedGoal>& Tied = State.RunningPlan.TiedGoals;
		return Tied.IsValidIndex(Index) && Tied[Index].Goal == Goal && Tied[Index].Loss == Loss;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_AnotherWayIsTriedAtOnce, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.AnotherWayIsTriedAtOnce", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_AnotherWayIsTriedAtOnce::RunTest(const FString& Parameters)
{
	const FEcoTargetList Targets;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Works;
	FEcoTestActionCalls Fails;
	FEcoTestActionCalls Fallback;

	// The broken way is second in the agent's list, and the cheaper one.
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeWorking(Works, TAG_TargetTest_KnowsFood, 50.f, 1), MakeBroken(Fails, TAG_TargetTest_KnowsFood, 1.f) }, Fallback);
	const FEcoFactId KnowsFood = Rabbit.Planning.Registry.Find(TAG_TargetTest_KnowsFood);

	RunTargetFrames(Rabbit, Targets, 0, 4);
	TestTrue(TEXT("The cheap way fails once and the dear one starts, with no fallback in between"), Fails.Starts == 1 && Works.Starts == 1 && Fallback.Starts == 0);
	TestTrue(TEXT("The action is remembered with its reason and time"),
		Rabbit.FailedActions.Num() == 1 && Rabbit.FailedActions[0].Action == 1 && Rabbit.FailedActions[0].Reason == TEXT("TestFailure") && Rabbit.FailedActions[0].Time == 0.2);

	// The goal is wanted again at 45 s, while the failure is remembered, and at 90 s, once it is forgotten.
	RunTargetFrames(Rabbit, Targets, 4, 450);
	Rabbit.Planning.Facts.Set(KnowsFood, false);
	RunTargetFrames(Rabbit, Targets, 450, 900);
	TestTrue(TEXT("While it is remembered, the way that works comes first"), Fails.Starts == 1 && Works.Starts == 2);
	Rabbit.Planning.Facts.Set(KnowsFood, false);
	RunTargetFrames(Rabbit, Targets, 900, 1000);
	TestTrue(TEXT("Once forgotten, the cheap way is tried again, and then the other"), Fails.Starts == 2 && Works.Starts == 3);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_EveryWayIsTriedBeforeTheHoldBack, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.EveryWayIsTriedBeforeTheHoldBack", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_EveryWayIsTriedBeforeTheHoldBack::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Cheap;
	FEcoTestActionCalls Dear;
	FEcoTestActionCalls Fallback;
	const auto Run = [&Legs, &Cheap, &Dear, &Fallback](const float FailureMemorySeconds, const int32 Frames)
	{
		Cheap = FEcoTestActionCalls();
		Dear = FEcoTestActionCalls();
		Fallback = FEcoTestActionCalls();
		FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBroken(Cheap, TAG_TargetTest_KnowsFood, 1.f), MakeBroken(Dear, TAG_TargetTest_KnowsFood, 2.f) }, Fallback);
		Rabbit.Definitions.FailureMemorySeconds = FailureMemorySeconds;
		RunTargetFrames(Rabbit, FEcoTargetList(), 0, Frames);
		return Rabbit.FailedActions.Num();
	};

	Run(60.f, 6);
	TestTrue(TEXT("Both ways are tried at once, then the fallback starts"), Cheap.Starts == 1 && Dear.Starts == 1 && Fallback.Starts == 1);
	Run(60.f, 300);
	TestTrue(TEXT("The goal is held back meanwhile"), Cheap.Starts == 1 && Dear.Starts == 1 && Fallback.Starts == 1);
	Run(60.f, 330);
	TestTrue(TEXT("Then the cheaper of the failed ways is tried again, and only that one"), Cheap.Starts == 2 && Dear.Starts == 1);

	const int32 Remembered = Run(0.f, 3);
	TestTrue(TEXT("With no memory, a failure is forgotten in the update in which it happens"), Cheap.Ends == 1 && Remembered == 0);
	Run(0.f, 200);
	TestTrue(TEXT("With no memory, the first failure holds the goal back"), Cheap.Starts == 1 && Dear.Starts == 0);

	// By the time the second way fails, the first failure is older than the memory.
	// If it were forgotten, the two ways would take turns.
	Run(0.15f, 200);
	TestTrue(TEXT("However short the memory, each way is tried once"), Cheap.Starts == 1 && Dear.Starts == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_AnInterruptedGoalHasNotBeenFailing, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.AnInterruptedGoalHasNotBeenFailing", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_AnInterruptedGoalHasNotBeenFailing::RunTest(const FString& Parameters)
{
	const FEcoTargetList Targets;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	// The more urgent goal comes up either during the way that works or in the frame in which the cheap way fails.
	for (const bool bOnTheWay : { true, false })
	{
		FEcoTestActionCalls Fails;
		FEcoTestActionCalls Works;
		FEcoTestActionCalls Wanders;
		FEcoTestActionCalls Drinks;

		// Food ranks before the fallback and after water, which takes 65 s.
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs,
			{ MakeBroken(Fails, TAG_TargetTest_Fed, 1.f), MakeWorking(Works, TAG_TargetTest_Fed, 50.f, 1000), MakeWorking(Wanders, TAG_TargetTest_Washed, 1.f, 10000), MakeWorking(Drinks, TAG_TargetTest_KnowsFood, 1.f, 650) },
			{ TAG_TargetTest_Fed, TAG_TargetTest_Washed, TAG_TargetTest_KnowsFood });
		Rabbit.Definitions.Goals[0].Weight = 10.f;
		Rabbit.Definitions.Goals[2].Weight = 100.f;
		const FEcoFactId KnowsFood = Rabbit.Planning.Registry.Find(TAG_TargetTest_KnowsFood);
		Rabbit.Planning.Facts.Set(KnowsFood, true);
		const int32 FrameOfThirst = bOnTheWay ? 50 : 2;
		RunTargetFrames(Rabbit, Targets, 0, FrameOfThirst);
		Rabbit.Planning.Facts.Set(KnowsFood, false);
		RunTargetFrames(Rabbit, Targets, FrameOfThirst, 100);
		const int32 WorksBefore = bOnTheWay ? 1 : 0;
		TestTrue(TEXT("The cheap way failed once, and the more urgent goal took over"), Fails.Ends == 1 && Works.Starts == WorksBefore && Works.Ends == WorksBefore && Drinks.Starts == 1);

		// The agent goes back to food after 65 s, when the first failure is forgotten.
		RunTargetFrames(Rabbit, Targets, 100, 750);
		TestTrue(TEXT("When the goal comes back and the cheap way fails again, the other way follows at once"), Fails.Starts == 2 && Works.Starts == WorksBefore + 1 && Wanders.Starts == 0);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_AGoalThatOnlyWaitsKeepsFailing, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.AGoalThatOnlyWaitsKeepsFailing", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_AGoalThatOnlyWaitsKeepsFailing::RunTest(const FString& Parameters)
{
	// The locomotion can never tell whether the plant is within reach, so each failure only makes the goal wait.
	const FVector Place(100.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(Place));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers = { { Place, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") } } };
	FEcoTestActionCalls Fails;
	FEcoTestActionCalls Eats;
	FEcoTestActionCalls Fallback;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBroken(Fails, TAG_TargetTest_KnowsFood, 1.f), MakeActionFor(Eats, TAG_TargetTest_KnowsFood, 1, true) }, Fallback);
	Rabbit.Definitions.FailureMemorySeconds = 2.f;

	RunTargetFrames(Rabbit, Targets, 0, 50);
	const int32 TriesAtFirst = Fails.Starts;
	RunTargetFrames(Rabbit, Targets, 50, 250);
	TestTrue(TEXT("It is tried again after each wait, for as long as the memory lasts"), TriesAtFirst >= 3 && Eats.Starts == 0);
	TestEqual(TEXT("Then it is held back, although the fallback ran between the tries"), Fails.Starts, TriesAtFirst);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_AFailureThatCanTellStartsTheTimeAgain, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.AFailureThatCanTellStartsTheTimeAgain", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_AFailureThatCanTellStartsTheTimeAgain::RunTest(const FString& Parameters)
{
	// The goal has been failing for 10 s, longer than the memory,
	// while the locomotion could not tell. Now it can, and a plant is blocked.
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 5, true);
	Eat.bFails = true;
	Eat.bBlamesTarget = true;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { Eat }, Fallback);
	Rabbit.Definitions.FailureMemorySeconds = 5.f;
	Rabbit.GoalMemory.RecordFailure(0, 0.0);
	Rabbit.GoalMemory.LiftDiscouragement(0);
	RunTargetFrames(Rabbit, Targets, 100, 108);
	TestTrue(TEXT("It goes to the next plant, and the time before no longer counts"), Calls.Starts == 2 && Calls.Ends == 1 && Rabbit.GoalMemory.GetSecondsFailing(0, 10.8) == 0.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_AFailureTheGoalCannotUseIsForgotten, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.AFailureTheGoalCannotUseIsForgotten", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_AFailureTheGoalCannotUseIsForgotten::RunTest(const FString& Parameters)
{
	// The agent washes for longer than Failure Memory Seconds, and the action that failed can only feed it.
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWorking(Calls, TAG_TargetTest_Washed, 1.f, 1000), MakeActionFor(Calls, TAG_TargetTest_Fed, 1, true) }, { TAG_TargetTest_Washed });
	Rabbit.RecordFailedAction(1, TEXT("TestFailure"), 0.0);
	Rabbit.RecordFailedTarget(Plant, 1, TEXT("TestFailure"), 0.0);
	RunTargetFrames(Rabbit, Targets, 0, 590);
	TestTrue(TEXT("Both are remembered while their time lasts"), Rabbit.FailedActions.Num() == 1 && Rabbit.FailedTargets.Num() == 1);

	RunTargetFrames(Rabbit, Targets, 590, 620);
	TestTrue(TEXT("Then neither is, although the agent still follows its plan"), Calls.Starts == 1 && Calls.Ends == 0 && Rabbit.FailedActions.IsEmpty() && Rabbit.FailedTargets.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_APlanThatEndsWellLetsOldFailuresGo, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.APlanThatEndsWellLetsOldFailuresGo", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_APlanThatEndsWellLetsOldFailuresGo::RunTest(const FString& Parameters)
{
	// One action serves both goals and failed at 0 s. The other way to the first goal takes 70 s.
	FEcoTargetList Targets;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Fails;
	FEcoTestActionCalls Feeds;
	FEcoTestActionCalls Washes;
	FEcoTestAction Both = MakeBroken(Fails, TAG_TargetTest_Fed, 1.f);
	Both.EffectsTrue.AddTag(TAG_TargetTest_Washed);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Both, MakeWorking(Feeds, TAG_TargetTest_Fed, 5.f, 700), MakeWorking(Washes, TAG_TargetTest_Washed, 5.f, 1000) }, { TAG_TargetTest_Fed, TAG_TargetTest_Washed });
	Rabbit.Definitions.Goals[0].Weight = 10.f;
	Rabbit.RecordFailedAction(0, TEXT("TestBroken"), 0.0);
	RunTargetFrames(Rabbit, Targets, 0, 690);
	TestTrue(TEXT("On the way to the first goal, the failure is kept past its time"), Feeds.Starts == 1 && Feeds.Ends == 0 && Rabbit.FailedActions.Num() == 1);

	RunTargetFrames(Rabbit, Targets, 690, 705);
	TestTrue(TEXT("Once that goal is met it is forgotten, so the next goal starts with its cheapest way"), Feeds.Ends == 1 && Fails.Starts == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_ABlockedTargetStillSendsItToTheNext, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.ABlockedTargetStillSendsItToTheNext", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_ABlockedTargetStillSendsItToTheNext::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Next = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, true);
	Eat.bFails = true;
	Eat.bBlamesTarget = true;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { Eat }, Fallback);

	// The only way to eat has just failed.
	Rabbit.RecordFailedAction(0, TEXT("TestFailure"), 0.0);
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("With no other way, the action that failed is used again"), Calls.Starts == 1 && GetHeldTarget(Rabbit, 0) == Near);

	RunTargetFrames(Rabbit, Targets, 2, 4);
	TestTrue(TEXT("Its target blocked, it goes to the next one at once"), Calls.Starts == 2 && GetHeldTarget(Rabbit, 0) == Next && Fallback.Starts == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_ALocomotionThatCannotTellHoldsNothingBack, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.ALocomotionThatCannotTellHoldsNothingBack", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_ALocomotionThatCannotTellHoldsNothingBack::RunTest(const FString& Parameters)
{
	const FVector Place(100.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(Place));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, true);
	Eat.bFails = true;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { Eat }, Fallback);
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// Around the time of the failure, the agent stands where nothing can be reached from.
	Legs->ReachAnswers = { { Place, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") } } };
	RunTargetFrames(Rabbit, Targets, 2, 4);
	Legs->ReachAnswers.Reset();
	RunTargetFrames(Rabbit, Targets, 4, 6);
	TestTrue(TEXT("The goal waits before it is tried again, and the fallback takes over"), Calls.Starts == 1 && Fallback.Starts == 1 && Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::WaitingToRetry);

	RunTargetFrames(Rabbit, Targets, 6, 15);
	TestTrue(TEXT("At the next re-score it interrupts the fallback"), Calls.Starts == 2 && Fallback.Ends == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_TwoFailingGoalsLeaveRoomForTheFallback, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.TwoFailingGoalsLeaveRoomForTheFallback", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_TwoFailingGoalsLeaveRoomForTheFallback::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Eats;
	FEcoTestActionCalls Drinks;
	FEcoTestActionCalls Fallback;
	FEcoTestAction Eat = MakeBroken(Eats, TAG_TargetTest_Fed, 1.f);
	Eat.TicksToFinish = 70;
	FEcoTestAction Drink = MakeBroken(Drinks, TAG_TargetTest_Washed, 1.f);
	Drink.TicksToFinish = 70;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, Drink, MakeWorking(Fallback, TAG_TargetTest_Rested, 1.f, 100000) },
		{ TAG_TargetTest_Fed, TAG_TargetTest_Washed, TAG_TargetTest_Rested });
	Rabbit.Definitions.Goals[0].Weight = 10.f;
	Rabbit.Definitions.Goals[1].Weight = 10.f;
	Rabbit.Definitions.Goals[2].Weight = 0.2f;

	// Each try takes 7 s, so when the second goal fails, the first one no longer waits to retry.
	RunTargetFrames(Rabbit, FEcoTargetList(), 0, 200);
	TestTrue(TEXT("Once both have failed, the fallback runs"), Eats.Starts == 1 && Drinks.Starts == 1 && Fallback.Starts == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_AnActionThatFailsAgainIsListedOnce, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.AnActionThatFailsAgainIsListedOnce", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_AnActionThatFailsAgainIsListedOnce::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Fails;
	FEcoTestActionCalls Fallback;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBroken(Fails, TAG_TargetTest_KnowsFood, 1.f) }, Fallback);
	RunTargetFrames(Rabbit, FEcoTargetList(), 0, 330);
	TestTrue(TEXT("Its second failure replaces the first"), Fails.Ends == 2 && Rabbit.FailedActions.Num() == 1 && Rabbit.FailedActions[0].Time > 30.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_SuccessForgetsTheFailure, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.SuccessForgetsTheFailure", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_SuccessForgetsTheFailure::RunTest(const FString& Parameters)
{
	const FEcoTargetList Targets;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWorking(Calls, TAG_TargetTest_Washed, 1.f, 1), MakeWorking(Calls, TAG_TargetTest_Fed, 1.f, 1) }, { TAG_TargetTest_Fed });
	Rabbit.RecordFailedAction(0, TEXT("TestFailure"), 0.0);
	Rabbit.RecordFailedAction(1, TEXT("TestFailure"), 0.0);

	RunTargetFrames(Rabbit, Targets, 0, 5);
	TestTrue(TEXT("The action that ended well did not fail any more, and the other still did"), Calls.Ends == 1 && Rabbit.FailedActions.Num() == 1 && Rabbit.FailedActions[0].Action == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_SuccessOnTheWayClearsTheMark, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.SuccessOnTheWayClearsTheMark", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_SuccessOnTheWayClearsTheMark::RunTest(const FString& Parameters)
{
	// The only plan starts with an action that failed before, and then has a long walk.
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction ToPlant = MakeWayTo(Calls, TAG_TargetTest_Plant);
	ToPlant.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	ToPlant.Cost = 40.f;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWorking(Calls, TAG_TargetTest_KnowsFood, 1.f, 2), ToPlant, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	Rabbit.RecordFailedAction(0, TEXT("TestBroken"), 0.0);
	Rabbit.RecordFailedAction(1, TEXT("TestBroken"), 0.0);
	RunTargetFrames(Rabbit, Targets, 0, 1);
	const FEcoRunningPlan& Plan = Rabbit.RunningPlan;
	TestTrue(TEXT("The plan starts with the action, which counts as failed"), Plan.Cursor.GetCurrentAction() == 0 && Rabbit.FailedActions.Num() == 2);

	RunTargetFrames(Rabbit, Targets, 1, 4);
	TestTrue(TEXT("Once it succeeds it does not, but the walk still does"), Plan.Cursor.GetCurrentAction() == 1 && Rabbit.FailedActions.Num() == 1 && Rabbit.FailedActions[0].Action == 1);

	Targets.Add(MakePondAt(FVector(200.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("After a change of plan, only the walk was left out for failing"), Plan.Cursor.GetCurrentAction() == 2 && Plan.LeftOutForFailing == TArray<bool>({ false, true, false }));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_EveryGoalTriesItLast, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.EveryGoalTriesItLast", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_EveryGoalTriesItLast::RunTest(const FString& Parameters)
{
	const FEcoTargetList Targets;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Shared;
	FEcoTestActionCalls Looks;
	FEcoTestActionCalls Eats;

	// The first action works for both goals.
	FEcoTestAction Both = MakeBroken(Shared, TAG_TargetTest_KnowsFood, 1.f);
	Both.EffectsTrue.AddTag(TAG_TargetTest_Fed);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Both, MakeWorking(Looks, TAG_TargetTest_KnowsFood, 50.f, 1), MakeWorking(Eats, TAG_TargetTest_Fed, 50.f, 1) }, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].Weight = 10.f;

	RunTargetFrames(Rabbit, Targets, 0, 10);
	TestTrue(TEXT("The action failed for one goal, and the other goes another way at once too"), Shared.Starts == 1 && Looks.Ends == 1 && Eats.Ends == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_WhatFailedDecidesBeforeCost, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.WhatFailedDecidesBeforeCost", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_WhatFailedDecidesBeforeCost::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;

	// One way to each fact. The cheapest goes to a target that failed,
	// the next uses an action that failed, and the most expensive uses neither.
	const auto MakeWays = [&Calls](const FGameplayTag ByTarget, const FGameplayTag ByAction, const FGameplayTag ByNeither)
	{
		return TArray<FEcoTestAction>{ MakeActionFor(Calls, ByTarget, 1, true), MakeWorking(Calls, ByAction, 10.f, 1), MakeWorking(Calls, ByNeither, 50.f, 1) };
	};
	const auto Choose = [&Legs, &Targets, Plant](const TArray<FEcoTestAction>& Ways, const TArray<FGameplayTag>& GoalFacts)
	{
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, Ways, GoalFacts);
		Rabbit.RecordFailedTarget(Plant, 0, EcoMoveFailure::Stuck, 0.0);
		Rabbit.RecordFailedAction(1, TEXT("TestFailure"), 0.0);
		RunRescore(Rabbit, Targets);
		return Rabbit;
	};

	const FGameplayTag Fed = TAG_TargetTest_Fed;
	const FGameplayTag Rested = TAG_TargetTest_Rested;
	const FGameplayTag Washed = TAG_TargetTest_Washed;
	const TArray<FEcoTestAction> ForOneGoal = MakeWays(Fed, Fed, Fed);
	TestEqual(TEXT("For one goal, the way without failures comes first"), Choose(ForOneGoal, { Fed }).RunningPlan.Cursor.GetCurrentAction(), 2);
	TestEqual(TEXT("Then the one by the action that failed"), Choose({ ForOneGoal[0], ForOneGoal[1] }, { Fed }).RunningPlan.Cursor.GetCurrentAction(), 1);
	TestEqual(TEXT("The one to the target that failed is the last"), Choose({ ForOneGoal[0], MakeWorking(Calls, Washed, 1.f, 1) }, { Fed }).RunningPlan.Cursor.GetCurrentAction(), 0);

	// The same choice between goals that score the same, each with one way.
	const TArray<FEcoTestAction> ForEach = MakeWays(Fed, Rested, Washed);
	const FEcoAgentState OfThree = Choose(ForEach, { Fed, Rested, Washed });
	TestEqual(TEXT("Of three tied goals, the one whose plan uses nothing that failed is followed"), OfThree.RunningPlan.Goal, 2);
	TestTrue(TEXT("The others lost for what failed, not for their cost"), HasLoser(OfThree, 0, 0, EEcoTieLoss::UsesFailedTarget) && HasLoser(OfThree, 1, 1, EEcoTieLoss::UsesFailedAction));
	const FEcoAgentState OfTwo = Choose(ForEach, { Fed, Rested });
	TestTrue(TEXT("An action that failed is better than a target that did"), OfTwo.RunningPlan.Goal == 1 && HasLoser(OfTwo, 0, 0, EEcoTieLoss::UsesFailedTarget));
	const FEcoAgentState BestRanked = Choose(ForEach, { Washed, Rested });
	TestTrue(TEXT("A goal that ranks lower does not win with a cheaper plan that uses something that failed"), BestRanked.RunningPlan.Goal == 0 && HasLoser(BestRanked, 0, 1, EEcoTieLoss::UsesFailedAction));

	// Both plans use an action that failed.
	FEcoAgentState SameLevel = MakePlanningCreature(*Legs, { MakeWorking(Calls, Fed, 5.f, 1), MakeWorking(Calls, Rested, 1.f, 1) }, { Fed, Rested });
	SameLevel.RecordFailedAction(0, TEXT("TestFailure"), 0.0);
	SameLevel.RecordFailedAction(1, TEXT("TestFailure"), 0.0);
	RunRescore(SameLevel, Targets);
	TestTrue(TEXT("Between two that failed in the same way, cost decides"), SameLevel.RunningPlan.Goal == 1 && HasLoser(SameLevel, 0, 0, EEcoTieLoss::CostsMore));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_ATiedGoalThatFailedStaysOut, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.ATiedGoalThatFailedStaysOut", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_ATiedGoalThatFailedStaysOut::RunTest(const FString& Parameters)
{
	const FEcoTargetList Targets;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Fails;
	FEcoTestActionCalls Drinks;
	FEcoTestActionCalls Wanders;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeBroken(Fails, TAG_TargetTest_Fed, 1.f), MakeWorking(Drinks, TAG_TargetTest_Washed, 5.f, 1000), MakeWorking(Wanders, TAG_TargetTest_Rested, 1.f, 100000) },
		{ TAG_TargetTest_Fed, TAG_TargetTest_Washed, TAG_TargetTest_Rested });
	Rabbit.Definitions.Goals[0].Weight = 10.f;
	Rabbit.Definitions.Goals[1].Weight = 9.8f;
	Rabbit.Definitions.Goals[2].Weight = 0.2f;

	const FEcoFactId Washed = Rabbit.Planning.Registry.Find(TAG_TargetTest_Washed);
	Rabbit.Planning.Facts.Set(Washed, true);
	RunTargetFrames(Rabbit, Targets, 0, 290);
	TestTrue(TEXT("Food fails and the rabbit wanders"), Fails.Starts == 1 && Rabbit.RunningPlan.Goal == 2);

	// 29 s after its failure, food scores 9.7. That ties with water, and its plan is the cheaper one.
	Rabbit.Planning.Facts.Set(Washed, false);
	RunTargetFrames(Rabbit, Targets, 290, 297);
	TestTrue(TEXT("Water ends the wander, and food, which failed recently, is not compared"), Rabbit.RunningPlan.Goal == 1 && Rabbit.RunningPlan.TiedGoals.IsEmpty() && Fails.Starts == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_ALongerWalkThanTheMemoryIsFinished, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.ALongerWalkThanTheMemoryIsFinished", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_ALongerWalkThanTheMemoryIsFinished::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePondAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Fails;
	FEcoTestActionCalls ToPond;
	FEcoTestActionCalls Washes;

	// The walk takes 100 s, and the broken action is cheaper by more than the margin.
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeBroken(Fails, TAG_TargetTest_Fed, 1.f), MakeWayTo(ToPond, TAG_TargetTest_Water), MakeWorking(Washes, TAG_TargetTest_Washed, 1.f, 1000) }, { TAG_TargetTest_Fed, TAG_TargetTest_Washed });
	Rabbit.Definitions.Goals[0].Weight = 10.f;
	RunTargetFrames(Rabbit, Targets, 0, 900);
	TestTrue(TEXT("Once the failure is old, the agent does not turn back"), Rabbit.FailedActions.Num() == 1 && Fails.Starts == 1 && ToPond.Ends == 0);
	RunTargetFrames(Rabbit, Targets, 900, 1010);
	TestTrue(TEXT("And its walk ends well"), Fails.Starts == 1 && ToPond.Starts == 1 && ToPond.Ends == 1 && ToPond.LastEnd == EEcoActionEnd::Succeeded);
	TestTrue(TEXT("With its goal met, the next one follows at once and the failure is forgotten"), Rabbit.RunningPlan.Goal == 1 && Rabbit.FailedActions.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_AChangeOfPlanKeepsWhatFailed, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.AChangeOfPlanKeepsWhatFailed", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_AChangeOfPlanKeepsWhatFailed::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Fails;
	FEcoTestActionCalls Walks;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeBroken(Fails, TAG_TargetTest_Fed, 0.05f), MakeWayTo(Walks, TAG_TargetTest_Plant), MakeWayTo(Walks, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 4);
	TestTrue(TEXT("After the failure, the agent walks to the plant"), Fails.Starts == 1 && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1);

	// By the time of the change, the failure is older than Failure Memory Seconds.
	RunTargetFrames(Rabbit, Targets, 4, 700);
	Targets.Add(MakePondAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("It changes to a clearly cheaper walk"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 2);

	// The broken action costs 0.05 and the walk 1.1. The difference is above the margin, 1 after one change.
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The new plan still counts the action as failed"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 2 && Rabbit.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::StillCheapest);

	EcoPlanExecution::Abort(Rabbit, Rabbit.NextEvaluationTime, nullptr);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once its plan is dropped the failure is forgotten, and the action is tried again"), Rabbit.FailedActions.IsEmpty() && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_AChangeOfTargetKeepsWhatFailed, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.AChangeOfTargetKeepsWhatFailed", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_AChangeOfTargetKeepsWhatFailed::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Fails;
	FEcoTestActionCalls Walks;
	FEcoTestAction Walk = MakeWayTo(Walks, TAG_TargetTest_Plant);
	Walk.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return static_cast<float>(1.0 / Context.Distance); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeBroken(Fails, TAG_TargetTest_Fed, 0.1f), Walk }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 100);

	const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(0.0, 500.0, 0.0)));
	RunTargetFrames(Rabbit, Targets, 100, 200);
	TestTrue(TEXT("The walk changes to the nearer plant"), Walks.Starts == 1 && GetHeldTarget(Rabbit, 0) == Nearer);

	RunTargetFrames(Rabbit, Targets, 200, 900);
	TestTrue(TEXT("Once the failure is old, the agent still does not turn back"), Rabbit.FailedActions.Num() == 1 && Fails.Starts == 1 && Walks.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_ThePlanKeepsWhyEachWasLeftOut, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.ThePlanKeepsWhyEachWasLeftOut", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_ThePlanKeepsWhyEachWasLeftOut::RunTest(const FString& Parameters)
{
	// Three ways failed. The first needs no target, the second has none and the third has one that failed too.
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs,
		{ MakeWorking(Calls, TAG_TargetTest_Fed, 1.f, 1000), MakeWayTo(Calls, TAG_TargetTest_Water), MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWorking(Calls, TAG_TargetTest_Fed, 50.f, 1000) },
		{ TAG_TargetTest_Fed });
	for (FEcoActionIndex Action = 0; Action < 3; ++Action)
	{
		Rabbit.RecordFailedAction(Action, TEXT("TestBroken"), 0.0);
	}

	Rabbit.RecordFailedTarget(Plant, 2, TEXT("TestBlocked"), 0.0);
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoRunningPlan& Plan = Rabbit.RunningPlan;
	TestTrue(TEXT("The plan is the way that did not fail, and the others were left out"), Plan.Cursor.GetCurrentAction() == 3 && Plan.LeftOutActions == TArray<bool>({ true, true, true, false }));
	TestTrue(TEXT("Only the one that nothing else closed was left out for failing"), Plan.LeftOutForFailing == TArray<bool>({ true, false, false, false }));
	TestTrue(TEXT("The one whose target failed too says that"), Plan.FailedTargetActions == TArray<bool>({ false, false, true, false }));

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Fed), true);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("It goes with the plan"), Plan.LeftOutForFailing.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFailedActionTest_OnTheWayABetterClassWins, EcoSimTests::FTestBase, "EcoSim.Actions.Failed.OnTheWayABetterClassWins", EcoSimTests::TestFlags)

bool FEcoFailedActionTest_OnTheWayABetterClassWins::RunTest(const FString& Parameters)
{
	// The agent walks to a plant, which costs 2.5. Then a pond appears, which costs its distance plus PondCost.
	struct FCase
	{
		bool bPlantFailed = false;
		bool bWalkToPlantFailed = false;
		bool bWalkToPlantCouldNotStartAgain = false;
		bool bPondFailed = false;
		bool bWalkToPondFailed = false;
		float PondCost = 1.f;
	};
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	const auto Meet = [&Legs, &Calls](const FCase& Case)
	{
		FEcoTargetList Targets;
		const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
		FEcoTestAction ToPond = MakeWayTo(Calls, TAG_TargetTest_Water);
		ToPond.Cost = Case.PondCost;
		FEcoTestAction ToPlant = MakeWayTo(Calls, TAG_TargetTest_Plant);
		ToPlant.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { ToPlant, ToPond }, { TAG_TargetTest_Fed });
		const FEcoFactId KnowsFood = Rabbit.Planning.Registry.Find(TAG_TargetTest_KnowsFood);
		Rabbit.Planning.Facts.Set(KnowsFood, true);
		if (Case.bPlantFailed)
		{
			Rabbit.RecordFailedTarget(Plant, 0, EcoMoveFailure::Stuck, 0.0);
		}

		if (Case.bWalkToPlantFailed)
		{
			Rabbit.RecordFailedAction(0, TEXT("TestFailure"), 0.0);
		}

		if (Case.bWalkToPondFailed)
		{
			Rabbit.RecordFailedAction(1, TEXT("TestFailure"), 0.0);
		}

		RunTargetFrames(Rabbit, Targets, 0, 2);

		Rabbit.Planning.Facts.Set(KnowsFood, !Case.bWalkToPlantCouldNotStartAgain);
		const FEcoTargetHandle Pond = Targets.Add(MakePondAt(FVector(0.0, 100.0, 0.0)));
		if (Case.bPondFailed)
		{
			Rabbit.RecordFailedTarget(Pond, 1, EcoMoveFailure::Stuck, 0.0);
		}

		RunRescore(Rabbit, Targets);
		return Rabbit.LastPlanComparison.Outcome;
	};

	TestTrue(TEXT("A walk that failed is left for a way that did not, however dear"), Meet({ .bWalkToPlantFailed = true, .PondCost = 50.f }) == EEcoPlanComparisonOutcome::ChangedForFailedAction);
	TestTrue(TEXT("A target that failed is left for one too"), Meet({ .bPlantFailed = true, .PondCost = 50.f }) == EEcoPlanComparisonOutcome::ChangedForFailedTarget);
	TestTrue(TEXT("And for a way with an action that failed"), Meet({ .bPlantFailed = true, .bWalkToPondFailed = true, .PondCost = 50.f }) == EEcoPlanComparisonOutcome::ChangedForFailedTarget);
	TestTrue(TEXT("But not a walk that failed for a target that did, however cheap"), Meet({ .bWalkToPlantFailed = true, .bPondFailed = true }) == EEcoPlanComparisonOutcome::StillCheapest);
	TestTrue(TEXT("Nor a way without failures for an action that failed"), Meet({ .bWalkToPondFailed = true }) == EEcoPlanComparisonOutcome::StillCheapest);
	TestTrue(TEXT("Not even once it could not be planned again from here"), Meet({ .bWalkToPlantCouldNotStartAgain = true, .bWalkToPondFailed = true }) == EEcoPlanComparisonOutcome::NoOtherWay);
	TestTrue(TEXT("Between two walks that failed, a clearly cheaper one is taken"), Meet({ .bWalkToPlantFailed = true, .bWalkToPondFailed = true }) == EEcoPlanComparisonOutcome::ChangedForCheaper);
	TestTrue(TEXT("Not one cheaper by less than the margin"), Meet({ .bWalkToPlantFailed = true, .bWalkToPondFailed = true, .PondCost = 2.f }) == EEcoPlanComparisonOutcome::NotClearlyCheaper);
	TestTrue(TEXT("The same between two targets that failed"), Meet({ .bPlantFailed = true, .bPondFailed = true }) == EEcoPlanComparisonOutcome::ChangedForCheaper);
	TestTrue(TEXT("Which also takes more than the margin"), Meet({ .bPlantFailed = true, .bPondFailed = true, .PondCost = 2.f }) == EEcoPlanComparisonOutcome::NotClearlyCheaper);

	// Two steps: a walk to a target that failed, and then a meal on the spot that also failed.
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	FEcoTestAction Walk = MakeWayTo(Calls, TAG_TargetTest_Plant);
	Walk.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_KnowsFood.GetTag());
	FEcoTestAction Eat = MakeWorking(Calls, TAG_TargetTest_Fed, 1.f, 1);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction ToPond = MakeWayTo(Calls, TAG_TargetTest_Water);
	ToPond.Cost = 50.f;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat, ToPond }, { TAG_TargetTest_Fed });
	Rabbit.RecordFailedTarget(Plant, 0, EcoMoveFailure::Stuck, 0.0);
	Rabbit.RecordFailedAction(1, TEXT("TestFailure"), 0.0);
	Rabbit.RecordFailedAction(2, TEXT("TestFailure"), 0.0);
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Add(MakePondAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The worst step counts, wherever it comes"), Rabbit.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::ChangedForFailedTarget);
	return true;
}

#endif
