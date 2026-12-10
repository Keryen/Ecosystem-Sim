// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoSimTests.h"
#include "GameFramework/Actor.h"
#include "Locomotion/EcoLocomotion.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoMoveRequestTest_DestroyedTargetStillCountsAsSet, "EcoSim.Locomotion.Request.DestroyedTargetStillCountsAsSet", EcoSimTests::TestFlags)

bool FEcoMoveRequestTest_DestroyedTargetStillCountsAsSet::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	AActor* const Water = TestWorld.World->SpawnActor<AActor>();
	FEcoMoveRequest ToWater;
	ToWater.TargetActor = Water;
	const FEcoMoveRequest ToPoint;

	TestTrue(TEXT("A request with a target actor has one"), ToWater.HasTargetActor());
	TestFalse(TEXT("A request for a point has none"), ToPoint.HasTargetActor());

	Water->Destroy();

	TestNull(TEXT("Once destroyed, the target can no longer be reached"), ToWater.TargetActor.Get());
	TestTrue(TEXT("But it still counts as set, so the move fails instead of walking to Location"), ToWater.HasTargetActor());
	return true;
}

#endif
