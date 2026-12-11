// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoSimTests.h"
#include "Locomotion/EcoPathFollowingResult.h"
#include "Misc/AutomationTest.h"
#include "Navigation/PathFollowingComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPathFollowingResultTest_EveryResultHasAStatus, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.EveryResultHasAStatus", EcoSimTests::TestFlags)

bool FEcoPathFollowingResultTest_EveryResultHasAStatus::RunTest(const FString& Parameters)
{
	const auto Expect = [this](const TCHAR* What, const FPathFollowingResult& Result, const EEcoMoveState State, const FName Reason)
	{
		const FEcoMoveStatus Status = EcoNavMesh::ToMoveStatus(Result);
		TestTrue(What, Status.State == State);
		TestEqual(What, Status.FailureReason, Reason);
	};

	Expect(TEXT("Reaching the destination arrives"), FPathFollowingResult(EPathFollowingResult::Success, FPathFollowingResultFlags::None), EEcoMoveState::Arrived, NAME_None);
	Expect(TEXT("The engine's block detection means stuck"), FPathFollowingResult(EPathFollowingResult::Blocked, FPathFollowingResultFlags::None), EEcoMoveState::Failed, EcoMoveFailure::Stuck);
	Expect(TEXT("An invalid request has no path"), FPathFollowingResult(EPathFollowingResult::Invalid, FPathFollowingResultFlags::None), EEcoMoveState::Failed, EcoMoveFailure::NoPath);
	Expect(TEXT("A failed repath, as when a followed target walks out of reach, has no path"), FPathFollowingResult(EPathFollowingResult::Aborted, FPathFollowingResultFlags::InvalidPath), EEcoMoveState::Failed, EcoMoveFailure::NoPath);
	Expect(TEXT("Another system's move on the same controller interrupts"), FPathFollowingResult(EPathFollowingResult::Aborted, FPathFollowingResultFlags::NewRequest), EEcoMoveState::Failed, EcoMoveFailure::Interrupted);
	Expect(TEXT("So does another system stopping the controller"), FPathFollowingResult(EPathFollowingResult::Aborted, FPathFollowingResultFlags::UserAbort), EEcoMoveState::Failed, EcoMoveFailure::Interrupted);
	Expect(TEXT("And leaving the path after someone else paused the move"), FPathFollowingResult(EPathFollowingResult::OffPath, FPathFollowingResultFlags::None), EEcoMoveState::Failed, EcoMoveFailure::Interrupted);
	return true;
}

#endif
