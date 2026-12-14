// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "EcoSimTests.h"
#include "EcoTestLocomotion.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Locomotion/EcoGaitTags.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Misc/AutomationTest.h"
#include "Navigation/PathFollowingComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

// These run in worlds without a NavMesh, so every move fails before the creature takes a step; moves that succeed are
// tested in a world with a NavMesh.

namespace
{
	using EcoSimTests::MoveToPoint;
	using EcoSimTests::SpawnWalker;

	/** Somewhere far from the world origin, where a spawned actor stands. */
	const FVector FarAway(10000.0, 0.0, 0.0);
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_FailsWithoutAIController, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.FailsWithoutAIController", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_FailsWithoutAIController::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	AActor* const Rock = TestWorld.World->SpawnActor<AActor>();
	UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Rock);
	Legs->RegisterComponent();

	// Warned once per creature, however often it is ordered to move.
	AddExpectedMessagePlain(TEXT("cannot move: it is not a pawn possessed by an AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	MoveToPoint(*Legs, FarAway);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FarAway));

	TestTrue(TEXT("A creature with no AI controller fails its move at once"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Saying why"), Status.FailureReason, EcoNavMeshFailure::NoController);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_FailsWithoutMovementComponent, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.FailsWithoutMovementComponent", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_FailsWithoutMovementComponent::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	APawn* const Statue = TestWorld.World->SpawnActor<APawn>();
	TestWorld.World->SpawnActor<AAIController>()->Possess(Statue);
	UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Statue);
	Legs->RegisterComponent();

	AddExpectedMessagePlain(TEXT("cannot move: its pawn has no movement component"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FarAway));

	TestTrue(TEXT("A pawn with no movement component fails its move at once"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Saying why"), Status.FailureReason, EcoNavMeshFailure::NoMovement);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_WarnsOncePerReason, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.WarnsOncePerReason", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_WarnsOncePerReason::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	APawn* const Statue = TestWorld.World->SpawnActor<APawn>();
	UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Statue);
	Legs->RegisterComponent();

	// Fixing one problem and hitting the next still tells the designer about the next.
	AddExpectedMessagePlain(TEXT("cannot move: it is not a pawn possessed by an AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	AddExpectedMessagePlain(TEXT("cannot move: its pawn has no movement component"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	MoveToPoint(*Legs, FarAway);
	MoveToPoint(*Legs, FarAway);
	TestWorld.World->SpawnActor<AAIController>()->Possess(Statue);
	MoveToPoint(*Legs, FarAway);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FarAway));

	TestEqual(TEXT("Each reason still fails every move"), Status.FailureReason, EcoNavMeshFailure::NoMovement);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_FailsWithoutNavigationSystem, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.FailsWithoutNavigationSystem", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_FailsWithoutNavigationSystem::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);

	AddExpectedMessagePlain(TEXT("cannot move: its world has no navigation system"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FarAway));

	TestTrue(TEXT("In a world with no navigation system, a move fails at once instead of reading as arrived"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Saying why"), Status.FailureReason, EcoNavMeshFailure::NoNavigation);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_GaitIsEmptyWhenNotMoving, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.GaitIsEmptyWhenNotMoving", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_GaitIsEmptyWhenNotMoving::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);

	TestFalse(TEXT("Before any move, the creature has no gait"), Legs->GetCurrentGait().IsValid());

	// With no NavMesh in this world, any move ends at once.
	AddExpectedMessagePlain(TEXT("cannot move: its world has no NavMesh,"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEcoMoveId Flee = MoveToPoint(*Legs, FarAway, TAG_Gait_Run);

	TestTrue(TEXT("The move asking to run ended at once"), Legs->GetStatus(Flee).State == EEcoMoveState::Failed);
	TestFalse(TEXT("So the animation sees no gait, even though the move asked for one"), Legs->GetCurrentGait().IsValid());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_PointQueryWithoutAIControllerSaysWhy, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.PointQueryWithoutAIControllerSaysWhy", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_PointQueryWithoutAIControllerSaysWhy::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	APawn* const Statue = TestWorld.World->SpawnActor<APawn>();
	UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Statue);
	Legs->RegisterComponent();

	// Warned by the query itself, once however often it is asked: an action can fail on the reason without ever moving.
	AddExpectedMessagePlain(TEXT("cannot move: it is not a pawn possessed by an AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Legs->FindRandomReachablePoint(500.f);
	const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(500.f);

	TestFalse(TEXT("A creature with no AI controller finds no point"), Point.Location.IsSet());
	TestEqual(TEXT("Saying why, so the action can fail with the real cause"), Point.FailureReason, EcoNavMeshFailure::NoController);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_PointQueryAndMovesShareTheirWarning, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.PointQueryAndMovesShareTheirWarning", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_PointQueryAndMovesShareTheirWarning::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	APawn* const Statue = TestWorld.World->SpawnActor<APawn>();
	UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Statue);
	Legs->RegisterComponent();

	AddExpectedMessagePlain(TEXT("cannot move: it is not a pawn possessed by an AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Legs->FindRandomReachablePoint(500.f);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FarAway));

	TestEqual(TEXT("A move after the query fails for the same reason, without warning again"), Status.FailureReason, EcoNavMeshFailure::NoController);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_PointQueryWithoutNavigationSystemSaysWhy, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.PointQueryWithoutNavigationSystemSaysWhy", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_PointQueryWithoutNavigationSystemSaysWhy::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);

	AddExpectedMessagePlain(TEXT("cannot move: its world has no navigation system"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(500.f);

	TestFalse(TEXT("In a world with no navigation system, no point is found"), Point.Location.IsSet());
	TestEqual(TEXT("Saying why"), Point.FailureReason, EcoNavMeshFailure::NoNavigation);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_PointQueryWithoutNavMeshSaysWhy, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.PointQueryWithoutNavMeshSaysWhy", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_PointQueryWithoutNavMeshSaysWhy::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);

	AddExpectedMessagePlain(TEXT("cannot move: its world has no NavMesh,"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(500.f);
	Legs->FindRandomReachablePoint(500.f);

	TestFalse(TEXT("With a navigation system but no NavMesh, no point is found"), Point.Location.IsSet());
	TestEqual(TEXT("Saying why, so an action fails at once instead of trying elsewhere"), Point.FailureReason, EcoNavMeshFailure::NoNavMesh);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_MoveWithoutNavMeshSaysWhy, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.MoveWithoutNavMeshSaysWhy", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_MoveWithoutNavMeshSaysWhy::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);
	FEcoMoveRequest Request;
	Request.Location = FVector(500.0, 0.0, 0.0);

	AddExpectedMessagePlain(TEXT("cannot move: its world has no NavMesh,"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	TestEqual(TEXT("With a navigation system but no NavMesh, a move fails at once, saying why"), Legs->GetStatus(Legs->MoveTo(Request)).FailureReason, EcoNavMeshFailure::NoNavMesh);
	TestEqual(TEXT("Every time, with one warning per creature"), Legs->GetStatus(Legs->MoveTo(Request)).FailureReason, EcoNavMeshFailure::NoNavMesh);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_LatestMoveIsTheLastOrder, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.LatestMoveIsTheLastOrder", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_LatestMoveIsTheLastOrder::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);
	TestFalse(TEXT("Before the first order there is no latest move"), Legs->GetLatestMove().IsValid());

	// With no NavMesh in this world, every order is refused at once; a refused order is still the latest.
	AddExpectedMessagePlain(TEXT("cannot move: its world has no NavMesh,"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	MoveToPoint(*Legs, FarAway);
	const FEcoMoveId Second = MoveToPoint(*Legs, FarAway);

	TestTrue(TEXT("The latest move is the last order"), Legs->GetLatestMove() == Second);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_EveryResultHasAStatus, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.EveryResultHasAStatus", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_EveryResultHasAStatus::RunTest(const FString& Parameters)
{
	const auto Expect = [this](const TCHAR* What, const FPathFollowingResult& Result, const EEcoMoveState State, const FName Reason)
	{
		const FEcoMoveStatus Status = UEcoNavMeshLocomotionComponent::ToMoveStatus(Result);
		TestTrue(What, Status.State == State);
		TestEqual(What, Status.FailureReason, Reason);
	};

	Expect(TEXT("Reaching the destination arrives"), FPathFollowingResult(EPathFollowingResult::Success, FPathFollowingResultFlags::None), EEcoMoveState::Arrived, NAME_None);
	Expect(TEXT("The engine's block detection means stuck"), FPathFollowingResult(EPathFollowingResult::Blocked, FPathFollowingResultFlags::None), EEcoMoveState::Failed, EcoMoveFailure::Stuck);
	Expect(TEXT("An invalid request has no path"), FPathFollowingResult(EPathFollowingResult::Invalid, FPathFollowingResultFlags::None), EEcoMoveState::Failed, EcoMoveFailure::NoPath);
	Expect(TEXT("A path that became unusable, as when a repath finds no path at all, has no path"), FPathFollowingResult(EPathFollowingResult::Aborted, FPathFollowingResultFlags::InvalidPath), EEcoMoveState::Failed, EcoMoveFailure::NoPath);
	Expect(TEXT("Another system's move on the same controller interrupts"), FPathFollowingResult(EPathFollowingResult::Aborted, FPathFollowingResultFlags::NewRequest), EEcoMoveState::Failed, EcoMoveFailure::Interrupted);
	Expect(TEXT("So does another system stopping the controller"), FPathFollowingResult(EPathFollowingResult::Aborted, FPathFollowingResultFlags::UserAbort), EEcoMoveState::Failed, EcoMoveFailure::Interrupted);
	Expect(TEXT("And leaving the path after someone else paused the move"), FPathFollowingResult(EPathFollowingResult::OffPath, FPathFollowingResultFlags::None), EEcoMoveState::Failed, EcoMoveFailure::Interrupted);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_LocationIsAtTheFeet, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.LocationIsAtTheFeet", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_LocationIsAtTheFeet::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World, FarAway);
	const ACharacter* const Rabbit = CastChecked<ACharacter>(Legs->GetOwner());

	const TOptional<FVector> Location = Legs->GetLocation();
	if (TestTrue(TEXT("A creature has a location"), Location.IsSet()))
	{
		const FVector Feet = Rabbit->GetActorLocation() - FVector(0.0, 0.0, Rabbit->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		TestEqual(TEXT("A Character's is at its feet, where its moves start, not its capsule's centre"), *Location, Feet);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_LocationOfANonPawnIsUnset, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.LocationOfANonPawnIsUnset", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_LocationOfANonPawnIsUnset::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	AActor* const Rock = TestWorld.World->SpawnActor<AActor>(FarAway, FRotator::ZeroRotator);
	UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Rock);
	Legs->RegisterComponent();

	TestFalse(TEXT("On an actor that is not a pawn, the locomotion has no location"), Legs->GetLocation().IsSet());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_ReachTestWithoutAIControllerCannotTell, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.ReachTestWithoutAIControllerCannotTell", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_ReachTestWithoutAIControllerCannotTell::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	APawn* const Statue = TestWorld.World->SpawnActor<APawn>(FarAway, FRotator::ZeroRotator);
	UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Statue);
	Legs->RegisterComponent();

	TestTrue(TEXT("A pawn with no AI controller still has a location"), Legs->GetLocation().IsSet());

	// Warned once, shared with moves and point queries.
	AddExpectedMessagePlain(TEXT("cannot move: it is not a pawn possessed by an AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Legs->CanReach(FVector::ZeroVector);
	const FEcoReachTest Reach = Legs->CanReach(FVector::ZeroVector);

	TestTrue(TEXT("It cannot tell whether any point is reachable"), Reach.Result == EEcoReach::CannotTell);
	TestEqual(TEXT("Saying why"), Reach.FailureReason, EcoNavMeshFailure::NoController);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_ReachTestWithoutNavMeshCannotTell, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.ReachTestWithoutNavMeshCannotTell", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_ReachTestWithoutNavMeshCannotTell::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);

	AddExpectedMessagePlain(TEXT("cannot move: its world has no NavMesh,"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEcoReachTest Reach = Legs->CanReach(FVector(500.0, 0.0, 0.0));

	TestTrue(TEXT("With a navigation system but no NavMesh, it cannot tell"), Reach.Result == EEcoReach::CannotTell);
	TestEqual(TEXT("Saying why"), Reach.FailureReason, EcoNavMeshFailure::NoNavMesh);
	return true;
}

#endif
