// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Curves/CurveFloat.h"
#include "EcoAgentState.h"
#include "EcoFakeLocomotion.h"
#include "EcoPlanTypes.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "EcoTestLocomotion.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Tests/EnsureScope.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoSimSubsystemTest_KeepsCreatureObjectsAlive, EcoSimTests::FTestBase, "EcoSim.Agents.Subsystem.KeepsCreatureObjectsAlive", EcoSimTests::TestFlags)

bool FEcoSimSubsystemTest_KeepsCreatureObjectsAlive::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	// Referenced only by the agent: a need's curve asset, an asset its action uses and one its running action holds.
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoSimSubsystemTest_ActionsGetTheirSubsystem, EcoSimTests::FTestBase, "EcoSim.Agents.Subsystem.ActionsGetTheirSubsystem", EcoSimTests::TestFlags)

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

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_SubsystemTest_Hydrated, "Fact.Test.Subsystem.Hydrated");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_SubsystemTest_Fed, "Fact.Test.Subsystem.Fed");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoSimSubsystemTest_GoalSwitchGivesEndItsSubsystem, EcoSimTests::FTestBase, "EcoSim.Agents.Subsystem.GoalSwitchGivesEndItsSubsystem", EcoSimTests::TestFlags)

bool FEcoSimSubsystemTest_GoalSwitchGivesEndItsSubsystem::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	// Quench (weight 1) wants Hydrated through a Drink; Feed (weight 2) wants Fed through an Eat, and Fed starts true.
	FEcoTestActionCalls DrinkCalls;
	FEcoTestActionCalls EatCalls;
	const UEcoSimSubsystem* SimulationAtEnd = nullptr;
	FEcoAgentDefinitions Definitions;
	{
		FEcoTestAction Drink;
		Drink.Calls = &DrinkCalls;
		Drink.TicksToFinish = 10;
		Drink.EffectsTrue.AddTag(TAG_SubsystemTest_Hydrated);
		Drink.OnEnd = [&SimulationAtEnd](FEcoActionContext& Context) { SimulationAtEnd = Context.Simulation; };
		FEcoTestAction Eat;
		Eat.Calls = &EatCalls;
		Eat.TicksToFinish = 10;
		Eat.EffectsTrue.AddTag(TAG_SubsystemTest_Fed);
		Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Drink));
		Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat));

		FEcoGoalDefinition& Quench = Definitions.Goals.AddDefaulted_GetRef();
		Quench.RequiredFacts.AddTag(TAG_SubsystemTest_Hydrated);
		FEcoGoalDefinition& Feed = Definitions.Goals.AddDefaulted_GetRef();
		Feed.RequiredFacts.AddTag(TAG_SubsystemTest_Fed);
		Feed.Weight = 2.f;
		Definitions.StartingFacts.AddTag(TAG_SubsystemTest_Fed);
	}

	const FEcoAgentHandle Rabbit = Simulation->AddAgent(Definitions);
	FEcoAgentState* const State = Simulation->FindAgent(Rabbit);

	// Frame 1 re-scores and plans the Drink (Feed is met), frame 2 starts it.
	State->NextEvaluationTime = 0.0;
	TestWorld.World->Tick(LEVELTICK_All, 1.f);
	State->NextEvaluationTime = 100.0;
	TestWorld.World->Tick(LEVELTICK_All, 1.f);
	TestTrue(TEXT("The subsystem's tick starts the Drink"), DrinkCalls.Starts == 1 && DrinkCalls.Ends == 0);

	// Fed turns false, so frame 3's re-score switches to Feed, which outranks Quench and has a plan.
	State->Planning.Facts.Set(State->Planning.Registry.Find(TAG_SubsystemTest_Fed), false);
	State->NextEvaluationTime = 0.0;
	TestWorld.World->Tick(LEVELTICK_All, 1.f);
	TestTrue(TEXT("The switch to Feed ends the Drink once, as aborted"), DrinkCalls.Ends == 1 && DrinkCalls.LastEnd == EEcoActionEnd::Aborted && State->RunningPlan.Goal == 1);
	TestTrue(TEXT("And that End gets the subsystem in its context"), SimulationAtEnd == Simulation);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoSimSubsystemTest_AddedCreatureKeepsItsLocomotion, EcoSimTests::FTestBase, "EcoSim.Agents.Subsystem.AddedCreatureKeepsItsLocomotion", EcoSimTests::TestFlags)

bool FEcoSimSubsystemTest_AddedCreatureKeepsItsLocomotion::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	const FEcoAgentHandle Rabbit = Simulation->AddAgent({}, Legs.Get());
	const FEcoAgentState* const State = Simulation->FindAgent(Rabbit);

	if (TestNotNull(TEXT("The creature is added"), State))
	{
		TestTrue(TEXT("With the locomotion it was given"), State->Locomotion.Get() == Legs.Get());
	}

	Simulation->RemoveAgent(Rabbit);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoSimSubsystemTest_AMovingAgentWithoutItsActorWarns, EcoSimTests::FTestBase, "EcoSim.Agents.Subsystem.AMovingAgentWithoutItsActorWarns", EcoSimTests::TestFlags)

bool FEcoSimSubsystemTest_AMovingAgentWithoutItsActorWarns::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	// With the actor, no warning is expected, so one fails the test.
	UEcoNavMeshLocomotionComponent* const Legs = EcoSimTests::SpawnWalker(*TestWorld.World);
	Simulation->AddAgent({}, Legs, nullptr, Legs->GetOwner());

	const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("was added without an actor")) != nullptr; });
	AddExpectedMessagePlain(TEXT("was added without an actor, so its location does not follow it"), ELogVerbosity::Warning);
	const FEcoAgentHandle Rabbit = Simulation->AddAgent({}, Legs);
	TestNotNull(TEXT("The agent is still added"), Simulation->FindAgent(Rabbit));
	return true;
}

#endif
