// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "AIController.h"
#include "EcoNavMeshTestWorld.h"
#include "EcoTestNavigation.h"
#include "GameFramework/Character.h"
#include "Locomotion/EcoGaitTags.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Creatures here walk on a NavMesh, so these tests tick the world and take a few seconds of game time each.

namespace
{
	/** How far a creature that should have stopped may still drift, in centimetres. */
	constexpr double StoppedDrift = 20.0;

	/** The creature's radius as the engine's reach test counts it: a character's capsule radius of 34, times 1.1. */
	constexpr double ReachRadius = 34.0 * 1.1;

	/** Where a character stands on the test ground: its capsule's centre, a little above its half-height. */
	FVector StandingAt(const double X, const double Y)
	{
		return FVector(X, Y, 100.0);
	}

	/** A character standing at Location, possessed by an AI controller of ControllerClass, with a NavMesh locomotion. */
	UEcoNavMeshLocomotionComponent* SpawnWalker(UWorld& World, const FVector& Location, const TSubclassOf<AAIController> ControllerClass = AAIController::StaticClass())
	{
		ACharacter* const Rabbit = World.SpawnActor<ACharacter>(Location, FRotator::ZeroRotator);
		World.SpawnActor<AAIController>(ControllerClass)->Possess(Rabbit);
		UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Rabbit);
		Legs->RegisterComponent();
		return Legs;
	}

	/** Orders a move to Location on the ground. */
	FEcoMoveId MoveToPoint(IEcoLocomotion& Locomotion, const FVector& Location, const FGameplayTag Gait = FGameplayTag())
	{
		FEcoMoveRequest Request;
		Request.Location = Location;
		Request.Gait = Gait;
		return Locomotion.MoveTo(Request);
	}

	/** Where the creature stands, flat. */
	FVector Where(const UEcoNavMeshLocomotionComponent& Legs)
	{
		return Legs.GetOwner()->GetActorLocation() * FVector(1.0, 1.0, 0.0);
	}

	/** True once the move has ended, however it ended. */
	auto Ended(const UEcoNavMeshLocomotionComponent& Legs, const FEcoMoveId Id)
	{
		return [&Legs, Id] { return Legs.GetStatus(Id).State != EEcoMoveState::Moving; };
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_MoveArrives, "EcoSim.Locomotion.NavMeshWorld.MoveArrives", EcoSimTests::TestFlags)

bool FEcoNavMeshWorldTest_MoveArrives::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FVector Burrow(800.0, 300.0, 0.0);

	const FEcoMoveId Home = MoveToPoint(*Legs, Burrow, TAG_Gait_Run);

	TestTrue(TEXT("A reachable point starts a move"), Legs->GetStatus(Home).State == EEcoMoveState::Moving);
	NavWorld.TickFor(0.3);
	TestTrue(TEXT("While it moves, the animation reads the gait it asked for"), Legs->GetCurrentGait() == TAG_Gait_Run);
	TestTrue(TEXT("The move ends"), NavWorld.TickUntil(Ended(*Legs, Home), 10.0));
	TestTrue(TEXT("As arrived"), Legs->GetStatus(Home).State == EEcoMoveState::Arrived);
	TestTrue(TEXT("Within the default acceptance radius of the point, counted from the creature's body"), FVector::Dist2D(Where(*Legs), Burrow) <= Legs->DefaultAcceptanceRadius + ReachRadius);
	TestFalse(TEXT("Once it arrived, the animation reads no gait"), Legs->GetCurrentGait().IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ActionRadiusIsUsed, "EcoSim.Locomotion.NavMeshWorld.ActionRadiusIsUsed", EcoSimTests::TestFlags)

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
	const double Distance = FVector::Dist2D(Where(*Legs), Fox);
	TestTrue(TEXT("Stopping at the action's radius"), Distance <= 400.0 + ReachRadius);
	TestTrue(TEXT("Not walking on to the default one"), Distance > Legs->DefaultAcceptanceRadius + ReachRadius + 100.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_PointWhereItStandsArrivesAtOnce, "EcoSim.Locomotion.NavMeshWorld.PointWhereItStandsArrivesAtOnce", EcoSimTests::TestFlags)

