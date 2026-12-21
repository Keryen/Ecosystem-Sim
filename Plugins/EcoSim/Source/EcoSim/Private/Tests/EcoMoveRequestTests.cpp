// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoSimTests.h"
#include "GameFramework/Actor.h"
#include "Locomotion/EcoLocomotion.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveRequestTest_GoneTargetStillCountsAsSet, EcoSimTests::FTestBase, "EcoSim.Locomotion.Request.GoneTargetStillCountsAsSet", EcoSimTests::TestFlags)

bool FEcoMoveRequestTest_GoneTargetStillCountsAsSet::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	AActor* const Water = TestWorld.World->SpawnActor<AActor>();
	FEcoMoveRequest ToWater;
	ToWater.SetTargetActor(Water);
	const FEcoMoveRequest ToPoint;

	TestTrue(TEXT("A request with a target actor has one"), ToWater.HasTargetActor());
	TestTrue(TEXT("And gives it back"), ToWater.GetTargetActor() == Water);
	TestFalse(TEXT("A request for a point has none"), ToPoint.HasTargetActor());

	Water->Destroy();

	TestNull(TEXT("Once destroyed, the target can no longer be reached"), ToWater.GetTargetActor());
	TestTrue(TEXT("But it still counts as set, so the move fails instead of walking to Location"), ToWater.HasTargetActor());

	// An action whose stored pointer was already nulled (a stale weak pointer resolved,
	// or a strong one the garbage collector cleared) passes null.
	FEcoMoveRequest ToGoneFood;
	ToGoneFood.SetTargetActor(nullptr);

	TestTrue(TEXT("A target set to an actor already gone counts as set too"), ToGoneFood.HasTargetActor());
	TestNull(TEXT("While there is nothing to reach"), ToGoneFood.GetTargetActor());
	return true;
}

#endif
