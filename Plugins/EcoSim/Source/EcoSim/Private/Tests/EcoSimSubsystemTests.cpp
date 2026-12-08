// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Curves/CurveFloat.h"
#include "EcoAgentState.h"
#include "EcoPlanTypes.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoSimSubsystemTest_ActionsGetTheirSubsystem, "EcoSim.Agents.Subsystem.ActionsGetTheirSubsystem", EcoSimTests::TestFlags)

bool FEcoSimSubsystemTest_ActionsGetTheirSubsystem::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	FEcoTestActionCalls Calls;
	const UEcoSimSubsystem* SimulationAtStart = nullptr;
	FEcoAgentHandle HandleAtStart;
	const UEcoSimSubsystem* SimulationAtEnd = nullptr;
	FEcoTestAction Drink;
	Drink.Calls = &Calls;
	Drink.TicksToFinish = 10;
	Drink.OnStart = [&](FEcoActionContext& Context) { SimulationAtStart = Context.Simulation; HandleAtStart = Context.State.Handle; };
	Drink.OnEnd = [&](FEcoActionContext& Context) { SimulationAtEnd = Context.Simulation; };
	FEcoAgentDefinitions Definitions;
	Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Drink));
	Definitions.Goals.AddDefaulted();
	const FEcoAgentHandle Rabbit = Simulation->AddAgent(Definitions);

	// Already following a plan of one Drink, and not re-scoring during the test.
	FEcoAgentState* const State = Simulation->FindAgent(Rabbit);
	FEcoPlanActionIndices Plan;
	Plan.Add(0);
	State->RunningPlan = { .Goal = 0, .Cursor = FEcoPlanCursor(Plan) };
	State->NextEvaluationTime = 100.0;

	TestWorld.World->Tick(LEVELTICK_All, 1.f);
	TestTrue(TEXT("Started during the subsystem's tick, the action's context holds that subsystem"), Calls.Starts == 1 && SimulationAtStart == Simulation);
	TestTrue(TEXT("And its creature's state holds the creature's handle"), HandleAtStart == Rabbit);

	Simulation->RemoveAgent(Rabbit);
	TestTrue(TEXT("Ended because the creature is removed, it gets the subsystem too"), Calls.Ends == 1 && SimulationAtEnd == Simulation);
	return true;
}

#endif
