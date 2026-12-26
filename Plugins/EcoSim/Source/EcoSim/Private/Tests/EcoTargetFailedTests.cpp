// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentComponent.h"
#include "EcoAgentState.h"
#include "EcoAgentUpdate.h"
#include "EcoFakeLocomotion.h"
#include "EcoPlanExecution.h"
#include "EcoPlanTypes.h"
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
	using EcoSimTests::GetOutcome;
	using EcoSimTests::MakeActionFor;
	using EcoSimTests::MakeAgentWithFallback;
	using EcoSimTests::MakeCreatureAtOrigin;
	using EcoSimTests::MakeCreatureWithKinds;
	using EcoSimTests::MakeLongWalk;
	using EcoSimTests::MakePlanningCreature;
	using EcoSimTests::MakePlantAt;
	using EcoSimTests::MakeUseOf;
	using EcoSimTests::RunRescore;
	using EcoSimTests::RunTargetFrames;
	using EcoSimTests::TargetTestFrame;
	using EcoSimTests::TestRange;

	/** An action on a plant that fails at its first tick, blaming the plant, and notes each one it tried. */
	FEcoTestAction MakeBlocked(FEcoTestActionCalls& Calls, TArray<FEcoTargetHandle>& Tried)
	{
		FEcoTestAction Blocked = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, true);
		Blocked.bFails = true;
		Blocked.bBlamesTarget = true;
		Blocked.OnStart = [&Tried](FEcoActionContext& Context) { Tried.Add(Context.TargetHandle); };
		return Blocked;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_IsSelectedLast, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.IsSelectedLast", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_IsSelectedLast::RunTest(const FString& Parameters)
{
	const FVector FarPlace(900.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Nearest = Targets.Add(MakePlantAt(FVector(50.0, 0.0, 0.0)));
	const FEcoTargetHandle Far = Targets.Add(MakePlantAt(FarPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const FGameplayTagContainer Kinds(TAG_TargetTest_Plant.GetTag());
	const auto ByNearness = [](const FEcoTargetHandle&, const FEcoTarget&, const double Distance) { return static_cast<float>(1.0 / Distance); };
	const TArray<FEcoFailedTarget> Failed{ { .TargetHandle = Near }, { .TargetHandle = Nearest } };

	const FEcoTargetSelection Another = Targets.Select(Kinds, FVector::ZeroVector, *Legs, TestRange, ByNearness, Failed);
	TestTrue(TEXT("A target that did not fail comes first, whatever its priority"), Another.TargetHandle == Far && !Another.bFailedRecently);

	Legs->ReachAnswers.Add(FarPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	const FEcoTargetSelection Retried = Targets.Select(Kinds, FVector::ZeroVector, *Legs, TestRange, ByNearness, Failed);
	TestTrue(TEXT("With no other in reach, the best failed one is chosen"), Retried.TargetHandle == Nearest && Retried.bFailedRecently);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AnotherIsTriedNext, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AnotherIsTriedNext", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AnotherIsTriedNext::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	const FEcoTargetHandle Third = Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	TArray<FEcoTargetHandle> Tried;
	FEcoTestAction Blocked = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, true);
	Blocked.bFails = true;
	Blocked.bBlamesTarget = true;
	Blocked.OnStart = [&Tried](FEcoActionContext& Context) { Tried.Add(Context.TargetHandle); };

	// The failing action is second in the agent's list and first in the plan, so the two indices differ.
	FEcoTestActionCalls UnusedCalls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(UnusedCalls, TAG_TargetTest_Fed, 1, false), Blocked }, { TAG_TargetTest_KnowsFood });

	RunTargetFrames(Rabbit, Targets, 0, 10);
	TestEqual(TEXT("With all tried, the goal waits before it tries one again"), Tried.Num(), 3);

	for (int32 Frame = 10; Frame < 100 && Tried.Num() < 4; ++Frame)
	{
		RunTargetFrames(Rabbit, Targets, Frame, Frame + 1);
	}

	TestTrue(TEXT("Each failure sends the agent to the nearest it has not tried; with all tried, to the nearest again"), Tried == TArray<FEcoTargetHandle>{ First, Second, Third, First });
	TestTrue(TEXT("The action is not blamed"), Rabbit.FailedActions.IsEmpty());
	TestTrue(TEXT("Each is remembered with the action that failed and its reason"),
		Rabbit.FailedTargets.Num() == 3 && Rabbit.FailedTargets[0].TargetHandle == First && Rabbit.FailedTargets[0].Action == 1 && Rabbit.FailedTargets[0].Reason == Blocked.FailureReason);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_TwoFailedOnesKeepTheInertia, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.TwoFailedOnesKeepTheInertia", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_TwoFailedOnesKeepTheInertia::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	Rabbit.RecordFailedTarget(First, 0, EcoMoveFailure::NoPath, 0.0);
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(0.0, 900.0, 0.0)));
	Rabbit.RecordFailedTarget(Second, 0, EcoMoveFailure::NoPath, 0.1);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Of two failed targets, a little better is not enough to change during a walk"), Rabbit.TargetSelections[0].TargetHandle == Second && GetHeldTarget(Rabbit, 0) == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_ANewTargetInItsSlotDidNotFail, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.ANewTargetInItsSlotDidNotFail", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_ANewTargetInItsSlotDidNotFail::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Failed = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
	Targets.Remove(Failed);
	const FEcoTargetHandle Regrown = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const TArray<FEcoFailedTarget> FailedTargets{ { .TargetHandle = Failed } };

	const FEcoTargetSelection Selection = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), FVector::ZeroVector, *Legs, TestRange,
		[](const FEcoTargetHandle&, const FEcoTarget&, const double) { return 1.f; }, FailedTargets);
	TestTrue(TEXT("A new target in the failed one's slot is as good as any"), Regrown.Index == Failed.Index && Selection.TargetHandle == Regrown && !Selection.bFailedRecently);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_IsForgottenAfterFailureMemorySeconds, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.IsForgottenAfterFailureMemorySeconds", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_IsForgottenAfterFailureMemorySeconds::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Far = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	Rabbit.Definitions.FailureMemorySeconds = 10.f;
	const auto SelectedAt = [&](const double Now)
	{
		FEcoPlanScratch Scratch;
		Rabbit.NextEvaluationTime = Now;
		EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, nullptr, &Targets);
		return Rabbit.TargetSelections[0].TargetHandle;
	};

	Rabbit.RecordFailedTarget(Near, 0, EcoMoveFailure::NoPath, 1.0);
	Rabbit.RecordFailedTarget(Near, 0, EcoMoveFailure::NoPath, 2.0);
	TestEqual(TEXT("A later failure on the same target replaces the earlier one"), Rabbit.FailedTargets.Num(), 1);
	TestTrue(TEXT("Until Failure Memory Seconds after the latest failure, another is chosen"), SelectedAt(11.9) == Far);
	TestTrue(TEXT("Then the failed one is as good as before"), SelectedAt(12.0) == Near && Rabbit.FailedTargets.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_EveryOtherIsTriedBeforeTheHoldBack, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.EveryOtherIsTriedBeforeTheHoldBack", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_EveryOtherIsTriedBeforeTheHoldBack::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("The agent component remembers a failure as long as the definitions do"), GetDefault<UEcoAgentComponent>()->FailureMemorySeconds, FEcoAgentDefinitions().FailureMemorySeconds);

	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	const FEcoTargetHandle Third = Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried) }, Fallback);

	// Heavy enough to win over the first goal once that one is held back.
	Rabbit.Definitions.Goals[1].Weight = 2.f;

	RunTargetFrames(Rabbit, Targets, 0, 10);
	TestTrue(TEXT("Each failure sends the agent to a target it has not tried at once, and the fallback starts after the last"), Tried == TArray<FEcoTargetHandle>{ First, Second, Third } && Fallback.Starts == 1);

	RunTargetFrames(Rabbit, Targets, 10, 300);
	TestTrue(TEXT("With all tried, the goal is held back and the fallback runs on"), Tried.Num() == 3 && Fallback.Starts == 1);

	RunTargetFrames(Rabbit, Targets, 300, 330);
	TestTrue(TEXT("Then it tries the best of them again"), Tried.Num() == 4 && Tried[3] == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_OtherFailuresHoldTheGoalBack, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.OtherFailuresHoldTheGoalBack", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_OtherFailuresHoldTheGoalBack::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const auto CountTries = [&Legs](const float FailureMemorySeconds, const bool bBlamesTarget, const int32 TicksToFail)
	{
		FEcoTargetList Targets;
		const FEcoTargetHandle Near = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestActionCalls Fallback;
		TArray<FEcoTargetHandle> Tried;
		FEcoTestAction Blocked = MakeBlocked(Calls, Tried);
		Blocked.bBlamesTarget = bBlamesTarget;
		Blocked.TicksToFinish = TicksToFail;
		FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { Blocked }, Fallback);
		Rabbit.Definitions.FailureMemorySeconds = FailureMemorySeconds;

		// The action runs on a target that failed earlier, so it is remembered whatever this failure blames;
		// the other one comes within reach while it runs.
		Rabbit.RecordFailedTarget(Near, 0, EcoMoveFailure::NoPath, 0.0);
		RunTargetFrames(Rabbit, Targets, 0, 2);
		Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
		RunTargetFrames(Rabbit, Targets, 2, 200);
		return Tried.Num();
	};

	TestEqual(TEXT("A failure not blamed on the target, with another in reach"), CountTries(60.f, false, 1), 1);
	TestEqual(TEXT("A target forgotten at once, which would be chosen again"), CountTries(0.f, true, 1), 1);
	TestEqual(TEXT("Targets forgotten before the next one fails: the second failure holds it back"), CountTries(0.15f, true, 1), 2);
	TestEqual(TEXT("The same when each try takes long"), CountTries(4.f, true, 40), 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_ALocomotionThatCannotTellHoldsNothingBack, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.ALocomotionThatCannotTellHoldsNothingBack", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_ALocomotionThatCannotTellHoldsNothingBack::RunTest(const FString& Parameters)
{
	const FVector FirstPlace(100.0, 0.0, 0.0);
	const FVector SecondPlace(200.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FirstPlace));
	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(SecondPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried) }, Fallback);
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// For a moment, around the failure, the agent is where nothing can be reached from.
	const FEcoReachTest CannotTell{ .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") };
	Legs->ReachAnswers = { { FirstPlace, CannotTell }, { SecondPlace, CannotTell } };
	RunTargetFrames(Rabbit, Targets, 2, 4);
	TestTrue(TEXT("The first target failed and the fallback took over"), Tried == TArray<FEcoTargetHandle>{ First } && Calls.Ends == 1 && Rabbit.RunningPlan.Goal == 1);

	Legs->ReachAnswers.Reset();
	RunTargetFrames(Rabbit, Targets, 4, 6);
	TestTrue(TEXT("The goal still waits before it is tried again"), Tried.Num() == 1 && Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::WaitingToRetry);

	RunTargetFrames(Rabbit, Targets, 6, 15);
	TestTrue(TEXT("Once it can tell again, the other target is tried"), Tried == TArray<FEcoTargetHandle>{ First, Second });
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AnotherWayComesFirst, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AnotherWayComesFirst", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AnotherWayComesFirst::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(1500.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls OtherCalls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	FEcoTestAction OtherWay = MakeActionFor(OtherCalls, TAG_TargetTest_KnowsFood, 1000, false);
	OtherWay.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	OtherWay.Cost = 50.f;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried), OtherWay }, Fallback);

	RunTargetFrames(Rabbit, Targets, 0, 30);
	TestTrue(TEXT("The cheaper way is tried once, then the other, however much it costs"), Tried == TArray<FEcoTargetHandle>{ Plant } && OtherCalls.Starts == 1);
	TestEqual(TEXT("At once, without the fallback between them"), Fallback.Starts, 0);
	TestTrue(TEXT("It runs with its own target"), Rabbit.RunningPlan.Goal == 0 && GetHeldTarget(Rabbit, 1) == Pond);
	TestTrue(TEXT("The goal has been failing since the first try"), Rabbit.GoalMemory.GetSecondsFailing(0, 3.0) > 2.0);

	// A new plan while the plant is still remembered.
	EcoPlanExecution::Abort(Rabbit, 3.0, nullptr);
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("A later plan leaves the failed target out too"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 1);

	EcoPlanExecution::Abort(Rabbit, 3.5, nullptr);
	Targets.Remove(Pond);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With no other way left, the failed target is planned with again"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0 && GetHeldTarget(Rabbit, 0) == Plant);

	FEcoTestActionCalls QuickCalls;
	FEcoTestAction QuickWay = MakeActionFor(QuickCalls, TAG_TargetTest_KnowsFood, 1, false);
	QuickWay.Cost = 50.f;
	FEcoAgentState Fox = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried), QuickWay }, Fallback);
	RunTargetFrames(Fox, Targets, 0, 30);
	TestTrue(TEXT("Once another way has met the goal, it is not failing any more"), QuickCalls.Ends == 1 && Fox.FailedTargets.Num() == 1 && Fox.GoalMemory.GetSecondsFailing(0, 3.0) == 0.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AWayWithoutATargetIsNoOtherWay, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AWayWithoutATargetIsNoOtherWay", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AWayWithoutATargetIsNoOtherWay::RunTest(const FString& Parameters)
{
	// The other way needs water, and there is none.
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls OtherCalls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	FEcoTestAction OtherWay = MakeActionFor(OtherCalls, TAG_TargetTest_KnowsFood, 1000, false);
	OtherWay.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried), OtherWay }, Fallback);

	RunTargetFrames(Rabbit, Targets, 0, 30);
	TestTrue(TEXT("The goal is held back after one try, and the fallback goes on"), Tried == TArray<FEcoTargetHandle>{ Plant } && OtherCalls.Starts == 0 && Rabbit.RunningPlan.Goal == 1 && Fallback.Starts == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AMetGoalStartsAfresh, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AMetGoalStartsAfresh", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AMetGoalStartsAfresh::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls OtherCalls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	FEcoTestAction OtherWay = MakeActionFor(OtherCalls, TAG_TargetTest_KnowsFood, 1000000, false);
	OtherWay.Cost = 50.f;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried), OtherWay }, Fallback);
	RunTargetFrames(Rabbit, Targets, 0, 30);
	TestTrue(TEXT("The goal failed on its target and goes the other way"), OtherCalls.Starts == 1 && Rabbit.GoalMemory.GetSecondsFailing(0, 3.0) > 2.0);

	// Met by something else than its plan, which never finishes.
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_KnowsFood), true);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once it is met, its next failure is the first of a new row"), OtherCalls.Ends == 1 && Rabbit.GoalMemory.GetSecondsFailing(0, 4.0) == 0.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AGoalMetDuringAnotherPlanStartsAfresh, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AGoalMetDuringAnotherPlanStartsAfresh", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AGoalMetDuringAnotherPlanStartsAfresh::RunTest(const FString& Parameters)
{
	for (const bool bHeldBack : { false, true })
	{
		AddInfo(bHeldBack ? TEXT("Held back for its failure") : TEXT("With its hold-back lifted"));
		const FEcoTargetList Targets;
		const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
		FEcoTestActionCalls Fallback;
		FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, {}, Fallback);
		Rabbit.GoalMemory.RecordFailure(0, 0.0);
		if (!bHeldBack)
		{
			Rabbit.GoalMemory.LiftDiscouragement(0);
		}

		RunTargetFrames(Rabbit, Targets, 0, 10);
		TestTrue(TEXT("The goal that failed has no plan, so the fallback runs"), Rabbit.RunningPlan.Goal == 1 && Rabbit.GoalMemory.GetSecondsFailing(0, 1.0) == 1.0);

		Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_KnowsFood), true);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("The fallback goes on once the goal is met"), Rabbit.RunningPlan.Goal == 1 && Fallback.Ends == 0);
		if (bHeldBack)
		{
			TestTrue(TEXT("A goal held back stays so when it is met"), Rabbit.GoalMemory.IsDiscouraged(0, 2.0, Rabbit.Definitions.GoalSelection));
		}
		else
		{
			TestEqual(TEXT("Its next failure is the first of a new row"), Rabbit.GoalMemory.GetSecondsFailing(0, 2.0), 0.0);
		}
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AHoldBackStartsAfresh, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AHoldBackStartsAfresh", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AHoldBackStartsAfresh::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	TArray<double> TriedAt;
	FEcoTestAction Blocked = MakeBlocked(Calls, Tried);
	Blocked.OnStart = [&TriedAt](FEcoActionContext& Context) { TriedAt.Add(Context.Now); };
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { Blocked }, Fallback);
	RunTargetFrames(Rabbit, Targets, 0, 1000);

	// The three tries at the start end in the first hold-back. A later one follows another
	// at once only if the goal has not been failing for Failure Memory Seconds since the start.
	int32 TriesInARow = 0;
	for (int32 Index = 1; Index < TriedAt.Num(); ++Index)
	{
		TriesInARow += TriedAt[Index - 1] > 10.0 && TriedAt[Index] - TriedAt[Index - 1] < 1.0 ? 1 : 0;
	}

	TestTrue(TEXT("After a hold-back, the goal goes from one target to the next again"), TriesInARow > 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AUsedUpTargetStartsAfresh, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AUsedUpTargetStartsAfresh", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AUsedUpTargetStartsAfresh::RunTest(const FString& Parameters)
{
	// The nearest plant is blocked. The agent eats the other whole and is still hungry, and a new one grows.
	FEcoTargetList Targets;
	const FEcoTargetHandle BlockedPlant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;

	// It fails at its second tick, which it reaches only on the blocked plant: the others are gone by then.
	FEcoTestAction Eat = MakeBlocked(Calls, Tried);
	Eat.TicksToFinish = 2;
	Eat.OnTick = [&Targets, BlockedPlant](FEcoActionContext& Context)
	{
		if (Context.TargetHandle != BlockedPlant)
		{
			Targets.Remove(Context.TargetHandle);
			Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
		}
	};
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { Eat }, Fallback);
	RunTargetFrames(Rabbit, Targets, 0, 1000);

	const int32 TimesBlocked = Tried.FilterByPredicate([BlockedPlant](const FEcoTargetHandle& Plant) { return Plant == BlockedPlant; }).Num();
	TestEqual(TEXT("The blocked plant fails again once it is forgotten"), TimesBlocked, 2);
	TestEqual(TEXT("That holds nothing back, as the agent ate in between"), Fallback.Starts, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AFactThatStopsAPlanDoesNot, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AFactThatStopsAPlanDoesNot", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AFactThatStopsAPlanDoesNot::RunTest(const FString& Parameters)
{
	// The way that is left takes two actions, and the second needs a fact that turns false during the first.
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Washes;
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	const FEcoTestAction Wash = MakeActionFor(Washes, TAG_TargetTest_Washed, 10, false);
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_KnowsFood, 1000, false);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Washed);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
	Eat.Cost = 50.f;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried), Wash, Eat }, Fallback);
	const FEcoFactId Rested = Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested);
	Rabbit.Planning.Facts.Set(Rested, true);
	RunTargetFrames(Rabbit, Targets, 0, 5);
	TestTrue(TEXT("The goal failed on its target and goes the other way"), Tried.Num() == 1 && Washes.Starts == 1 && Washes.Ends == 0);

	Rabbit.Planning.Facts.Set(Rested, false);
	RunTargetFrames(Rabbit, Targets, 5, 30);
	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("That plan is stopped for the fact, not for a target"), Stopped.UnmetFact.IsSet() && Stopped.LostTargetAction == INDEX_NONE && Meals.Starts == 0);
	TestTrue(TEXT("The goal has been failing since its first failure"), Rabbit.GoalMemory.GetSecondsFailing(0, 3.0) > 2.5);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AWalkToAFailedOneIsLeft, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AWalkToAFailedOneIsLeft", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AWalkToAFailedOneIsLeft::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls ToPlant;
	FEcoTestActionCalls ToPond;
	FEcoTestAction WayToPlant = MakeActionFor(ToPlant, TAG_TargetTest_Fed, 1000, true);
	WayToPlant.bAcceptsNewTarget = true;
	FEcoTestAction WayToPond = MakeActionFor(ToPond, TAG_TargetTest_Fed, 1000, false);
	WayToPond.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	WayToPond.Cost = 50.f;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { WayToPlant, WayToPond }, { TAG_TargetTest_Fed });
	Rabbit.RecordFailedTarget(Plant, 0, EcoMoveFailure::Stuck, 0.0);
	RunTargetFrames(Rabbit, Targets, 0, 2);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With no other way, the walk to the failed target goes on"), ToPlant.Starts == 1 && ToPlant.Ends == 0);

	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(1500.0, 0.0, 0.0) });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Another way is taken as soon as there is one, however much it costs"), ToPlant.Ends == 1 && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && GetHeldTarget(Rabbit, 1) == Pond);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_NoPlanIsNotSearchedAgain, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.NoPlanIsNotSearchedAgain", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_NoPlanIsNotSearchedAgain::RunTest(const FString& Parameters)
{
	// The action needs a fact nothing makes true, so its goal has no plan with the failed target or without it.
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 1, true);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat }, { TAG_TargetTest_Fed });
	Rabbit.RecordFailedTarget(Plant, 0, EcoMoveFailure::Stuck, 0.0);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The first re-score searches"), Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::None && Rabbit.LastEvaluation.Ranked[0].PlanStatus == EEcoPlanSearchStatus::NoPlan);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The next one does not while nothing changed"), Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::NothingChanged);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_OnlyABlamedTargetIsRemembered, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.OnlyABlamedTargetIsRemembered", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_OnlyABlamedTargetIsRemembered::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Meals;
	FEcoAgentState Eater = MakePlanningCreature(*Legs, { MakeActionFor(Meals, TAG_TargetTest_Fed, 1, true) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Eater, Targets, 0, 5);
	TestTrue(TEXT("Not the target of an action that succeeded"), Meals.LastEnd == EEcoActionEnd::Succeeded && Meals.Ends == 1 && Eater.FailedTargets.IsEmpty());

	FEcoTestActionCalls BadMeals;
	FEcoTestAction BrokenEat = MakeActionFor(BadMeals, TAG_TargetTest_Fed, 1, true);
	BrokenEat.bFails = true;
	FEcoAgentState Hungry = MakePlanningCreature(*Legs, { BrokenEat }, { TAG_TargetTest_Fed });
	RunTargetFrames(Hungry, Targets, 0, 5);
	TestTrue(TEXT("Nor the target of an action that failed without blaming it: the action is"), BadMeals.LastEnd == EEcoActionEnd::Failed && Hungry.FailedTargets.IsEmpty() && Hungry.FailedActions.Num() == 1);

	FEcoTestActionCalls Naps;
	FEcoTestAction Nap = MakeActionFor(Naps, TAG_TargetTest_Fed, 1, false);
	Nap.bFails = true;
	Nap.bBlamesTarget = true;
	FEcoAgentState Sleeper = MakePlanningCreature(*Legs, { Nap }, { TAG_TargetTest_Fed });
	RunTargetFrames(Sleeper, Targets, 0, 5);
	TestTrue(TEXT("Nor any for a failed action that works on none: the action is, whatever it blames"), Naps.LastEnd == EEcoActionEnd::Failed && Sleeper.FailedTargets.IsEmpty() && Sleeper.FailedActions.Num() == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_OnlyTheGoalsOwnKindsAreLookedFor, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.OnlyTheGoalsOwnKindsAreLookedFor", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_OnlyTheGoalsOwnKindsAreLookedFor::RunTest(const FString& Parameters)
{
	const FVector PondPlace(0.0, 300.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = PondPlace });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	TArray<FEcoTargetHandle> Tried;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeBlocked(Calls, Tried), MakeUseOf(Calls, TAG_TargetTest_Water, TAG_TargetTest_Washed) }, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Washed });
	Rabbit.Definitions.Goals[0].Weight = 10.f;

	// Planned, started, and failed at its first tick.
	RunTargetFrames(Rabbit, Targets, 0, 3);
	TestTrue(TEXT("The first plant failed, and the goal goes for the second in the same update"), Tried == TArray<FEcoTargetHandle>{ First } && Rabbit.RunningPlan.Goal == 0 && GetHeldTarget(Rabbit, 0) == Second);
	TestTrue(TEXT("The water, which that goal cannot use, is not looked for"), GetOutcome(Rabbit, 1) == EEcoTargetSelectionOutcome::NotLookedFor && !Legs->ReachQueries.Contains(PondPlace));
	return true;
}

#endif
