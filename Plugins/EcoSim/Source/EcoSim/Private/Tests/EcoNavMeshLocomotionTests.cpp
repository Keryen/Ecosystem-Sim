// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "AIController.h"
#include "EcoSimTests.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Locomotion/EcoGaitTags.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Misc/AutomationTest.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

// These run in worlds without a NavMesh, so every move that gets as far as the engine fails; moves that succeed are
// tested in a world with a NavMesh.

namespace
{
	/** Somewhere far from the world origin, where a spawned actor stands. */
	const FVector FarAway(10000.0, 0.0, 0.0);

	/** A character possessed by an AI controller, with a NavMesh locomotion. */
	UEcoNavMeshLocomotionComponent* SpawnWalker(UWorld& World)
	{
		ACharacter* const Rabbit = World.SpawnActor<ACharacter>();
		World.SpawnActor<AAIController>()->Possess(Rabbit);
		UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Rabbit);
		Legs->RegisterComponent();
		return Legs;
	}

	/** Orders a move to Location. */
	FEcoMoveId MoveToPoint(IEcoLocomotion& Locomotion, const FVector& Location, const FGameplayTag Gait = FGameplayTag())
	{
		FEcoMoveRequest Request;
		Request.Location = Location;
		Request.Gait = Gait;
		return Locomotion.MoveTo(Request);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_FailsWithoutAIController, "EcoSim.Locomotion.NavMesh.FailsWithoutAIController", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_FailsWithoutMovementComponent, "EcoSim.Locomotion.NavMesh.FailsWithoutMovementComponent", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_WarnsOncePerReason, "EcoSim.Locomotion.NavMesh.WarnsOncePerReason", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_NegativeRadiusIsRefused, "EcoSim.Locomotion.NavMesh.NegativeRadiusIsRefused", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_NegativeRadiusIsRefused::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);
	FEcoMoveRequest TooClose;
	TooClose.Location = FarAway;
	TooClose.AcceptanceRadius = -5.f;

	// An action bug, so it also ensures; the move goes on with a radius of 0.
	AddExpectedMessagePlain(TEXT("was given an acceptance radius of -5.0"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("acceptance radius")) != nullptr; });
	Legs->MoveTo(TooClose);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_FailsWithoutNavigationSystem, "EcoSim.Locomotion.NavMesh.FailsWithoutNavigationSystem", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_GoneTargetFailsAtOnce, "EcoSim.Locomotion.NavMesh.GoneTargetFailsAtOnce", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_UnreachablePointFailsWithNoPath, "EcoSim.Locomotion.NavMesh.UnreachablePointFailsWithNoPath", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_UnreachablePointFailsWithNoPath::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FarAway));

	TestTrue(TEXT("A move the engine cannot path fails at once"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("With NoPath"), Status.FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_GaitIsEmptyWhenNotMoving, "EcoSim.Locomotion.NavMesh.GaitIsEmptyWhenNotMoving", EcoSimTests::TestFlags)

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

#endif
