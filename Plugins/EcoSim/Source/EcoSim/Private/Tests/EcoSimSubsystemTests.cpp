// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Curves/CurveFloat.h"
#include "EcoAgentState.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoSimSubsystemTest_KeepsCreatureObjectsAlive, "EcoSim.Agents.Subsystem.KeepsCreatureObjectsAlive", EcoSimTests::TestFlags)

bool FEcoSimSubsystemTest_KeepsCreatureObjectsAlive::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	// Referenced only by the creature: a need's curve asset, an asset its action uses and one its running action holds.
	const TWeakObjectPtr<UCurveFloat> UrgencyCurve = NewObject<UCurveFloat>(GetTransientPackage());
	const TWeakObjectPtr<UCurveFloat> ActionAsset = NewObject<UCurveFloat>(GetTransientPackage());
	const TWeakObjectPtr<UCurveFloat> HeldAsset = NewObject<UCurveFloat>(GetTransientPackage());
	FEcoTestActionCalls Calls;
	FEcoAgentHandle Rabbit;
	{
		FEcoTestAction Drink;
		Drink.Calls = &Calls;
		Drink.Asset = ActionAsset.Get();
		FEcoAgentDefinitions Definitions;
		Definitions.Needs.AddDefaulted_GetRef().UrgencyCurve.ExternalCurve = UrgencyCurve.Get();
		Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Drink));
		Rabbit = Simulation->AddAgent(Definitions);
	}

	FEcoAgentState* const State = Simulation->FindAgent(Rabbit);
	State->RunningPlan.InstanceData.InitializeAs<FEcoTestActionInstanceData>();
	State->RunningPlan.InstanceData.GetMutable<FEcoTestActionInstanceData>().Held = HeldAsset.Get();

	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	TestTrue(TEXT("While the creature lives, garbage collection keeps its need's curve"), UrgencyCurve.IsValid());
	TestTrue(TEXT("The asset its action uses"), ActionAsset.IsValid());
	TestTrue(TEXT("And the object its running action holds"), HeldAsset.IsValid());

	Simulation->RemoveAgent(Rabbit);
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	TestTrue(TEXT("Once it is removed, all three are collected, so only the creature kept them"), !UrgencyCurve.IsValid() && !ActionAsset.IsValid() && !HeldAsset.IsValid());
	return true;
}

#endif
