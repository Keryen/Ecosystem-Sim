// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoSimTests.h"
#include "Locomotion/EcoMoveTracker.h"
#include "Misc/AutomationTest.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_NewMoveIsMoving, "EcoSim.Locomotion.Tracker.NewMoveIsMoving", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_NewMoveIsMoving::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	const FEcoMoveId Walk = Tracker.Begin();

	TestTrue(TEXT("A new move has an id"), Walk.IsValid());
	TestTrue(TEXT("And is moving"), Tracker.GetStatus(Walk).State == EEcoMoveState::Moving);
	TestTrue(TEXT("The default id names no move"), !FEcoMoveId().IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_FinalStatusIsKept, "EcoSim.Locomotion.Tracker.FinalStatusIsKept", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_FinalStatusIsKept::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Arriving;
	const FEcoMoveId ToWater = Arriving.Begin();
	Arriving.Arrive();

	TestTrue(TEXT("A move that arrives reads Arrived"), Arriving.GetStatus(ToWater).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("Every time it is read, until a newer move replaces it"), Arriving.GetStatus(ToWater).State == EEcoMoveState::Arrived);

	FEcoMoveTracker Failing;
	const FEcoMoveId ToFood = Failing.Begin();
	Failing.Fail(EcoMoveFailure::NoPath);
	const FEcoMoveStatus Failed = Failing.GetStatus(ToFood);

	TestTrue(TEXT("A move that fails reads Failed"), Failed.State == EEcoMoveState::Failed);
	TestEqual(TEXT("With its reason"), Failed.FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_FirstResultStands, "EcoSim.Locomotion.Tracker.FirstResultStands", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_FirstResultStands::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	const FEcoMoveId ToWater = Tracker.Begin();
	Tracker.Arrive();
	Tracker.Fail(EcoMoveFailure::Stuck);

	TestTrue(TEXT("A failure after arriving is ignored"), Tracker.GetStatus(ToWater).State == EEcoMoveState::Arrived);
	TestFalse(TEXT("Stopping a move that already arrived does nothing"), Tracker.Stop(ToWater));
	TestTrue(TEXT("So it still reads Arrived"), Tracker.GetStatus(ToWater).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_NewerMoveReplacesOlder, "EcoSim.Locomotion.Tracker.NewerMoveReplacesOlder", EcoSimTests::TestFlags)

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

	Tracker.Arrive();
	const FEcoMoveId ToBurrow = Tracker.Begin();

	TestEqual(TEXT("A move that arrived also reads Replaced once a newer one begins: only the latest keeps its result"), Tracker.GetStatus(ToFood).FailureReason, EcoMoveFailure::Replaced);
	TestTrue(TEXT("And the newest is moving"), Tracker.GetStatus(ToBurrow).State == EEcoMoveState::Moving);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_StopActsOnlyOnCurrentMove, "EcoSim.Locomotion.Tracker.StopActsOnlyOnCurrentMove", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoMoveTrackerTest_UnknownIdIsRefused, "EcoSim.Locomotion.Tracker.UnknownIdIsRefused", EcoSimTests::TestFlags)

bool FEcoMoveTrackerTest_UnknownIdIsRefused::RunTest(const FString& Parameters)
{
	FEcoMoveTracker Tracker;
	const FEcoMoveId ToWater = Tracker.Begin();
	const FEcoMoveId NeverIssued{ ToWater.Value + 1 };

	// Two refusals, each logged; the ensure fires once per session, so it is only swallowed.
	AddExpectedMessagePlain(TEXT("was never issued by this locomotion"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("was never issued by this locomotion")) != nullptr; });
	const FEcoMoveStatus NoMove = Tracker.GetStatus(FEcoMoveId());
	const FEcoMoveStatus Future = Tracker.GetStatus(NeverIssued);

	TestTrue(TEXT("The default id reads Failed"), NoMove.State == EEcoMoveState::Failed && NoMove.FailureReason == EcoMoveFailure::UnknownMove);
	TestTrue(TEXT("So does an id past the latest"), Future.State == EEcoMoveState::Failed && Future.FailureReason == EcoMoveFailure::UnknownMove);
	TestTrue(TEXT("Neither touches the current move"), Tracker.GetStatus(ToWater).State == EEcoMoveState::Moving);
	return true;
}

#endif
