// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoNavMeshTestWorld.h"
#include "EcoTestLocomotion.h"
#include "EcoTestNavigation.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Misc/AutomationTest.h"
#include "Navigation/PathFollowingComponent.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

// Creatures here walk on a NavMesh, so these tests tick the world and take a few seconds of game time each.

namespace
{
	using EcoSimTests::MoveToPoint;
	using EcoSimTests::SpawnWalker;

	/** How far a creature that should have stopped may still drift, in centimetres. */
	constexpr double StoppedDrift = 20.0;

	/**
	 * The creature's radius as the engine's reach test counts it: a character's capsule radius of 34,
	 * times 1.1. A creature arrives within the acceptance radius plus this,
	 * and walks at most 20 cm a tick, so it stops in the last 20 cm before that limit.
	 */
	constexpr double ReachRadius = 34.0 * 1.1;

	/** Where a character stands on the test ground: its capsule's centre, a little above its half-height. */
	FVector StandingAt(const double X, const double Y)
	{
		return FVector(X, Y, 100.0);
	}

	/** Where a creature stands, flat. */
	FVector Where(const AActor& Creature)
	{
		return Creature.GetActorLocation() * FVector(1.0, 1.0, 0.0);
	}

	/** True once the move has ended, however it ended. */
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_WithoutAgentRadiusArrivalCountsFromCentre, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.WithoutAgentRadiusArrivalCountsFromCentre", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_WithoutAgentRadiusArrivalCountsFromCentre::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	Legs->bUseAgentRadius = false;
	const FVector Burrow(800.0, 300.0, 0.0);

