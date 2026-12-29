// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "AIController.h"
#include "EcoNavMeshTestWorld.h"
#include "EcoTestLocomotion.h"
#include "EcoTestNavigation.h"
#include "GameFramework/Character.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Misc/AutomationTest.h"
#include "Navigation/PathFollowingComponent.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

// Agents here walk on a NavMesh, so these tests tick the world, for a few seconds of game time each.

namespace
{
	using EcoSimTests::MoveToPoint;
	using EcoSimTests::SpawnWalker;

	/** How far an agent that should have stopped can still drift, in centimetres. */
	constexpr double StoppedDrift = 20.0;

	/**
	 * The agent's radius as the engine's reach test counts it: 1.1 times a character's capsule radius of 34.
	 * An agent arrives within this plus the acceptance radius.
	 * It walks at most 20 cm per tick, so it stops in the last 20 cm before that limit.
	 */
	constexpr double ReachRadius = 34.0 * 1.1;

	/** Where a character stands on the test ground: the centre of its capsule, a little above its half height. */
	FVector StandingAt(const double X, const double Y)
	{
		return FVector(X, Y, 100.0);
	}

	/** Where an agent stands, with its height set to 0. */
	FVector Where(const AActor& Creature)
	{
		return Creature.GetActorLocation() * FVector(1.0, 1.0, 0.0);
	}

	/** The agent's path following component, which an animation locks to hold the agent in place. */
	UPathFollowingComponent& PathFollowingOf(const UEcoNavMeshLocomotionComponent& Legs)
	{
		return *CastChecked<AAIController>(Legs.GetOwner()->GetInstigatorController())->GetPathFollowingComponent();
	}

