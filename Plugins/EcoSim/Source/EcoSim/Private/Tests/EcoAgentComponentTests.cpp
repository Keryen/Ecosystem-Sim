// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentComponent.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentComponentTest_Thirst, "Need.Test.AgentComponent.Thirst");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentComponentTest_AddsCreatureOnBeginPlay, "EcoSim.Agents.Component.AddsCreatureOnBeginPlay", EcoSimTests::TestFlags)

bool FEcoAgentComponentTest_AddsCreatureOnBeginPlay::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	const UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	AActor* const Rabbit = TestWorld.World->SpawnActor<AActor>();
	UEcoAgentComponent* const Agent = NewObject<UEcoAgentComponent>(Rabbit);
	Agent->Needs.AddDefaulted();
	Agent->Needs[0].Tag = TAG_AgentComponentTest_Thirst.GetTag();
	Agent->Needs[0].StartingValue = 0.4f;

	TestFalse(TEXT("Before it begins play, the component has no handle"), Agent->GetAgentHandle().IsSet());
	Agent->RegisterComponent();

	TestTrue(TEXT("Beginning play gives the component a handle"), Agent->GetAgentHandle().IsSet());
	const FEcoAgentState* const State = Simulation->FindAgent(Agent->GetAgentHandle());
	if (!TestNotNull(TEXT("The handle finds the creature in the subsystem"), State))
	{
		return true;
	}
	const FEcoNeedState* const Thirst = State->FindNeed(TAG_AgentComponentTest_Thirst.GetTag());
	if (TestNotNull(TEXT("The creature has the need set on its component"), Thirst))
	{
		TestNearlyEqual(TEXT("The need starts at the component's starting value"), Thirst->GetValue(Simulation->GetTimeSeconds()), 0.4f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentComponentTest_RemovesCreatureOnEndPlay, "EcoSim.Agents.Component.RemovesCreatureOnEndPlay", EcoSimTests::TestFlags)

bool FEcoAgentComponentTest_RemovesCreatureOnEndPlay::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	const UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	AActor* const Fox = TestWorld.World->SpawnActor<AActor>();
	UEcoAgentComponent* const Agent = NewObject<UEcoAgentComponent>(Fox);
	Agent->RegisterComponent();
	const FEcoAgentHandle Handle = Agent->GetAgentHandle();

	Fox->Destroy();

	TestFalse(TEXT("After EndPlay the component no longer holds a handle"), Agent->GetAgentHandle().IsSet());
	TestNull(TEXT("The creature is gone from the subsystem"), Simulation->FindAgent(Handle));
	return true;
}

#endif
