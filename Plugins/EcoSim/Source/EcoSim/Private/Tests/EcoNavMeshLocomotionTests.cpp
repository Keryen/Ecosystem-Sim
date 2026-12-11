// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "AIController.h"
#include "EcoSimTests.h"
#include "EcoTestLocomotion.h"
#include "GameFramework/Pawn.h"
#include "Locomotion/EcoGaitTags.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// These run in worlds without a NavMesh, so every move that gets as far as the engine fails; moves that succeed are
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_GoneTargetFailsAtOnce, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.GoneTargetFailsAtOnce", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_GoneTargetFailsAtOnce::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);
	FEcoMoveRequest ToEatenCarrot;
	ToEatenCarrot.SetTargetActor(nullptr);
	const FEcoMoveStatus Status = Legs->GetStatus(Legs->MoveTo(ToEatenCarrot));

	TestTrue(TEXT("A move to a target that is already gone fails at once"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Because the target is gone, not because of where Location points"), Status.FailureReason, EcoMoveFailure::TargetGone);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_UnreachablePointFailsWithNoPath, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.UnreachablePointFailsWithNoPath", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_UnreachablePointFailsWithNoPath::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FarAway));

	TestTrue(TEXT("A move the engine cannot path fails at once"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("With NoPath"), Status.FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_GaitIsEmptyWhenNotMoving, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.GaitIsEmptyWhenNotMoving", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_GaitIsEmptyWhenNotMoving::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);

	TestFalse(TEXT("Before any move, the creature has no gait"), Legs->GetCurrentGait().IsValid());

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

	// The query and the moves share one warning per reason.
	AddExpectedMessagePlain(TEXT("cannot move: it is not a pawn possessed by an AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Legs->FindRandomReachablePoint(500.f);
	const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(500.f);
	MoveToPoint(*Legs, FarAway);

	TestFalse(TEXT("A creature with no AI controller finds no point"), Point.Location.IsSet());
	TestEqual(TEXT("Saying why, so the action can fail with the real cause"), Point.FailureReason, EcoNavMeshFailure::NoController);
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_PointQueryWithoutNavMeshFindsNone, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMesh.PointQueryWithoutNavMeshFindsNone", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_PointQueryWithoutNavMeshFindsNone::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);

	const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(500.f);

	TestFalse(TEXT("With a navigation system but no NavMesh, no point is found"), Point.Location.IsSet());
	TestEqual(TEXT("With NoReachablePoint"), Point.FailureReason, EcoMoveFailure::NoReachablePoint);
	return true;
}

#endif