	/** Returns a check that is true once the move has ended, in any way. */
	auto Ended(const UEcoNavMeshLocomotionComponent& Legs, const FEcoMoveId Id)
	{
		return [&Legs, Id] { return Legs.GetStatus(Id).State != EEcoMoveState::Moving; };
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_MoveArrives, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.MoveArrives", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_MoveArrives::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	Legs->DefaultAcceptanceRadius = 150.f;
	const FVector Burrow(800.0, 300.0, 0.0);

	const FEcoMoveId Home = MoveToPoint(*Legs, Burrow);

	TestTrue(TEXT("A reachable point starts a move"), Legs->GetStatus(Home).State == EEcoMoveState::Moving);
	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Home), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Home).State == EEcoMoveState::Arrived);
	const double Distance = FVector::Dist2D(Where(*Legs->GetOwner()), Burrow);
	TestTrue(TEXT("Within the default acceptance radius of the point, counted from the creature's body"), Distance <= 150.0 + ReachRadius);
	TestTrue(TEXT("Stopping as soon as its body is that close, not its centre"), Distance > 150.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ActionRadiusIsUsed, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ActionRadiusIsUsed", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ActionRadiusIsUsed::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FVector Fox(1200.0, 0.0, 0.0);
	FEcoMoveRequest KeepAway;
	KeepAway.Location = Fox;
	KeepAway.AcceptanceRadius = 400.f;

	const FEcoMoveId Id = Legs->MoveTo(KeepAway);

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	const double Distance = FVector::Dist2D(Where(*Legs->GetOwner()), Fox);
	TestTrue(TEXT("Stopping at the action's radius, counted from the creature's body"), Distance <= 400.0 + ReachRadius);
	TestTrue(TEXT("Not walking on to the default one, nor counting from its centre"), Distance > 400.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_NegativeRadiusMovesWithZero, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.NegativeRadiusMovesWithZero", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_NegativeRadiusMovesWithZero::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FVector Burrow(800.0, 300.0, 0.0);
	FEcoMoveRequest TooClose;
	TooClose.Location = Burrow;
	TooClose.AcceptanceRadius = -5.f;

	// This is an error in the action's code, so it also raises an ensure.
	// The move goes on with a radius of 0, because the engine would refuse -5.
	AddExpectedMessagePlain(TEXT("was given an acceptance radius of -5.0"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("acceptance radius")) != nullptr; });
	const FEcoMoveId Id = Legs->MoveTo(TooClose);

	TestTrue(TEXT("A negative radius still starts the move"), Legs->GetStatus(Id).State == EEcoMoveState::Moving);
	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("With a radius of 0: its body reaches the point"), FVector::Dist2D(Where(*Legs->GetOwner()), Burrow) <= ReachRadius);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IslandFailsWithNoPath, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.IslandFailsWithNoPath", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_IslandFailsWithNoPath::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// The island has NavMesh, so the point is on it. Only a path to it is missing.
	const FEcoMoveId Id = MoveToPoint(*Legs, EcoSimTests::FNavMeshTestWorld::IslandCentre());

	TestTrue(TEXT("A point no path reaches fails at once, instead of walking to the end of a partial path"), Legs->GetStatus(Id).State == EEcoMoveState::Failed);
	TestEqual(TEXT("With NoPath"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ControllerFilterIsUsed, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ControllerFilterIsUsed", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ControllerFilterIsUsed::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0), AEcoTestFilteredController::StaticClass());

	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(800.0, 0.0, 0.0));

	TestEqual(TEXT("The controller's filter forbids all ordinary NavMesh, so the creature stands off the NavMesh it may use"), Legs->GetStatus(Id).FailureReason, EcoNavMeshFailure::OffNavMesh);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ARefusalOfTheAgentSaysSo, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ARefusalOfTheAgentSaysSo", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ARefusalOfTheAgentSaysSo::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	const FVector Reachable(800.0, 0.0, 0.0);

	// Its feet are 3 m above the NavMesh. Nothing ticks, so it does not fall.
	UEcoNavMeshLocomotionComponent* const Raised = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0) + FVector(0.0, 0.0, 300.0));
	TestEqual(TEXT("A creature off its NavMesh is refused for that, not for want of a path"), Raised->GetStatus(MoveToPoint(*Raised, Reachable)).FailureReason, EcoNavMeshFailure::OffNavMesh);

	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 500.0));
	PathFollowingOf(*Legs).LockResource(EAIRequestPriority::HardScript);
	TestEqual(TEXT("One whose movement is locked is refused for that"), Legs->GetStatus(MoveToPoint(*Legs, Reachable)).FailureReason, EcoNavMeshFailure::MovementLocked);

	PathFollowingOf(*Legs).ClearResourceLock(EAIRequestPriority::HardScript);
	TestTrue(TEXT("Unlocked, it moves"), Legs->GetStatus(MoveToPoint(*Legs, Reachable)).State == EEcoMoveState::Moving);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ALockPausesTheWalk, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ALockPausesTheWalk", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ALockPausesTheWalk::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.5);

	PathFollowingOf(*Legs).LockResource(EAIRequestPriority::HardScript);
	const FVector PausedAt = Where(*Legs->GetOwner());
	NavWorld.TickFor(1.0);
	TestTrue(TEXT("Locked on its way, the agent stands still"), PausedAt.X > 50.0 && FVector::Dist2D(Where(*Legs->GetOwner()), PausedAt) < StoppedDrift);
	TestTrue(TEXT("Its move is only paused"), Legs->GetStatus(Id).State == EEcoMoveState::Moving);

	PathFollowingOf(*Legs).ClearResourceLock(EAIRequestPriority::HardScript);
	NavWorld.TickFor(0.5);
	TestTrue(TEXT("Unlocked, it walks on"), Where(*Legs->GetOwner()).X > PausedAt.X + 50.0);

	PathFollowingOf(*Legs).LockResource(EAIRequestPriority::HardScript);
	const FEcoMoveId Second = MoveToPoint(*Legs, FVector(0.0, 900.0, 0.0));
	TestEqual(TEXT("A new order replaces the paused move"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Replaced);
	TestEqual(TEXT("And is refused for the lock"), Legs->GetStatus(Second).FailureReason, EcoNavMeshFailure::MovementLocked);

	const FVector RefusedAt = Where(*Legs->GetOwner());
	PathFollowingOf(*Legs).ClearResourceLock(EAIRequestPriority::HardScript);
	NavWorld.TickFor(0.5);
	TestTrue(TEXT("So unlocking resumes neither"), FVector::Dist2D(Where(*Legs->GetOwner()), RefusedAt) < StoppedDrift);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_UnlockedAsItIsRefusedItStillSaysLocked, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.UnlockedAsItIsRefusedItStillSaysLocked", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_UnlockedAsItIsRefusedItStillSaysLocked::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	UPathFollowingComponent& PathFollowingComponent = PathFollowingOf(*Legs);
	PathFollowingComponent.LockResource(EAIRequestPriority::HardScript);

	// The engine reports a refused move as finished before it answers the order.
	PathFollowingComponent.OnRequestFinished.AddWeakLambda(&PathFollowingComponent, [&PathFollowingComponent](FAIRequestID, const FPathFollowingResult&)
	{
		PathFollowingComponent.ClearResourceLock(EAIRequestPriority::HardScript);
	});

	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(800.0, 0.0, 0.0));
	TestFalse(TEXT("The lock is gone by the answer"), PathFollowingComponent.IsResourceLocked());
	TestEqual(TEXT("The move still fails for the lock, not for want of a path"), Legs->GetStatus(Id).FailureReason, EcoNavMeshFailure::MovementLocked);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_MovedOffItsPathWhileLockedItIsInterrupted, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.MovedOffItsPathWhileLockedItIsInterrupted", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_MovedOffItsPathWhileLockedItIsInterrupted::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1200.0, 0.0, 0.0));
	NavWorld.TickFor(0.3);

	// Moved onto NavMesh that its path does not cross. There the engine ends a paused move instead of resuming it.
	PathFollowingOf(*Legs).LockResource(EAIRequestPriority::HardScript);
	Legs->GetOwner()->SetActorLocation(StandingAt(0.0, -1500.0));
	NavWorld.TickFor(0.3);
	TestTrue(TEXT("Moved off its path while locked, the move stays paused"), Legs->GetStatus(Id).State == EEcoMoveState::Moving);

	AddExpectedMessagePlain(TEXT("move was interrupted by something else using its AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	PathFollowingOf(*Legs).ClearResourceLock(EAIRequestPriority::HardScript);
	TestEqual(TEXT("Unlocked, it fails as interrupted"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Interrupted);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_StopHaltsTheCreature, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.StopHaltsTheCreature", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_StopHaltsTheCreature::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.5);

	Legs->Stop(Id);

	TestEqual(TEXT("A stopped move reads Stopped"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Stopped);
	const FVector StoppedAt = Where(*Legs->GetOwner());
	NavWorld.TickFor(1.0);
	TestTrue(TEXT("And the creature stays where it stopped"), FVector::Dist2D(Where(*Legs->GetOwner()), StoppedAt) < StoppedDrift);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_NewOrderReplacesMovingOne, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.NewOrderReplacesMovingOne", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_NewOrderReplacesMovingOne::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId ToFood = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.3);

	// The engine reports that the first move was aborted inside this second MoveTo, while the first is still moving.
	const FEcoMoveId Flee = MoveToPoint(*Legs, FVector(0.0, 900.0, 0.0));

	TestEqual(TEXT("The first move reads Replaced"), Legs->GetStatus(ToFood).FailureReason, EcoMoveFailure::Replaced);
	TestTrue(TEXT("The first move's abort does not end the second"), Legs->GetStatus(Flee).State == EEcoMoveState::Moving);

	Legs->Stop(ToFood);

	TestTrue(TEXT("Stopping the old move leaves the new one moving"), Legs->GetStatus(Flee).State == EEcoMoveState::Moving);
	TestTrue(TEXT("The new move ends"), NavWorld.TickUntil(Ended(*Legs, Flee), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Flee).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ARefusedOrderStopsTheOldMove, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ARefusedOrderStopsTheOldMove", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ARefusedOrderStopsTheOldMove::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId ToFood = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.5);

	FEcoMoveRequest ToEatenCarrot;
	ToEatenCarrot.SetTargetActor(nullptr);
	const FEcoMoveId Refused = Legs->MoveTo(ToEatenCarrot);

	TestEqual(TEXT("An order to a target already gone is refused while the agent walks"), Legs->GetStatus(Refused).FailureReason, EcoMoveFailure::TargetGone);
	TestEqual(TEXT("It still replaces the move before it"), Legs->GetStatus(ToFood).FailureReason, EcoMoveFailure::Replaced);
	const FVector StoppedAt = Where(*Legs->GetOwner());
	NavWorld.TickFor(1.0);
	TestTrue(TEXT("So the agent stops, instead of walking on with no move of its own"), FVector::Dist2D(Where(*Legs->GetOwner()), StoppedAt) < StoppedDrift);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_AMoveThatEndsAsItStartsIsInterrupted, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.AMoveThatEndsAsItStartsIsInterrupted", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_AMoveThatEndsAsItStartsIsInterrupted::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0), AEcoTestEndingController::StaticClass());

	AddExpectedMessagePlain(TEXT("move ended as it started"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FVector(800.0, 0.0, 0.0)));

	TestTrue(TEXT("The move does not read as going on, or the agent would wait for it forever"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("It was interrupted, so the agent plans again"), Status.FailureReason, EcoMoveFailure::Interrupted);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ANewControllerMovesTheAgent, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ANewControllerMovesTheAgent", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ANewControllerMovesTheAgent::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UWorld& World = *NavWorld.TestWorld.World;
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(World, StandingAt(0.0, 0.0));
	const FEcoMoveId ToFood = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.3);

	World.SpawnActor<AAIController>()->Possess(CastChecked<APawn>(Legs->GetOwner()));

	TestEqual(TEXT("Another controller taking the agent fails its move"), Legs->GetStatus(ToFood).FailureReason, EcoNavMeshFailure::NoController);
	const FEcoMoveId Flee = MoveToPoint(*Legs, FVector(0.0, 900.0, 0.0));
	TestTrue(TEXT("An order after that ends, as the locomotion listens to the new controller"), NavWorld.TickUntil(Ended(*Legs, Flee), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Flee).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_TargetLeavingFailsTheMove, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.TargetLeavingFailsTheMove", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_TargetLeavingFailsTheMove::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	ACharacter* const Carrot = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(1500.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest ToCarrot;
	ToCarrot.SetTargetActor(Carrot);
	const FEcoMoveId Id = Legs->MoveTo(ToCarrot);
	NavWorld.TickFor(0.5);

	Carrot->Destroy();

	TestEqual(TEXT("A target leaving play fails the move"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::TargetGone);
	const FVector StoppedAt = Where(*Legs->GetOwner());
	NavWorld.TickFor(1.0);
	TestTrue(TEXT("Instead of walking on to where the target was"), FVector::Dist2D(Where(*Legs->GetOwner()), StoppedAt) < StoppedDrift);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RaisedTargetEndsStuck, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RaisedTargetEndsStuck", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RaisedTargetEndsStuck::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// An actor without collision whose pivot is above the ground, like a water trigger placed at the surface.
	AStaticMeshActor* const Water = NavWorld.TestWorld.World->SpawnActor<AStaticMeshActor>(FVector(600.0, 0.0, 200.0), FRotator::ZeroRotator);
	FEcoMoveRequest ToWater;
	ToWater.SetTargetActor(Water);
	const FEcoMoveId Id = Legs->MoveTo(ToWater);

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 15.0));
	TestEqual(TEXT("Stuck under a pivot more than about the creature's half-height above its feet"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Stuck);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_BumpingTheTargetArrives, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.BumpingTheTargetArrives", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_BumpingTheTargetArrives::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	Legs->DefaultAcceptanceRadius = 0.f;
	const ACharacter* const Friend = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(800.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest ToFriend;
	ToFriend.SetTargetActor(Friend);

	const FEcoMoveId Id = Legs->MoveTo(ToFriend);

	// With a radius of 0, the reach test needs the centres to be 37.4 cm apart,
	// but the capsules touch at 68. Only the bump ends the move.
	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("Bumping into the target counts as arrived"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_TargetRadiusIsNotAdded, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.TargetRadiusIsNotAdded", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_TargetRadiusIsNotAdded::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// They are 105 cm apart. That is outside the default radius plus the mover's reach (87.4),
	// but inside it once the target's capsule radius is added (121.4).
	// The engine adds the target's radius only when it checks if a move starts at its goal.
	const ACharacter* const Friend = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(105.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest ToFriend;
	ToFriend.SetTargetActor(Friend);

	const FEcoMoveId Id = Legs->MoveTo(ToFriend);

	TestTrue(TEXT("A creature just beyond reach is walked to, as it would be while moving, not arrived at at once"), Legs->GetStatus(Id).State == EEcoMoveState::Moving);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RemovingTheLocomotionEndsItsMove, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RemovingTheLocomotionEndsItsMove", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RemovingTheLocomotionEndsItsMove::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const AActor* const Rabbit = Legs->GetOwner();
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.5);

	Legs->DestroyComponent();

	// Ticking can collect the destroyed component, so it is read before. After it, only the pawn is read.
	TestEqual(TEXT("The move ends, still readable"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Interrupted);
	const FVector StoppedAt = Where(*Rabbit);
	NavWorld.TickFor(1.0);
	TestTrue(TEXT("And nothing drives the pawn on"), FVector::Dist2D(Where(*Rabbit), StoppedAt) < StoppedDrift);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_DestroyingAMovingCreatureIsSafe, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.DestroyingAMovingCreatureIsSafe", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_DestroyingAMovingCreatureIsSafe::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.5);

	Legs->GetOwner()->Destroy();

	// The pawn loses its controller before its components end play, so the move fails for that reason.
	// Ticking can collect the destroyed agent, so none of it is read afterwards.
	TestEqual(TEXT("The move of a destroyed creature has ended"), Legs->GetStatus(Id).FailureReason, EcoNavMeshFailure::NoController);
	NavWorld.TickFor(0.5);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_TargetMovedOutOfReachEndsNoPath, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.TargetMovedOutOfReachEndsNoPath", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_TargetMovedOutOfReachEndsNoPath::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	ACharacter* const Fox = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(1500.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest Follow;
	Follow.SetTargetActor(Fox);
	const FEcoMoveId Id = Legs->MoveTo(Follow);
	NavWorld.TickFor(0.3);

	Fox->SetActorLocation(StandingAt(EcoSimTests::FNavMeshTestWorld::IslandCentre().X, 0.0));

	// The engine goes on along the part of the way that it can still find a path for, up to the edge of the ground.
	TestTrue(TEXT("The move ends once the followed target is where no path reaches"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("Failed, not arrived, at the end of the part it could path"), Legs->GetStatus(Id).State == EEcoMoveState::Failed);
	TestEqual(TEXT("With NoPath"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::NoPath);
	TestTrue(TEXT("Having walked to the edge of the ground nearest the target"), Where(*Legs->GetOwner()).X > EcoSimTests::FNavMeshTestWorld::GroundHalfSize - 300.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_TargetBackInReachArrives, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.TargetBackInReachArrives", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_TargetBackInReachArrives::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const UPathFollowingComponent* const PathFollowing = Cast<AAIController>(CastChecked<APawn>(Legs->GetOwner())->GetController())->GetPathFollowingComponent();

	// With a radius of 0, only the bump ends the move: the centres are then 68 cm apart, and the reach test needs 37.4.
	// So only the path's partial flag, which the new path clears, tells this arrival from the end of a partial path.
	// The waits rely on engine defaults. The NavMesh checks followed targets every 0.5 s from the start of the move
	// (ANavigationData::ObservedPathsTickInterval), so the new path to the island comes before the check at 0.6 s.
	// At a Character's default walk speed, the agent is still far from the edge of the ground by then.
	Legs->DefaultAcceptanceRadius = 0.f;
	ACharacter* const Fox = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(1500.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest Follow;
	Follow.SetTargetActor(Fox);
	const FEcoMoveId Id = Legs->MoveTo(Follow);
	NavWorld.TickFor(0.3);

	Fox->SetActorLocation(StandingAt(EcoSimTests::FNavMeshTestWorld::IslandCentre().X, 0.0));
	NavWorld.TickFor(0.3);
	TestTrue(TEXT("Out of reach, the engine keeps a partial path"), PathFollowing->GetPath().IsValid() && PathFollowing->GetPath()->IsPartial());

	Fox->SetActorLocation(StandingAt(Where(*Legs->GetOwner()).X + 500.0, 0.0));

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("Back in reach, bumping into the target is arrived again"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_StopFromElsewhereEndsInterrupted, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.StopFromElsewhereEndsInterrupted", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_StopFromElsewhereEndsInterrupted::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.3);
	AAIController* const Controller = Cast<AAIController>(CastChecked<APawn>(Legs->GetOwner())->GetController());

	// Another system that uses the same controller stops the agent.
	AddExpectedMessagePlain(TEXT("move was interrupted by something else using its AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Controller->StopMovement();

	TestTrue(TEXT("The move ends at once"), Legs->GetStatus(Id).State == EEcoMoveState::Failed);
	TestEqual(TEXT("With Interrupted, so the action knows something else took over"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Interrupted);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RandomPointsLieWithinTheRadius, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RandomPointsLieWithinTheRadius", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RandomPointsLieWithinTheRadius::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	constexpr float Radius = 500.f;

	double Farthest = 0.0;
	for (int32 Query = 0; Query < 20; ++Query)
	{
		const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(Radius);
		// On this ground, one engine query misses 500 cm about 1 time in 6.
		// Twenty in a row show that the query is retried, but not how often.
		if (!TestTrue(TEXT("Open ground always has a point"), Point.Location.IsSet()))
		{
			return true;
		}
		const double Distance = FVector::Dist2D(*Point.Location, Where(*Legs->GetOwner()));
		TestTrue(TEXT("Within the radius of where the creature stands, measured flat"), Distance <= Radius);
		Farthest = FMath::Max(Farthest, Distance);
	}
	TestTrue(TEXT("Spread over the circle, not all at the creature's feet"), Farthest > Radius / 2.0);

	// The radius can come from an action's code or from a designer, so it logs a warning, once per agent.
	AddExpectedMessagePlain(TEXT("was asked for a random point within 0.0 cm"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	TestEqual(TEXT("A radius of 0 finds none"), Legs->FindRandomReachablePoint(0.f).FailureReason, EcoMoveFailure::NoReachablePoint);
	TestEqual(TEXT("Nor does a negative one"), Legs->FindRandomReachablePoint(-50.f).FailureReason, EcoMoveFailure::NoReachablePoint);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RandomPointsAreReachable, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RandomPointsAreReachable", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RandomPointsAreReachable::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	const FVector Island = EcoSimTests::FNavMeshTestWorld::IslandCentre();
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(Island.X, Island.Y));

	// Much more of the circle is main ground than island, so points that are only on NavMesh would mostly be there.
	for (int32 Query = 0; Query < 10; ++Query)
	{
		const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(2000.f);
		if (!TestTrue(TEXT("The island has a point"), Point.Location.IsSet()))
		{
			return true;
		}
		const bool bOnIsland = FMath::Abs(Point.Location->X - Island.X) <= EcoSimTests::FNavMeshTestWorld::IslandHalfSize
			&& FMath::Abs(Point.Location->Y - Island.Y) <= EcoSimTests::FNavMeshTestWorld::IslandHalfSize;
		TestTrue(TEXT("Every point is on the island the creature stands on, which a path reaches"), bOnIsland);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RandomPointsKeepOutOfAreasTheFilterExcludes, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RandomPointsKeepOutOfAreasTheFilterExcludes", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RandomPointsKeepOutOfAreasTheFilterExcludes::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this, EcoSimTests::ENavMeshTestGround::WithPatch);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0), AEcoTestObstacleAvoidingController::StaticClass());

	// The inside of the patch, 50 cm from its edge because the NavMesh marks areas cell by cell, covers about a
	// fifth of the circle. If the search ignored the filter, forty points would all miss it about once in 8,000 runs.
	const FVector Patch = EcoSimTests::FNavMeshTestWorld::PatchCentre();
	const double Inside = EcoSimTests::FNavMeshTestWorld::PatchHalfSize - 50.0;
	for (int32 Query = 0; Query < 40; ++Query)
	{
		const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(1000.f);
		if (!TestTrue(TEXT("The ground around the patch has points"), Point.Location.IsSet()))
		{
			return true;
		}
		const bool bInPatch = FMath::Abs(Point.Location->X - Patch.X) < Inside && FMath::Abs(Point.Location->Y - Patch.Y) < Inside;
		TestFalse(TEXT("No point lies in an area the controller's filter excludes, which no move could reach"), bInPatch);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RandomPointAboveTheNavMeshSaysWhy, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RandomPointAboveTheNavMeshSaysWhy", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RandomPointAboveTheNavMeshSaysWhy::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);

	// Its feet are 3 m above the ground's NavMesh, as on a ledge without one. Nothing ticks, so it does not fall.
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0) + FVector(0.0, 0.0, 300.0));

	const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(1000.f);

	TestFalse(TEXT("A creature farther above its NavMesh than pathfinding looks finds no point, which no move could reach"), Point.Location.IsSet());
	TestEqual(TEXT("Saying it stands off its NavMesh, not that the area has no point"), Point.FailureReason, EcoNavMeshFailure::OffNavMesh);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_TargetWithinRadiusOfAPartialPathNeedsANewOrder, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.TargetWithinRadiusOfAPartialPathNeedsANewOrder", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_TargetWithinRadiusOfAPartialPathNeedsANewOrder::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	ACharacter* const Fox = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(1900.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest Watch;
	Watch.SetTargetActor(Fox);
	Watch.AcceptanceRadius = 1500.f;
	const FEcoMoveId Id = Legs->MoveTo(Watch);
	NavWorld.TickFor(0.3);

	// On the near edge of the island, which no path reaches. On this ground,
	// the engine's partial path ends about 12 m away, which is within the radius,
	// so the agent stops as soon as it is within the radius, before the end of that path.
	Fox->SetActorLocation(StandingAt(EcoSimTests::FNavMeshTestWorld::IslandCentre().X - 250.0, 0.0));

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("Having walked towards the target first"), Where(*Legs->GetOwner()).X > 500.0);
	TestEqual(TEXT("With NoPath, as the engine counts no partial path as reaching its goal"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::NoPath);
	TestTrue(TEXT("A new order from there arrives at once, within the radius"), Legs->GetStatus(Legs->MoveTo(Watch)).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RadiusWithinArrivalSaysWhy, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RadiusWithinArrivalSaysWhy", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RadiusWithinArrivalSaysWhy::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// Every point within this radius already counts as arrived, which is 50 cm plus the agent's reach.
	// The radius can come from a designer, so it logs a warning, once per agent.
	const float Radius = Legs->DefaultAcceptanceRadius + ReachRadius - 5.0;
	AddExpectedMessagePlain(TEXT("lies where it already counts as arrived"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	for (int32 Query = 0; Query < 20; ++Query)
	{
		const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(Radius);
		TestFalse(TEXT("A point the creature already stands at is never given, so a move to it needs a step"), Point.Location.IsSet());
		TestEqual(TEXT("A radius within its arrival finds none"), Point.FailureReason, EcoMoveFailure::NoReachablePoint);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RandomPointsLieBeyondArrival, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RandomPointsLieBeyondArrival", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RandomPointsLieBeyondArrival::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// Other than the default, so a search that ignored the setting would give points within it.
	Legs->DefaultAcceptanceRadius = 100.f;

	// A ring 60 cm wide, just beyond the arrival distance.
	const double Arrival = Legs->DefaultAcceptanceRadius + ReachRadius;
	const float Radius = Arrival + 60.0;
	int32 Found = 0;
	for (int32 Query = 0; Query < 20; ++Query)
	{
		const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(Radius);
		if (Point.Location.IsSet())
		{
			++Found;
			TestTrue(TEXT("Every point lies beyond where the creature already counts as arrived"), FVector::Dist2D(*Point.Location, Where(*Legs->GetOwner())) > Arrival);
		}
	}
	TestTrue(TEXT("Points just beyond that are still given"), Found > 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ReachTestFindsTheGroundNotTheIsland, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ReachTestFindsTheGroundNotTheIsland", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ReachTestFindsTheGroundNotTheIsland::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	const FEcoReachTest Ground = Legs->CanReach(FVector(800.0, 300.0, 0.0));
	TestTrue(TEXT("A point on the ground it stands on is reachable"), Ground.Result == EEcoReach::Reachable);
	TestEqual(TEXT("With no reason"), Ground.FailureReason, FName());

	// The island has NavMesh, so the point is on it. Only a path to it is missing.
	const FEcoReachTest Island = Legs->CanReach(EcoSimTests::FNavMeshTestWorld::IslandCentre());
	TestTrue(TEXT("A point on the island beyond the gap is not reachable"), Island.Result == EEcoReach::Unreachable);
	TestEqual(TEXT("With NoPath"), Island.FailureReason, EcoMoveFailure::NoPath);

	UEcoNavMeshLocomotionComponent* const OnIsland = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(EcoSimTests::FNavMeshTestWorld::IslandCentre().X, 0.0));
	TestTrue(TEXT("An agent on the island reaches no point on the ground"), OnIsland->CanReach(FVector(800.0, 300.0, 0.0)).Result == EEcoReach::Unreachable);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ReachTestAboveTheNavMeshSaysWhy, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ReachTestAboveTheNavMeshSaysWhy", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ReachTestAboveTheNavMeshSaysWhy::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UWorld& World = *NavWorld.TestWorld.World;
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(World, StandingAt(0.0, 0.0));

	// Like a move, it looks for the NavMesh up to 250 cm above and below the point, the default query extent.
	const FEcoReachTest Near = Legs->CanReach(FVector(800.0, 0.0, 200.0));
	TestTrue(TEXT("A point 2 m above the ground is still found on its NavMesh, and reachable"), Near.Result == EEcoReach::Reachable);

	const FEcoReachTest Far = Legs->CanReach(FVector(800.0, 0.0, 300.0));
	TestTrue(TEXT("A point 3 m above the ground is not reachable"), Far.Result == EEcoReach::Unreachable);
	TestEqual(TEXT("Saying it is off the NavMesh, not that no path reaches it"), Far.FailureReason, EcoNavMeshFailure::TargetOffNavMesh);

	// Its feet are 3 m above the ground's NavMesh, as on a ledge without one. Nothing ticks, so it does not fall.
	UEcoNavMeshLocomotionComponent* const OnALedge = SpawnWalker(World, StandingAt(0.0, 500.0) + FVector(0.0, 0.0, 300.0));
	const FEcoReachTest FromLedge = OnALedge->CanReach(FVector(800.0, 0.0, 0.0));
	TestTrue(TEXT("An agent off its NavMesh cannot tell whether any point is reachable"), FromLedge.Result == EEcoReach::CannotTell);
	TestEqual(TEXT("Saying it stands off its NavMesh"), FromLedge.FailureReason, EcoNavMeshFailure::OffNavMesh);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ALockChangesNothingWithinReach, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ALockChangesNothingWithinReach", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ALockChangesNothingWithinReach::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	PathFollowingOf(*Legs).LockResource(EAIRequestPriority::HardScript);

	TestTrue(TEXT("A locked agent reaches what it reaches unlocked"), Legs->CanReach(FVector(800.0, 0.0, 0.0)).Result == EEcoReach::Reachable);
	TestTrue(TEXT("And no more"), Legs->CanReach(EcoSimTests::FNavMeshTestWorld::IslandCentre()).Result == EEcoReach::Unreachable);
	TestTrue(TEXT("It finds random points too"), Legs->FindRandomReachablePoint(1000.f).Location.IsSet());
	TestTrue(TEXT("It is still at the place where it stands"), Legs->IsAt(FVector(30.0, 0.0, 0.0)));
	TestFalse(TEXT("And at no other"), Legs->IsAt(FVector(800.0, 0.0, 0.0)));
	TestTrue(TEXT("A move to where it stands needs no unlock"), Legs->GetStatus(MoveToPoint(*Legs, FVector(30.0, 0.0, 0.0))).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ReachTestEndsWhereTheMoveDoes, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ReachTestEndsWhereTheMoveDoes", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ReachTestEndsWhereTheMoveDoes::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this, EcoSimTests::ENavMeshTestGround::WithPlatform);
	UWorld& World = *NavWorld.TestWorld.World;
	const UNavigationSystemV1* const Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);

	// The edges of the two NavMeshes, one on each side of the platform's wall.
	const FVector Side = EcoSimTests::FNavMeshTestWorld::PlatformTop() - FVector(EcoSimTests::FNavMeshTestWorld::PlatformHalfSize, 0.0, 0.0);
	const FVector Flat(150.0, 150.0, 30.0);
	FNavLocation OnPlatform;
	FNavLocation OnGround;
	if (!TestTrue(TEXT("The platform has NavMesh"), Navigation->ProjectPointToNavigation(Side, OnPlatform, Flat))
		|| !TestTrue(TEXT("So has the ground beside it"), Navigation->ProjectPointToNavigation(Side * FVector(1.0, 1.0, 0.0), OnGround, Flat)))
	{
		return true;
	}

	// At the height of the platform, but a little closer to the ground's NavMesh when measured flat.
	const FVector Between((OnPlatform.Location.X + OnGround.Location.X) / 2.0 - 2.0, 0.0, Side.Z);
	TestTrue(TEXT("Both are within the default query extent of a point between them"), OnPlatform.Location.X - Between.X < 50.0 && Between.X - OnGround.Location.X < 50.0);

	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(World, StandingAt(0.0, 0.0));
	TestTrue(TEXT("The reach test ends on the ground"), Legs->CanReach(Between).Result == EEcoReach::Reachable);
	TestTrue(TEXT("As the move does"), Legs->GetStatus(MoveToPoint(*Legs, Between)).State == EEcoMoveState::Moving);
	TestTrue(TEXT("The platform itself is out of reach"), Legs->CanReach(EcoSimTests::FNavMeshTestWorld::PlatformTop()).Result == EEcoReach::Unreachable);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ReachTestUsesControllerFilter, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ReachTestUsesControllerFilter", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ReachTestUsesControllerFilter::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this, EcoSimTests::ENavMeshTestGround::WithPatch);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0), AEcoTestObstacleAvoidingController::StaticClass());

	// With a filter of its own, the engine skips its quick test and searches for a full path.
	const FEcoReachTest InPatch = Legs->CanReach(EcoSimTests::FNavMeshTestWorld::PatchCentre());
	TestTrue(TEXT("A point in an area the controller's filter excludes is not reachable"), InPatch.Result == EEcoReach::Unreachable);
	TestEqual(TEXT("Saying it is off the NavMesh the creature may use"), InPatch.FailureReason, EcoNavMeshFailure::TargetOffNavMesh);

	const FVector BeyondPatch = EcoSimTests::FNavMeshTestWorld::PatchCentre() + FVector(EcoSimTests::FNavMeshTestWorld::PatchHalfSize + 300.0, 0.0, 0.0);
	TestTrue(TEXT("A point beyond the patch is reachable around it"), Legs->CanReach(BeyondPatch).Result == EEcoReach::Reachable);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ReachTestDoesNotCrossAreasTheFilterExcludes, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ReachTestDoesNotCrossAreasTheFilterExcludes", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ReachTestDoesNotCrossAreasTheFilterExcludes::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this, EcoSimTests::ENavMeshTestGround::WithStrip);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0), AEcoTestObstacleAvoidingController::StaticClass());

	// The filter allows the ground under the point, so only the path test can tell. The search for its polygon cannot.
	const FVector BeyondStrip = EcoSimTests::FNavMeshTestWorld::StripCentre() + FVector(EcoSimTests::FNavMeshTestWorld::StripHalfWidth + 400.0, 0.0, 0.0);
	const FEcoReachTest Reach = Legs->CanReach(BeyondStrip);

	TestTrue(TEXT("A point the creature reaches only across an area its filter excludes is not reachable"), Reach.Result == EEcoReach::Unreachable);
	TestEqual(TEXT("With NoPath, as its move would fail"), Reach.FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ReachTestLooksAsHighAsPathfinding, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ReachTestLooksAsHighAsPathfinding", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ReachTestLooksAsHighAsPathfinding::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UWorld& World = *NavWorld.TestWorld.World;
	ARecastNavMesh* const Recast = Cast<ARecastNavMesh>(FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World)->GetDefaultNavDataInstance());
	if (!TestNotNull(TEXT("The test world has a Recast NavMesh"), Recast))
	{
		return true;
	}

	// Pathfinding then looks 250 + 100 cm above and below a point. It reads this at each query, after the build too.
	Recast->VerticalDeviationFromGroundCompensation = 100.f;
	UEcoNavMeshLocomotionComponent* const OnGround = SpawnWalker(World, StandingAt(0.0, 0.0));

	TestTrue(TEXT("A point 3 m above the ground is within the raised height, so reachable"), OnGround->CanReach(FVector(800.0, 0.0, 300.0)).Result == EEcoReach::Reachable);
	const FEcoReachTest High = OnGround->CanReach(FVector(800.0, 0.0, 400.0));
	TestTrue(TEXT("A point 4 m above it is beyond the height pathfinding looks, so not reachable"), High.Result == EEcoReach::Unreachable);
	TestEqual(TEXT("Saying it is off the NavMesh, not that no path reaches it"), High.FailureReason, EcoNavMeshFailure::TargetOffNavMesh);

	// Its feet are about 4 m above the ground. Nothing ticks, so it does not fall.
	UEcoNavMeshLocomotionComponent* const Raised = SpawnWalker(World, StandingAt(-800.0, 0.0) + FVector(0.0, 0.0, 390.0));
	const FEcoReachTest FromHigh = Raised->CanReach(FVector(800.0, 0.0, 0.0));
	TestTrue(TEXT("A creature beyond that height cannot tell"), FromHigh.Result == EEcoReach::CannotTell);
	TestEqual(TEXT("Saying it stands off its NavMesh"), FromHigh.FailureReason, EcoNavMeshFailure::OffNavMesh);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IsAtAgreesWithANewOrder, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.IsAtAgreesWithANewOrder", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_IsAtAgreesWithANewOrder::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// Nothing ticks, so the agent stays where it is, and a move ends at once only if the agent is already there.
	// A radius of 50 from its body ends 87.4 cm from its centre. A raised point is taken down to the NavMesh.
	for (const bool bUseAgentRadius : { true, false })
	{
		Legs->bUseAgentRadius = bUseAgentRadius;
		for (const double Height : { 0.0, 200.0, 300.0 })
		{
			for (const double Distance : { 0.0, 45.0, 55.0, 80.0, 95.0, 400.0 })
			{
				const FVector Point(Distance, 0.0, Height);
				const FEcoMoveId Id = MoveToPoint(*Legs, Point);
				const bool bArrivesAtOnce = Legs->GetStatus(Id).State == EEcoMoveState::Arrived;
				Legs->Stop(Id);

				const bool bExpected = Height < 250.0 && Distance <= (bUseAgentRadius ? 50.0 + ReachRadius : 50.0);
				const FString Case = FString::Printf(TEXT("%.0f cm away, %.0f cm up, agent radius %s"), Distance, Height, bUseAgentRadius ? TEXT("on") : TEXT("off"));
				TestEqual(*FString::Printf(TEXT("A move ends without a step only within its arrival: %s"), *Case), bArrivesAtOnce, bExpected);
				TestEqual(*FString::Printf(TEXT("IsAt says the same: %s"), *Case), Legs->IsAt(Point), bExpected);
			}
		}
	}

	// The agent radius is still off, so these are measured from the agent's centre.
	Legs->DefaultAcceptanceRadius = 150.f;
	TestTrue(TEXT("The designer's radius counts, not a fixed one"), Legs->IsAt(FVector(140.0, 0.0, 0.0)));
	TestFalse(TEXT("And no farther"), Legs->IsAt(FVector(160.0, 0.0, 0.0)));

	// The engine reads -1 as its own default, which is above 0.
	Legs->DefaultAcceptanceRadius = -1.f;
	TestFalse(TEXT("A negative radius counts as 0, as a move takes it"), Legs->IsAt(FVector(3.0, 0.0, 0.0)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IsAtOnceArrived, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.IsAtOnceArrived", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_IsAtOnceArrived::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// Like the pivot of a tall target: higher above the ground than the engine's reach test accepts by itself.
	const FVector TreeTop(800.0, 300.0, 200.0);
	TestFalse(TEXT("It is not at a place it has yet to walk to"), Legs->IsAt(TreeTop));

	const FEcoMoveId Id = MoveToPoint(*Legs, TreeTop);
	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("It is at the place as soon as its move there arrives"), Legs->IsAt(TreeTop));

	NavWorld.TickFor(1.0);
	TestTrue(TEXT("And still is once it has come to rest"), Legs->IsAt(TreeTop));

	const FEcoMoveId Away = MoveToPoint(*Legs, FVector(0.0, 0.0, 0.0));
	TestTrue(TEXT("The move away ends"), NavWorld.TickUntil(Ended(*Legs, Away), 10.0));
	TestFalse(TEXT("It is no longer there after walking away"), Legs->IsAt(TreeTop));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IsNotAtAPlaceFarBelow, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.IsNotAtAPlaceFarBelow", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_IsNotAtAPlaceFarBelow::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);

	// Its feet are 2 m above the ground. Nothing ticks, so it does not fall.
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0) + FVector(0.0, 0.0, 200.0));

	TestFalse(TEXT("A creature well above a place is not at it, though no distance away measured flat"), Legs->IsAt(FVector::ZeroVector));
	return true;
}

#endif
