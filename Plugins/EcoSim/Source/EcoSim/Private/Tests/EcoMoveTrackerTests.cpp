// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoSimTests.h"
#include "Locomotion/EcoMoveTracker.h"
#include "Misc/AutomationTest.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_NewMoveIsMoving, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.NewMoveIsMoving", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_NewMoveIsMoving::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	TestFalse(TEXT("Before its first move, a locomotion is not moving"), Tracker.IsMoving());
	const FEcoMoveId Walk = Tracker.Begin();

	TestTrue(TEXT("A new move has an id"), Walk.IsValid());
	TestTrue(TEXT("And is moving"), Tracker.GetStatus(Walk).State == EEcoMoveState::Moving);
	TestTrue(TEXT("So the locomotion is moving"), Tracker.IsMoving());
	TestTrue(TEXT("The default id names no move"), !FEcoMoveId().IsValid());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_LatestIsTheLastOrder, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.LatestIsTheLastOrder", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_LatestIsTheLastOrder::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	TestFalse(TEXT("Before the first order there is no latest move"), Tracker.GetLatest().IsValid());

	Tracker.Begin();
	const FEcoMoveId Second = Tracker.Begin();
	Tracker.Arrive(Second);

	TestTrue(TEXT("The latest is the last order, ended or not"), Tracker.GetLatest() == Second);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_FinalStatusIsKept, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.FinalStatusIsKept", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_FinalStatusIsKept::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Arriving;
	const FEcoMoveId ToWater = Arriving.Begin();
	TestTrue(TEXT("Arriving ends the current move"), Arriving.Arrive(ToWater));

	TestTrue(TEXT("A move that arrives reads Arrived"), Arriving.GetStatus(ToWater).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("Every time it is read, until a newer move replaces it"), Arriving.GetStatus(ToWater).State == EEcoMoveState::Arrived);
	TestFalse(TEXT("A locomotion whose move ended is not moving"), Arriving.IsMoving());

	FEcoMoveTracker Failing;
	const FEcoMoveId ToFood = Failing.Begin();
	TestTrue(TEXT("So does failing"), Failing.Fail(ToFood, EcoMoveFailure::NoPath));
	const FEcoMoveStatus Failed = Failing.GetStatus(ToFood);

	TestTrue(TEXT("A move that fails reads Failed"), Failed.State == EEcoMoveState::Failed);
	TestEqual(TEXT("With its reason"), Failed.FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_FirstResultStands, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.FirstResultStands", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_FirstResultStands::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	const FEcoMoveId ToWater = Tracker.Begin();
	Tracker.Arrive(ToWater);

	TestFalse(TEXT("A failure after arriving ends nothing"), Tracker.Fail(ToWater, EcoMoveFailure::Stuck));
	TestTrue(TEXT("A failure after arriving is ignored"), Tracker.GetStatus(ToWater).State == EEcoMoveState::Arrived);
	TestFalse(TEXT("Stopping a move that already arrived does nothing"), Tracker.Stop(ToWater));
	TestTrue(TEXT("So it still reads Arrived"), Tracker.GetStatus(ToWater).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_NewerMoveReplacesOlder, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.NewerMoveReplacesOlder", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_NewerMoveReplacesOlder::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	const FEcoMoveId ToWater = Tracker.Begin();
	const FEcoMoveId ToFood = Tracker.Begin();
	const FEcoMoveStatus Older = Tracker.GetStatus(ToWater);

	TestTrue(TEXT("A newer move gets a new id"), ToFood != ToWater);
	TestTrue(TEXT("The older move reads Failed"), Older.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Because it was replaced"), Older.FailureReason, EcoMoveFailure::Replaced);
	TestTrue(TEXT("The newer move is moving"), Tracker.GetStatus(ToFood).State == EEcoMoveState::Moving);

	Tracker.Arrive(ToFood);
	const FEcoMoveId ToBurrow = Tracker.Begin();

	TestEqual(TEXT("A move that arrived also reads Replaced once a newer one begins: only the latest keeps its result"), Tracker.GetStatus(ToFood).FailureReason, EcoMoveFailure::Replaced);
	TestTrue(TEXT("And the newest is moving"), Tracker.GetStatus(ToBurrow).State == EEcoMoveState::Moving);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_StopActsOnlyOnCurrentMove, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.StopActsOnlyOnCurrentMove", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_StopActsOnlyOnCurrentMove::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Idle;

	TestFalse(TEXT("Stopping with no move does nothing"), Idle.Stop(FEcoMoveId()));

	FEcoMoveTracker Tracker;
	const FEcoMoveId ToWater = Tracker.Begin();
	const FEcoMoveId ToFood = Tracker.Begin();

	TestFalse(TEXT("Stopping a replaced move does nothing"), Tracker.Stop(ToWater));
	TestTrue(TEXT("So the current move keeps moving"), Tracker.GetStatus(ToFood).State == EEcoMoveState::Moving);
	TestTrue(TEXT("Stopping the current move asks the caller to halt the creature"), Tracker.Stop(ToFood));

	const FEcoMoveStatus Stopped = Tracker.GetStatus(ToFood);

	TestTrue(TEXT("The stopped move reads Failed"), Stopped.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Because it was stopped"), Stopped.FailureReason, EcoMoveFailure::Stopped);
	TestFalse(TEXT("Stopping it again does nothing"), Tracker.Stop(ToFood));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_ResultForOlderMoveIsIgnored, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.ResultForOlderMoveIsIgnored", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_ResultForOlderMoveIsIgnored::RunTest(const FString& Parameters)
{
	// The engine reports the old move as aborted inside the call that starts the new one, once that one has begun.
	FEcoMoveTracker Tracker;
	const FEcoMoveId ToWater = Tracker.Begin();
	const FEcoMoveId ToFood = Tracker.Begin();

	TestFalse(TEXT("A failure for the replaced move ends nothing, so the locomotion knows it was its own"), Tracker.Fail(ToWater, EcoMoveFailure::Stuck));
	TestTrue(TEXT("A failure for the replaced move leaves the current one moving"), Tracker.GetStatus(ToFood).State == EEcoMoveState::Moving);


	TestFalse(TEXT("Nor does an arrival for it"), Tracker.Arrive(ToWater));
	TestTrue(TEXT("So the current move is still moving"), Tracker.GetStatus(ToFood).State == EEcoMoveState::Moving);
	TestEqual(TEXT("And the replaced move still reads Replaced"), Tracker.GetStatus(ToWater).FailureReason, EcoMoveFailure::Replaced);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_ResultAfterStopIsIgnored, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.ResultAfterStopIsIgnored", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_ResultAfterStopIsIgnored::RunTest(const FString& Parameters)
{
	// When the agent is halted, the engine reports the move as aborted after the tracker has already stopped it.
	FEcoMoveTracker Tracker;
	const FEcoMoveId ToWater = Tracker.Begin();
	Tracker.Stop(ToWater);

	TestFalse(TEXT("The abort that halting causes ends nothing"), Tracker.Fail(ToWater, EcoMoveFailure::Stuck));
	TestFalse(TEXT("Nor does a late arrival"), Tracker.Arrive(ToWater));
	TestEqual(TEXT("A stopped move keeps reading Stopped whatever result follows"), Tracker.GetStatus(ToWater).FailureReason, EcoMoveFailure::Stopped);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_NeverIssuedIdIsRefusedByEveryCall, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.NeverIssuedIdIsRefusedByEveryCall", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_NeverIssuedIdIsRefusedByEveryCall::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	const FEcoMoveId ToWater = Tracker.Begin();
	const FEcoMoveId NeverIssued{ ToWater.Value + 1 };

	// The warning is logged every time, so it is counted. The ensure fires once per session, so it is only silenced.
	AddExpectedMessagePlain(TEXT("which this locomotion never issued"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 3);
	const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("which this locomotion never issued")) != nullptr; });

	TestFalse(TEXT("An arrival for an id past the latest is refused"), Tracker.Arrive(NeverIssued));
	TestFalse(TEXT("So is a failure"), Tracker.Fail(NeverIssued, EcoMoveFailure::Stuck));
	TestFalse(TEXT("And a stop"), Tracker.Stop(NeverIssued));
	TestTrue(TEXT("None of them touches the current move"), Tracker.GetStatus(ToWater).State == EEcoMoveState::Moving);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_DefaultIdIsIgnoredOnlyByStop, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.DefaultIdIsIgnoredOnlyByStop", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_DefaultIdIsIgnoredOnlyByStop::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	const FEcoMoveId ToWater = Tracker.Begin();

	// An action that never ordered a move has a default id, and its End may still stop it. That is correct use.
	TestFalse(TEXT("Stopping with the default id ends nothing"), Tracker.Stop(FEcoMoveId()));

	// A locomotion that reports a result for no move has lost its move's id, and that move would never end.
	AddExpectedMessagePlain(TEXT("which this locomotion never issued"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("which this locomotion never issued")) != nullptr; });

	TestFalse(TEXT("An arrival for the default id is refused"), Tracker.Arrive(FEcoMoveId()));
	TestFalse(TEXT("So is a failure"), Tracker.Fail(FEcoMoveId(), EcoMoveFailure::Stuck));
	TestTrue(TEXT("And the current move is still moving"), Tracker.GetStatus(ToWater).State == EEcoMoveState::Moving);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_UnknownIdIsRefused, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.UnknownIdIsRefused", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_UnknownIdIsRefused::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	const FEcoMoveId ToWater = Tracker.Begin();
	const FEcoMoveId NeverIssued{ ToWater.Value + 1 };

	// The warning is logged every time, so it is counted. The ensure fires once per session, so it is only silenced.
	AddExpectedMessagePlain(TEXT("which this locomotion never issued"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("which this locomotion never issued")) != nullptr; });
	const FEcoMoveStatus NoMove = Tracker.GetStatus(FEcoMoveId());
	const FEcoMoveStatus Future = Tracker.GetStatus(NeverIssued);

	TestTrue(TEXT("The default id reads Failed"), NoMove.State == EEcoMoveState::Failed && NoMove.FailureReason == EcoMoveFailure::UnknownMove);
	TestTrue(TEXT("So does an id past the latest"), Future.State == EEcoMoveState::Failed && Future.FailureReason == EcoMoveFailure::UnknownMove);
	TestTrue(TEXT("Neither touches the current move"), Tracker.GetStatus(ToWater).State == EEcoMoveState::Moving);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_RefusalNamesTheCreature, EcoSimTests::FTestBase, "EcoSim.Locomotion.Tracker.RefusalNamesTheCreature", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_RefusalNamesTheCreature::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	Tracker.SetOwnerName(TEXT("Rabbit"));

	AddExpectedMessagePlain(TEXT("GetStatus was given move 1, which Rabbit's locomotion never issued"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("never issued")) != nullptr; });

	TestEqual(TEXT("A named tracker still refuses an id it never issued"), Tracker.GetStatus(FEcoMoveId{ 1 }).FailureReason, EcoMoveFailure::UnknownMove);
	return true;
}

#endif
