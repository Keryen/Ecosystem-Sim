// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "AIController.h"
#include "EcoSimTests.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Locomotion/EcoGaitTags.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

// These run in worlds without a NavMesh, so every move that gets as far as the engine fails; moves that succeed are
// tested in a world with a NavMesh.

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_NavMeshTest_Hop, "Gait.Test.NavMesh.Hop");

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

	AddExpectedMessagePlain(TEXT("cannot move: it is not a pawn possessed by an AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FarAway));

	TestTrue(TEXT("A creature with no AI controller fails its move at once"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Saying why"), Status.FailureReason, EcoNavMeshFailure::NoController);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_FailsWithoutCharacterMovement, "EcoSim.Locomotion.NavMesh.FailsWithoutCharacterMovement", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_FailsWithoutCharacterMovement::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	APawn* const Statue = TestWorld.World->SpawnActor<APawn>();
	TestWorld.World->SpawnActor<AAIController>()->Possess(Statue);
	UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Statue);
	Legs->RegisterComponent();

	AddExpectedMessagePlain(TEXT("cannot move: its pawn has no Character Movement component"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FEcoMoveStatus Status = Legs->GetStatus(MoveToPoint(*Legs, FarAway));

	TestTrue(TEXT("A pawn with no Character Movement fails its move at once"), Status.State == EEcoMoveState::Failed);
	TestEqual(TEXT("Saying why"), Status.FailureReason, EcoNavMeshFailure::NoMovement);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoNavMeshLocomotionTest_GaitSetsSpeed, "EcoSim.Locomotion.NavMesh.GaitSetsSpeed", EcoSimTests::TestFlags)

bool FEcoNavMeshLocomotionTest_GaitSetsSpeed::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld(EcoSimTests::ENavigation::System);
	UEcoNavMeshLocomotionComponent* const Legs = SpawnWalker(*TestWorld.World);
	const UCharacterMovementComponent* const Movement = CastChecked<ACharacter>(Legs->GetOwner())->GetCharacterMovement();
	Legs->GaitSpeeds = { { TAG_Gait_Walk, 120.f }, { TAG_Gait_Run, 640.f } };
	Legs->DefaultGait = TAG_Gait_Walk;

	MoveToPoint(*Legs, FarAway, TAG_Gait_Run);

	TestEqual(TEXT("A move sets the creature's speed from its gait, even one the engine cannot path"), Movement->MaxWalkSpeed, 640.f);

	MoveToPoint(*Legs, FarAway);

	TestEqual(TEXT("A move with no gait uses the default gait's speed"), Movement->MaxWalkSpeed, 120.f);

	// Warned once per gait, however often it is asked for.
	AddExpectedMessagePlain(TEXT("has no speed for gait Gait.Test.NavMesh.Hop"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	MoveToPoint(*Legs, FarAway, TAG_Gait_Run);
	MoveToPoint(*Legs, FarAway, TAG_NavMeshTest_Hop);

	TestEqual(TEXT("A gait missing from the map also uses the default gait's speed"), Movement->MaxWalkSpeed, 120.f);

	MoveToPoint(*Legs, FarAway, TAG_NavMeshTest_Hop);
	return true;
}

#endif
