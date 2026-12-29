// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "EcoSimTests.h"
#include "EcoTestLocomotion.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Misc/AutomationTest.h"
#include "Navigation/PathFollowingComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

// These tests run in worlds without a NavMesh, so every move fails before the agent takes a step.
// EcoNavMeshWorldTests.cpp tests the moves that succeed.

namespace
{
	using EcoSimTests::MoveToPoint;
	using EcoSimTests::SpawnWalker;

	/** A place far from the world's origin, where spawned actors stand. */
	const FVector FarAway(10000.0, 0.0, 0.0);
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_NothingWorksWithoutAIController, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.NothingWorksWithoutAIController", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_NothingWorksWithoutAIController::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UWorld& World = *TestWorld.World;
	const auto AddLegs = [](AActor* const Owner)
	{
		UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Owner);
		Legs->RegisterComponent();
		return Legs;
	};

	// Four agents. Each logs one warning, at the first thing it is asked.
	AddExpectedMessagePlain(TEXT("cannot move: it is not a pawn possessed by an AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 4);

	UEcoNavMeshLocomotionComponent* const Rock = AddLegs(World.SpawnActor<AActor>());
	MoveToPoint(*Rock, FarAway);
	const FEcoMoveStatus Move = Rock->GetStatus(MoveToPoint(*Rock, FarAway));
	TestTrue(TEXT("An agent with no AI controller fails its move at once"), Move.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Saying why"), Move.FailureReason, EcoNavMeshFailure::NoController);

	UEcoNavMeshLocomotionComponent* const Statue = AddLegs(World.SpawnActor<APawn>());
	Statue->FindRandomReachablePoint(500.f);
	const FEcoReachablePoint Point = Statue->FindRandomReachablePoint(500.f);
	TestFalse(TEXT("It finds no point"), Point.Location.IsSet());
	TestEqual(TEXT("Saying why, so the action can fail with the real cause without ever moving"), Point.FailureReason, EcoNavMeshFailure::NoController);

	UEcoNavMeshLocomotionComponent* const FarStatue = AddLegs(World.SpawnActor<APawn>(FarAway, FRotator::ZeroRotator));
	FarStatue->CanReach(FVector::ZeroVector);
	const FEcoReachTest Reach = FarStatue->CanReach(FVector::ZeroVector);
	TestTrue(TEXT("It cannot tell whether any point is reachable"), Reach.Result == EEcoReach::CannotTell);
	TestEqual(TEXT("Saying why"), Reach.FailureReason, EcoNavMeshFailure::NoController);
	TestFalse(TEXT("No move of its would arrive, so it is at no place, not even where it stands"), FarStatue->IsAt(FVector::ZeroVector));

	UEcoNavMeshLocomotionComponent* const AskedTwice = AddLegs(World.SpawnActor<APawn>());
	AskedTwice->FindRandomReachablePoint(500.f);
	TestEqual(TEXT("A move after a query fails for the same reason, without warning again"), AskedTwice->GetStatus(MoveToPoint(*AskedTwice, FarAway)).FailureReason, EcoNavMeshFailure::NoController);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_WarnsOncePerReason, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.WarnsOncePerReason", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_WarnsOncePerReason::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	APawn* const Statue = TestWorld.World->SpawnActor<APawn>();
	UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Statue);
	Legs->RegisterComponent();

	// A designer who fixes one problem and then has another is told about that one too.
	AddExpectedMessagePlain(TEXT("cannot move: it is not a pawn possessed by an AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	AddExpectedMessagePlain(TEXT("cannot move: its pawn has no movement component"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	MoveToPoint(*Legs, FarAway);
	MoveToPoint(*Legs, FarAway);
	TestWorld.World->SpawnActor<AAIController>()->Possess(Statue);
	MoveToPoint(*Legs, FarAway);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FarAway));

	TestTrue(TEXT("Each reason still fails every move at once"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Saying why"), Status.FailureReason, EcoNavMeshFailure::NoMovement);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_NothingWorksWithoutNavigationSystem, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.NothingWorksWithoutNavigationSystem", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_NothingWorksWithoutNavigationSystem::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;

	// Two agents. Each logs one warning, so the query is shown to warn by itself.
	AddExpectedMessagePlain(TEXT("cannot move: its world has no navigation system"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);

	UEcoNavMeshLocomotionComponent* const Mover = SpawnWalker(*TestWorld.World);
	const FEcoMoveStatus Status = Mover->GetStatus(MoveToPoint(*Mover, FarAway));
	TestTrue(TEXT("In a world with no navigation system, a move fails at once instead of reading as arrived"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Saying why"), Status.FailureReason, EcoNavMeshFailure::NoNavigation);
	TestFalse(TEXT("It is at no place, not even where it stands"), Mover->IsAt(FVector::ZeroVector));

	const FEcoReachablePoint Point = SpawnWalker(*TestWorld.World, FarAway)->FindRandomReachablePoint(500.f);
	TestFalse(TEXT("No point is found"), Point.Location.IsSet());
	TestEqual(TEXT("Saying why"), Point.FailureReason, EcoNavMeshFailure::NoNavigation);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_NothingWorksWithoutNavMesh, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.NothingWorksWithoutNavMesh", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_NothingWorksWithoutNavMesh::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);

	// Three agents. Each logs one warning, so each call is shown to warn by itself.
	AddExpectedMessagePlain(TEXT("cannot move: its world has no NavMesh,"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 3);

	UEcoNavMeshLocomotionComponent* const Tester = SpawnWalker(*TestWorld.World);
	const FEcoReachTest Reach = Tester->CanReach(FVector(500.0, 0.0, 0.0));
	TestTrue(TEXT("With a navigation system but no NavMesh, an agent cannot tell what it can reach"), Reach.Result == EEcoReach::CannotTell);
	TestEqual(TEXT("Saying why"), Reach.FailureReason, EcoNavMeshFailure::NoNavMesh);
	TestFalse(TEXT("It is at no place, not even where it stands"), Tester->IsAt(FVector::ZeroVector));

	UEcoNavMeshLocomotionComponent* const Mover = SpawnWalker(*TestWorld.World, FVector(0.0, 1000.0, 0.0));
	TestEqual(TEXT("A move fails at once, saying why"), Mover->GetStatus(MoveToPoint(*Mover, FarAway)).FailureReason, EcoNavMeshFailure::NoNavMesh);
	TestEqual(TEXT("Every time"), Mover->GetStatus(MoveToPoint(*Mover, FarAway)).FailureReason, EcoNavMeshFailure::NoNavMesh);

	UEcoNavMeshLocomotionComponent* const Seeker = SpawnWalker(*TestWorld.World, FVector(0.0, 2000.0, 0.0));
	const FEcoReachablePoint Point = Seeker->FindRandomReachablePoint(500.f);
	Seeker->FindRandomReachablePoint(500.f);
	TestFalse(TEXT("No point is found"), Point.Location.IsSet());
	TestEqual(TEXT("Saying why, so an action fails at once instead of trying elsewhere"), Point.FailureReason, EcoNavMeshFailure::NoNavMesh);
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

#endif