	const FEcoMoveId Id = MoveToPoint(*Legs, Burrow);

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("Once its centre is within the acceptance radius, walking closer than with its body counted"), FVector::Dist2D(Where(*Legs->GetOwner()), Burrow) <= Legs->DefaultAcceptanceRadius);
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

	// An action bug, so it also ensures; the move goes on with a radius of 0, where the engine would refuse -5.
	AddExpectedMessagePlain(TEXT("was given an acceptance radius of -5.0"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("acceptance radius")) != nullptr; });
	const FEcoMoveId Id = Legs->MoveTo(TooClose);

	TestTrue(TEXT("A negative radius still starts the move"), Legs->GetStatus(Id).State == EEcoMoveState::Moving);
	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("With a radius of 0: its body reaches the point"), FVector::Dist2D(Where(*Legs->GetOwner()), Burrow) <= ReachRadius);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_PointWhereItStandsArrivesAtOnce, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.PointWhereItStandsArrivesAtOnce", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_PointWhereItStandsArrivesAtOnce::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	const FEcoMoveId Id = MoveToPoint(*Legs, FVector::ZeroVector);

	TestTrue(TEXT("A move to where the creature stands arrives inside MoveTo"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IslandFailsWithNoPath, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.IslandFailsWithNoPath", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_IslandFailsWithNoPath::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// The island has NavMesh, so the point projects; only a path to it is missing.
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

	TestEqual(TEXT("The controller's filter forbids all ordinary NavMesh, so even a near point has no path"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::NoPath);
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

	// The engine reports the first move's abort inside this second MoveTo, while the first is still moving.
	const FEcoMoveId Flee = MoveToPoint(*Legs, FVector(0.0, 900.0, 0.0));

	TestEqual(TEXT("The first move reads Replaced"), Legs->GetStatus(ToFood).FailureReason, EcoMoveFailure::Replaced);
	TestTrue(TEXT("The first move's abort does not end the second"), Legs->GetStatus(Flee).State == EEcoMoveState::Moving);

	Legs->Stop(ToFood);

	TestTrue(TEXT("Stopping the old move leaves the new one moving"), Legs->GetStatus(Flee).State == EEcoMoveState::Moving);
	TestTrue(TEXT("The new move ends"), NavWorld.TickUntil(Ended(*Legs, Flee), 10.0));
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_GoneTargetFailsAtOnce, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.GoneTargetFailsAtOnce", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_GoneTargetFailsAtOnce::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	FEcoMoveRequest ToEatenCarrot;
	ToEatenCarrot.SetTargetActor(nullptr);
	const FEcoMoveStatus Status = Legs->GetStatus(Legs->MoveTo(ToEatenCarrot));

	TestTrue(TEXT("A move to a target that is already gone fails at once"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Because the target is gone, not because of where Location points"), Status.FailureReason, EcoMoveFailure::TargetGone);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RaisedTargetEndsStuck, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RaisedTargetEndsStuck", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RaisedTargetEndsStuck::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// An actor with no collision whose pivot floats above the ground, as a water trigger placed at its surface could.
	AStaticMeshActor* const Water = NavWorld.TestWorld.World->SpawnActor<AStaticMeshActor>(FVector(600.0, 0.0, 200.0), FRotator::ZeroRotator);
	FEcoMoveRequest ToWater;
	ToWater.SetTargetActor(Water);
	const FEcoMoveId Id = Legs->MoveTo(ToWater);

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 15.0));
	TestEqual(TEXT("Stuck under a pivot more than about the creature's half-height above its feet"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Stuck);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_CreatureTargetIsReached, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.CreatureTargetIsReached", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_CreatureTargetIsReached::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const ACharacter* const Friend = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(800.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest ToFriend;
	ToFriend.SetTargetActor(Friend);

	const FEcoMoveId Id = Legs->MoveTo(ToFriend);

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("Within the default radius of the target's centre, counted from the mover's body"), FVector::Dist2D(Where(*Legs->GetOwner()), Where(*Friend)) <= Legs->DefaultAcceptanceRadius + ReachRadius);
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

	// With radius 0 the reach test needs the centres 37.4 cm apart,
	// but the two capsules touch at 68: only the bump ends it.
	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("Bumping into the target counts as arrived"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_TargetRadiusIsNotAdded, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.TargetRadiusIsNotAdded", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_TargetRadiusIsNotAdded::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// 105 cm apart: outside the default radius plus the mover's reach (87.4), inside it plus the target's capsule
	// radius too (121.4). The engine adds a target's radius only when it checks whether a move starts at its goal.
	const ACharacter* const Friend = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(105.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest ToFriend;
	ToFriend.SetTargetActor(Friend);

	const FEcoMoveId Id = Legs->MoveTo(ToFriend);

	TestTrue(TEXT("A creature just beyond reach is walked to, as it would be while moving, not arrived at at once"), Legs->GetStatus(Id).State == EEcoMoveState::Moving);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_UnpossessingFailsTheMove, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.UnpossessingFailsTheMove", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_UnpossessingFailsTheMove::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.5);

	CastChecked<APawn>(Legs->GetOwner())->GetController()->UnPossess();

	TestEqual(TEXT("Losing the AI controller fails the move, which would otherwise read Moving forever"), Legs->GetStatus(Id).FailureReason, EcoNavMeshFailure::NoController);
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

	// Ticking can collect the destroyed component, so it is read before and only the pawn after.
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

	// The pawn is unpossessed before its components end play, so the move fails as having lost its controller. Ticking
	// can collect the destroyed creature, so nothing of it is read after.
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

	// The engine keeps going along the part of the way it can still path, to the edge of the ground.
	TestTrue(TEXT("The move ends once the followed target is where no path reaches"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("Failed, not arrived, at the end of the part it could path"), Legs->GetStatus(Id).State == EEcoMoveState::Failed);
	TestEqual(TEXT("With NoPath"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::NoPath);
	TestTrue(TEXT("Having walked to the edge of the ground nearest the target"), Where(*Legs->GetOwner()).X > EcoSimTests::FNavMeshTestWorld::GroundHalfSize - 300.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_TargetOutOfReachEndsNoPathWithACustomMoveTo, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.TargetOutOfReachEndsNoPathWithACustomMoveTo", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_TargetOutOfReachEndsNoPathWithACustomMoveTo::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0), AEcoTestPathHidingController::StaticClass());
	ACharacter* const Fox = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(1500.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest Follow;
	Follow.SetTargetActor(Fox);
	const FEcoMoveId Id = Legs->MoveTo(Follow);
	NavWorld.TickFor(0.3);

	Fox->SetActorLocation(StandingAt(EcoSimTests::FNavMeshTestWorld::IslandCentre().X, 0.0));

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestEqual(TEXT("At the end of a partial path it has no path, even when the controller's MoveTo hands back no path"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_TargetBackInReachArrives, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.TargetBackInReachArrives", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_TargetBackInReachArrives::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const UPathFollowingComponent* const PathFollowing = Cast<AAIController>(CastChecked<APawn>(Legs->GetOwner())->GetController())->GetPathFollowingComponent();

	// With a radius of 0 only the bump ends the move, with the centres 68 cm apart where the reach test needs 37.4, so
	// only the path's own partial flag, cleared by the repath, tells this arrival from the end of a partial path.
	// The waits rely on engine defaults: the NavMesh checks followed targets every 0.5 s from the move's start
	// (ANavigationData::ObservedPathsTickInterval), so the repath to the island comes before the check at 0.6 s; and a
	// Character's default walk speed keeps the creature well short of the ground's edge by then.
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

	// Another system, such as a behaviour tree on the same controller, stops the creature.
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
		// One engine query misses 500 cm about 1 time in 6 on this ground,
		// so twenty in a row show the query is retried, though not how often.
		if (!TestTrue(TEXT("Open ground always has a point"), Point.Location.IsSet()))
		{
			return true;
		}
		const double Distance = FVector::Dist2D(*Point.Location, Where(*Legs->GetOwner()));
		TestTrue(TEXT("Within the radius of where the creature stands, measured flat"), Distance <= Radius);
		Farthest = FMath::Max(Farthest, Distance);
	}
	TestTrue(TEXT("Spread over the circle, not all at the creature's feet"), Farthest > Radius / 2.0);

	// From an action's code or a designer's radius, so a warning, once per creature.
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

	// The circle covers far more of the main ground than of the island,
	// so points merely on NavMesh would mostly land there.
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RandomPointUsesControllerFilter, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RandomPointUsesControllerFilter", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RandomPointUsesControllerFilter::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0), AEcoTestFilteredController::StaticClass());

	const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(500.f);

	// The filter forbids even the polygon under the creature,
	// so it stands off the NavMesh it may use, as pathfinding would find too.
	TestFalse(TEXT("The controller's filter forbids all ordinary NavMesh, so no point is found"), Point.Location.IsSet());
	TestEqual(TEXT("With OffNavMesh, since the filter forbids where it stands"), Point.FailureReason, EcoNavMeshFailure::OffNavMesh);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RandomPointsKeepOutOfAreasTheFilterExcludes, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RandomPointsKeepOutOfAreasTheFilterExcludes", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RandomPointsKeepOutOfAreasTheFilterExcludes::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this, EcoSimTests::ENavMeshTestGround::WithPatch);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0), AEcoTestObstacleAvoidingController::StaticClass());

	// The patch's inside, 50 cm in from its edge (the NavMesh marks areas cell by cell), covers about a fifth of the
	// circle, so forty points would all miss it about once in 8,000 if the search ignored the filter.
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

	// Its feet 3 m above the ground's NavMesh, as on a ledge that has none; nothing ticks, so it does not fall.
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0) + FVector(0.0, 0.0, 300.0));

	const FEcoReachablePoint Point = Legs->FindRandomReachablePoint(1000.f);

	TestFalse(TEXT("A creature farther above its NavMesh than pathfinding looks finds no point, which no move could reach"), Point.Location.IsSet());
	TestEqual(TEXT("Saying it stands off its NavMesh, not that the area has no point"), Point.FailureReason, EcoNavMeshFailure::OffNavMesh);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_TargetWithinRadiusOfAPartialPathArrives, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.TargetWithinRadiusOfAPartialPathArrives", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_TargetWithinRadiusOfAPartialPathArrives::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	ACharacter* const Fox = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(1900.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest Watch;
	Watch.SetTargetActor(Fox);
	Watch.AcceptanceRadius = 1500.f;
	const FEcoMoveId Id = Legs->MoveTo(Watch);
	NavWorld.TickFor(0.3);

	// On the island's near edge: no path reaches it, and the engine ends the partial path about 12 m from it on this
	// ground, within the radius, so it stops the creature short of that end, once it is within the radius.
	Fox->SetActorLocation(StandingAt(EcoSimTests::FNavMeshTestWorld::IslandCentre().X - 250.0, 0.0));

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("Having walked towards the target first"), Where(*Legs->GetOwner()).X > 500.0);
	TestTrue(TEXT("As arrived, since the creature is within the radius, as a new order from there would say"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_NewMoveFromAnotherListenerKeepsTheArrival, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.NewMoveFromAnotherListenerKeepsTheArrival", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_NewMoveFromAnotherListenerKeepsTheArrival::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(800.0, 300.0, 0.0));

	// Bound after the locomotion, so it hears the result first and starts another move before the locomotion reads it.
	AAIController* const Controller = Cast<AAIController>(CastChecked<APawn>(Legs->GetOwner())->GetController());
	bool bMovedOn = false;
	Controller->GetPathFollowingComponent()->OnRequestFinished.AddLambda([Controller, &bMovedOn](FAIRequestID, const FPathFollowingResult&)
	{
		if (!bMovedOn)
		{
			bMovedOn = true;
			Controller->MoveToLocation(FVector::ZeroVector);
		}
	});

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("The other listener did start its move"), bMovedOn);
	TestTrue(TEXT("A move that reached its point stays arrived, whatever starts next"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_NewMoveFromAnotherListenerAtAPartialEndEndsNoPath, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.NewMoveFromAnotherListenerAtAPartialEndEndsNoPath", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_NewMoveFromAnotherListenerAtAPartialEndEndsNoPath::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	ACharacter* const Fox = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(1500.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest Follow;
	Follow.SetTargetActor(Fox);
	const FEcoMoveId Id = Legs->MoveTo(Follow);

	AAIController* const Controller = Cast<AAIController>(CastChecked<APawn>(Legs->GetOwner())->GetController());
	bool bMovedOn = false;
	Controller->GetPathFollowingComponent()->OnRequestFinished.AddLambda([Controller, &bMovedOn](FAIRequestID, const FPathFollowingResult&)
	{
		if (!bMovedOn)
		{
			bMovedOn = true;
			Controller->MoveToLocation(FVector::ZeroVector);
		}
	});
	NavWorld.TickFor(0.3);
	Fox->SetActorLocation(StandingAt(EcoSimTests::FNavMeshTestWorld::IslandCentre().X, 0.0));

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("The other listener did start its move"), bMovedOn);
	TestEqual(TEXT("At the end of a partial path, short of the target, it has no path, whatever another system starts next"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_InstantMoveFromAnotherListenerAtAPartialEndEndsNoPath, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.InstantMoveFromAnotherListenerAtAPartialEndEndsNoPath", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_InstantMoveFromAnotherListenerAtAPartialEndEndsNoPath::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	ACharacter* const Fox = NavWorld.TestWorld.World->SpawnActor<ACharacter>(StandingAt(1500.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest Follow;
	Follow.SetTargetActor(Fox);
	const FEcoMoveId Id = Legs->MoveTo(Follow);

	// A move to where the creature stands ends inside the engine's MoveTo, rewriting the engine's record of whether the
	// last move reached its goal before the locomotion hears this result.
	AAIController* const Controller = Cast<AAIController>(CastChecked<APawn>(Legs->GetOwner())->GetController());
	bool bMovedOn = false;
	Controller->GetPathFollowingComponent()->OnRequestFinished.AddLambda([Controller, &bMovedOn](FAIRequestID, const FPathFollowingResult&)
	{
		if (!bMovedOn)
		{
			bMovedOn = true;
			Controller->MoveToLocation(Controller->GetPawn()->GetActorLocation());
		}
	});
	NavWorld.TickFor(0.3);
	Fox->SetActorLocation(StandingAt(EcoSimTests::FNavMeshTestWorld::IslandCentre().X, 0.0));

	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("The other listener did order its move"), bMovedOn);
	TestEqual(TEXT("At the end of a partial path it has no path, even when the next move arrives at once"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RadiusWithinArrivalSaysWhy, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.RadiusWithinArrivalSaysWhy", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_RadiusWithinArrivalSaysWhy::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// Every point within this radius is within the default arrival:
	// 50 cm plus the creature's reach. A designer's radius, so a warning, once per creature.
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

	// A ring 60 cm wide just beyond the default arrival, around a disc that holds about a third of the circle.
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

	// The island has NavMesh, so the point is on it; only a path to it is missing.
	const FEcoReachTest Island = Legs->CanReach(EcoSimTests::FNavMeshTestWorld::IslandCentre());
	TestTrue(TEXT("A point on the island beyond the gap is not reachable"), Island.Result == EEcoReach::Unreachable);
	TestEqual(TEXT("With NoPath"), Island.FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ReachTestToAPointAboveTheNavMeshSaysWhy, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ReachTestToAPointAboveTheNavMeshSaysWhy", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ReachTestToAPointAboveTheNavMeshSaysWhy::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// The NavMesh is looked for 250 cm above and below a point (its default query extent), as moves look for it.
	const FEcoReachTest Near = Legs->CanReach(FVector(800.0, 0.0, 200.0));
	TestTrue(TEXT("A point 2 m above the ground is still found on its NavMesh, and reachable"), Near.Result == EEcoReach::Reachable);

	const FEcoReachTest Far = Legs->CanReach(FVector(800.0, 0.0, 300.0));
	TestTrue(TEXT("A point 3 m above the ground is not reachable"), Far.Result == EEcoReach::Unreachable);
	TestEqual(TEXT("Saying it is off the NavMesh, not that no path reaches it"), Far.FailureReason, EcoNavMeshFailure::TargetOffNavMesh);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ReachTestAboveTheNavMeshCannotTell, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ReachTestAboveTheNavMeshCannotTell", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ReachTestAboveTheNavMeshCannotTell::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);

	// Its feet 3 m above the ground's NavMesh, as on a ledge that has none; nothing ticks, so it does not fall.
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0) + FVector(0.0, 0.0, 300.0));

	const FEcoReachTest Reach = Legs->CanReach(FVector(800.0, 0.0, 0.0));

	TestTrue(TEXT("A creature off its NavMesh cannot tell whether any point is reachable"), Reach.Result == EEcoReach::CannotTell);
	TestEqual(TEXT("Saying it stands off its NavMesh"), Reach.FailureReason, EcoNavMeshFailure::OffNavMesh);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ReachTestUsesControllerFilter, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.ReachTestUsesControllerFilter", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_ReachTestUsesControllerFilter::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this, EcoSimTests::ENavMeshTestGround::WithPatch);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0), AEcoTestObstacleAvoidingController::StaticClass());

	// With a filter of its own, the engine skips its quick test and searches a full path.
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

	// The point lies on ground the filter allows, so only the path test, not the search for its polygon, can tell.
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

	// Pathfinding then looks 250 + 100 cm above and below a point; read at each query, so it applies after the build.
	Recast->VerticalDeviationFromGroundCompensation = 100.f;
	UEcoNavMeshLocomotionComponent* const OnGround = SpawnWalker(World, StandingAt(0.0, 0.0));

	TestTrue(TEXT("A point 3 m above the ground is within the raised height, so reachable"), OnGround->CanReach(FVector(800.0, 0.0, 300.0)).Result == EEcoReach::Reachable);
	const FEcoReachTest High = OnGround->CanReach(FVector(800.0, 0.0, 400.0));
	TestTrue(TEXT("A point 4 m above it is beyond the height pathfinding looks, so not reachable"), High.Result == EEcoReach::Unreachable);
	TestEqual(TEXT("Saying it is off the NavMesh, not that no path reaches it"), High.FailureReason, EcoNavMeshFailure::TargetOffNavMesh);

	// Its feet about 4 m above the ground; nothing ticks, so it does not fall.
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

	// Nothing ticks, so the creature stays where it is and a move there ends at once only if it already stands there.
	// A radius of 50 from its body ends 87.4 cm from its centre; a raised point is taken down to the NavMesh.
	for (const bool bUseAgentRadius : { true, false })
	{
		Legs->bUseAgentRadius = bUseAgentRadius;
		for (const double Height : { 0.0, 200.0, 300.0 })
		{
			for (const double Distance : { 0.0, 45.0, 55.0, 80.0, 95.0, 400.0 })
			{
				const FVector Point(Distance, 0.0, Height);

				// Asked before the move, as the place a move arrived at counts without being measured.
				const bool bIsAt = Legs->IsAt(Point);
				const FEcoMoveId Id = MoveToPoint(*Legs, Point);
				const bool bArrivesAtOnce = Legs->GetStatus(Id).State == EEcoMoveState::Arrived;
				Legs->Stop(Id);

				const bool bExpected = Height < 250.0 && Distance <= (bUseAgentRadius ? 50.0 + ReachRadius : 50.0);
				const FString Case = FString::Printf(TEXT("%.0f cm away, %.0f cm up, agent radius %s"), Distance, Height, bUseAgentRadius ? TEXT("on") : TEXT("off"));
				TestEqual(*FString::Printf(TEXT("A move ends without a step only within its arrival: %s"), *Case), bArrivesAtOnce, bExpected);
				TestEqual(*FString::Printf(TEXT("IsAt says the same: %s"), *Case), bIsAt, bExpected);
			}
		}
	}

	// Still without the agent radius, so these are measured from the creature's centre.
	Legs->DefaultAcceptanceRadius = 150.f;
	TestTrue(TEXT("The designer's radius counts, not a fixed one"), Legs->IsAt(FVector(140.0, 0.0, 0.0)));
	TestFalse(TEXT("And no farther"), Legs->IsAt(FVector(160.0, 0.0, 0.0)));

	// The engine reads -1 as its own default, which is more than 0.
	Legs->DefaultAcceptanceRadius = -1.f;
	TestFalse(TEXT("A negative radius counts as 0, as a move takes it"), Legs->IsAt(FVector(3.0, 0.0, 0.0)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IsAtOnceArrived, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.IsAtOnceArrived", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_IsAtOnceArrived::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	// As the pivot of a tall target: higher above the ground than the engine's reach test accepts by itself.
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

	// Its feet 2 m above the ground; nothing ticks, so it does not fall.
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0) + FVector(0.0, 0.0, 200.0));

	TestFalse(TEXT("A creature well above a place is not at it, though no distance away measured flat"), Legs->IsAt(FVector::ZeroVector));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IsAtWhereverAMoveArrives, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.IsAtWhereverAMoveArrives", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_IsAtWhereverAMoveArrives::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this, EcoSimTests::ENavMeshTestGround::WithPatch);

	// The patch starts about 2 m along x. The engine ends a walk within reach of the last path point before the goal
	// when the two are close: here the patch's border, or, for the creature that may not enter it, the end of the path.
	for (const TSubclassOf<AAIController> ControllerClass : { TSubclassOf<AAIController>(AAIController::StaticClass()), TSubclassOf<AAIController>(AEcoTestObstacleAvoidingController::StaticClass()) })
	{
		const FString Creature = GetNameSafe(ControllerClass);
		int32 ShortOfReach = 0;
		for (const double X : { 200.0, 215.0, 230.0, 245.0 })
		{
			UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(-200.0, 0.0), ControllerClass);
			const FVector Place(X, 0.0, 0.0);
			const FEcoMoveId Id = MoveToPoint(*Legs, Place);
			NavWorld.TickUntil(Ended(*Legs, Id), 10.0);
			if (Legs->GetStatus(Id).State == EEcoMoveState::Arrived)
			{
				const double Distance = FVector::Dist2D(Where(*Legs->GetOwner()), Place);
				ShortOfReach += Distance > 50.0 + ReachRadius ? 1 : 0;
				TestTrue(*FString::Printf(TEXT("%s, whose move to x %.0f arrived %.0f cm from it, is there"), *Creature, X, Distance), Legs->IsAt(Place));
				TestFalse(TEXT("But not at a place beyond, where no move of its arrived"), Legs->IsAt(Place + FVector(100.0, 0.0, 0.0)));

				NavWorld.TickFor(0.5);
				TestTrue(TEXT("It still is at rest"), Legs->IsAt(Place));

				const FVector AtRest = Legs->GetOwner()->GetActorLocation();
				Legs->GetOwner()->SetActorLocation(AtRest - FVector(40.0, 0.0, 0.0));
				TestTrue(TEXT("Nudged by less than 50 cm, it still is"), Legs->IsAt(Place));
				Legs->GetOwner()->SetActorLocation(AtRest - FVector(65.0, 0.0, 0.0));
				TestFalse(TEXT("Pushed farther than that and out of reach, it is not"), Legs->IsAt(Place));
				Legs->GetOwner()->SetActorLocation(StandingAt(-200.0, 0.0));
				TestFalse(TEXT("No longer once it is somewhere else"), Legs->IsAt(Place));
			}

			Legs->GetOwner()->Destroy();
		}

		TestTrue(*FString::Printf(TEXT("%s ended some of these moves farther than its reach, or this shows nothing"), *Creature), ShortOfReach > 0);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IsAtAfterAMoveWithItsOwnRadius, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.IsAtAfterAMoveWithItsOwnRadius", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_IsAtAfterAMoveWithItsOwnRadius::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	FEcoMoveRequest KeepAway;
	KeepAway.Location = FVector(1000.0, 0.0, 0.0);
	KeepAway.AcceptanceRadius = 400.f;

	const FEcoMoveId Id = Legs->MoveTo(KeepAway);
	NavWorld.TickUntil(Ended(*Legs, Id), 10.0);
	TestTrue(TEXT("The move arrives at its own radius"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("The creature is where its move was sent, however close that move had to get"), Legs->IsAt(KeepAway.Location));

	// Ordered from where it already is within that radius, the move ends inside MoveTo.
	KeepAway.Location = FVector(990.0, 0.0, 0.0);
	TestFalse(TEXT("Not at a place it was never sent to"), Legs->IsAt(KeepAway.Location));
	TestTrue(TEXT("A move there arrives without a step"), Legs->GetStatus(Legs->MoveTo(KeepAway)).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("Then it is there too"), Legs->IsAt(KeepAway.Location));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IsNotAtAPlaceItsMoveFailedToReach, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.IsNotAtAPlaceItsMoveFailedToReach", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_IsNotAtAPlaceItsMoveFailedToReach::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	Legs->GetOwner()->FindComponentByClass<UCharacterMovementComponent>()->MaxWalkSpeed = 0.f;

	const FVector Place(600.0, 0.0, 0.0);
	const FEcoMoveId Id = MoveToPoint(*Legs, Place);
	TestTrue(TEXT("The move of a creature that cannot walk ends"), NavWorld.TickUntil(Ended(*Legs, Id), 15.0));
	TestEqual(TEXT("As stuck"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Stuck);
	TestFalse(TEXT("Where a move failed is not where it was sent"), Legs->IsAt(Place));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IsAtAfterAMoveToAnActor, EcoSimTests::FTestBase, "EcoSim.Locomotion.NavMeshWorld.IsAtAfterAMoveToAnActor", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoNavMeshWorldTest_IsAtAfterAMoveToAnActor::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	AStaticMeshActor* const Carrot = NavWorld.TestWorld.World->SpawnActor<AStaticMeshActor>(FVector(600.0, 0.0, 0.0), FRotator::ZeroRotator);
	FEcoMoveRequest ToCarrot;
	ToCarrot.SetTargetActor(Carrot);

	const FEcoMoveId Id = Legs->MoveTo(ToCarrot);
	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Id), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("It is where the actor stands"), Legs->IsAt(Carrot->GetActorLocation()));
	TestFalse(TEXT("A move to an actor names no location, so none is remembered, the world's origin included"), Legs->IsAt(FVector::ZeroVector));
	return true;
}

#endif