bool FEcoNavMeshWorldTest_PointWhereItStandsArrivesAtOnce::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));

	const FEcoMoveId Id = MoveToPoint(*Legs, FVector::ZeroVector);

	TestTrue(TEXT("A move to where the creature stands arrives inside MoveTo"), Legs->GetStatus(Id).State == EEcoMoveState::Arrived);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_IslandFailsWithNoPath, "EcoSim.Locomotion.NavMeshWorld.IslandFailsWithNoPath", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_ControllerFilterIsUsed, "EcoSim.Locomotion.NavMeshWorld.ControllerFilterIsUsed", EcoSimTests::TestFlags)

bool FEcoNavMeshWorldTest_ControllerFilterIsUsed::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0), AEcoTestFilteredController::StaticClass());

	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(800.0, 0.0, 0.0));

	TestEqual(TEXT("The controller's filter forbids all ordinary NavMesh, so even a near point has no path"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_StopHaltsTheCreature, "EcoSim.Locomotion.NavMeshWorld.StopHaltsTheCreature", EcoSimTests::TestFlags)

bool FEcoNavMeshWorldTest_StopHaltsTheCreature::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.5);

	Legs->Stop(Id);

	TestEqual(TEXT("A stopped move reads Stopped"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Stopped);
	const FVector StoppedAt = Where(*Legs);
	NavWorld.TickFor(1.0);
	TestTrue(TEXT("And the creature stays where it stopped"), FVector::Dist2D(Where(*Legs), StoppedAt) < StoppedDrift);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_NewOrderReplacesMovingOne, "EcoSim.Locomotion.NavMeshWorld.NewOrderReplacesMovingOne", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_TargetLeavingFailsTheMove, "EcoSim.Locomotion.NavMeshWorld.TargetLeavingFailsTheMove", EcoSimTests::TestFlags)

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
	const FVector StoppedAt = Where(*Legs);
	NavWorld.TickFor(1.0);
	TestTrue(TEXT("Instead of walking on to where the target was"), FVector::Dist2D(Where(*Legs), StoppedAt) < StoppedDrift);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RaisedTargetEndsStuck, "EcoSim.Locomotion.NavMeshWorld.RaisedTargetEndsStuck", EcoSimTests::TestFlags)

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
	TestEqual(TEXT("Stuck under the pivot: a target's pivot must sit at ground level"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Stuck);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_UnpossessingFailsTheMove, "EcoSim.Locomotion.NavMeshWorld.UnpossessingFailsTheMove", EcoSimTests::TestFlags)

bool FEcoNavMeshWorldTest_UnpossessingFailsTheMove::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0), TAG_Gait_Trot);
	NavWorld.TickFor(0.5);

	CastChecked<APawn>(Legs->GetOwner())->GetController()->UnPossess();

	TestEqual(TEXT("Losing the AI controller fails the move, which would otherwise read Moving forever"), Legs->GetStatus(Id).FailureReason, EcoNavMeshFailure::NoController);
	TestFalse(TEXT("So the animation stops reading a gait"), Legs->GetCurrentGait().IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_RemovingTheLocomotionEndsItsMove, "EcoSim.Locomotion.NavMeshWorld.RemovingTheLocomotionEndsItsMove", EcoSimTests::TestFlags)

bool FEcoNavMeshWorldTest_RemovingTheLocomotionEndsItsMove::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.5);

	Legs->DestroyComponent();

	TestEqual(TEXT("The move ends, still readable"), Legs->GetStatus(Id).FailureReason, EcoMoveFailure::Interrupted);
	const FVector StoppedAt = Where(*Legs);
	NavWorld.TickFor(1.0);
	TestTrue(TEXT("And nothing drives the pawn on"), FVector::Dist2D(Where(*Legs), StoppedAt) < StoppedDrift);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshWorldTest_DestroyingAMovingCreatureIsSafe, "EcoSim.Locomotion.NavMeshWorld.DestroyingAMovingCreatureIsSafe", EcoSimTests::TestFlags)

bool FEcoNavMeshWorldTest_DestroyingAMovingCreatureIsSafe::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*NavWorld.TestWorld.World, StandingAt(0.0, 0.0));
	const FEcoMoveId Id = MoveToPoint(*Legs, FVector(1500.0, 0.0, 0.0));
	NavWorld.TickFor(0.5);

	Legs->GetOwner()->Destroy();
	NavWorld.TickFor(0.5);

	// The pawn is unpossessed before its components end play, so the move fails as having lost its controller.
	TestTrue(TEXT("The move of a destroyed creature has ended"), Legs->GetStatus(Id).State == EEcoMoveState::Failed);
	Legs->Stop(Id);
	return true;
}

#endif
