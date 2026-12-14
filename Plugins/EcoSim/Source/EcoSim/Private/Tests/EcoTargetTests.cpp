// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Components/SceneComponent.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Targets/EcoTargetComponent.h"
#include "Targets/EcoTargetList.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Plant, "Target.Test.Plant");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Water, "Target.Test.Water");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetListTest_AddFindsTarget, EcoSimTests::FTestBase, "EcoSim.Targets.List.AddFindsTarget", EcoSimTests::TestFlags)

bool FEcoTargetListTest_AddFindsTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0), .Value = 2.f });
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 300.0, 0.0), .Value = 5.f });

	TestEqual(TEXT("The list holds two targets"), Targets.Num(), 2);
	TestFalse(TEXT("The two handles differ"), Clover == Pond);

	const FEcoTarget* const Found = Targets.Find(Clover);
	if (TestNotNull(TEXT("The first handle finds its target"), Found))
	{
		TestEqual(TEXT("It keeps its kind"), Found->Kind, TAG_TargetTest_Plant.GetTag());
		TestEqual(TEXT("It keeps its location"), Found->Location, FVector(100.0, 0.0, 0.0));
		TestEqual(TEXT("It keeps its value"), Found->Value, 2.f);
	}

	const FEcoTarget* const FoundPond = Targets.Find(Pond);
	if (TestNotNull(TEXT("The second handle finds its own target"), FoundPond))
	{
		TestEqual(TEXT("Not the first one"), FoundPond->Kind, TAG_TargetTest_Water.GetTag());
	}

	TestNull(TEXT("A default handle finds nothing"), Targets.Find(FEcoTargetHandle()));
	TestNull(TEXT("A handle past the end finds nothing"), Targets.Find({ .Index = 5, .Generation = 1 }));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetListTest_RemovedHandleFindsNothing, EcoSimTests::FTestBase, "EcoSim.Targets.List.RemovedHandleFindsNothing", EcoSimTests::TestFlags)

bool FEcoTargetListTest_RemovedHandleFindsNothing::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag() });

	TestTrue(TEXT("Removing a target reports it was there"), Targets.Remove(Clover));
	TestEqual(TEXT("The list is empty"), Targets.Num(), 0);
	TestNull(TEXT("Its handle finds nothing"), Targets.Find(Clover));
	TestFalse(TEXT("Removing it again reports nothing was removed"), Targets.Remove(Clover));

	const FEcoTargetHandle Dandelion = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Value = 3.f });
	TestEqual(TEXT("A new target reuses the freed slot"), Dandelion.Index, Clover.Index);
	TestNull(TEXT("The old handle still finds nothing, not the new target in its slot"), Targets.Find(Clover));
	const FEcoTarget* const Found = Targets.Find(Dandelion);
	if (TestNotNull(TEXT("The new handle finds the new target"), Found))
	{
		TestEqual(TEXT("With the new target's value"), Found->Value, 3.f);
	}

	TestFalse(TEXT("Removing with a default handle removes nothing"), Targets.Remove(FEcoTargetHandle()));
	TestEqual(TEXT("The new target is still there"), Targets.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetComponentTest_RegistersOnBeginPlay, EcoSimTests::FTestBase, "EcoSim.Targets.Component.RegistersOnBeginPlay", EcoSimTests::TestFlags)

bool FEcoTargetComponentTest_RegistersOnBeginPlay::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	const UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	AActor* const Clover = TestWorld.World->SpawnActor<AActor>();
	USceneComponent* const Root = NewObject<USceneComponent>(Clover);
	Clover->SetRootComponent(Root);
	Root->RegisterComponent();
	Clover->SetActorLocation(FVector(250.0, -40.0, 10.0));
	UEcoTargetComponent* const Target = NewObject<UEcoTargetComponent>(Clover);
	Target->Kind = TAG_TargetTest_Plant.GetTag();
	Target->Value = 4.f;

	TestFalse(TEXT("Before it begins play, the component has no handle"), Target->GetTargetHandle().IsSet());
	Target->RegisterComponent();

	TestTrue(TEXT("Beginning play gives the component a handle"), Target->GetTargetHandle().IsSet());
	const FEcoTarget* const Found = Simulation->FindTarget(Target->GetTargetHandle());
	if (!TestNotNull(TEXT("The handle finds the target in the subsystem"), Found))
	{
		return true;
	}

	TestEqual(TEXT("It has the component's kind"), Found->Kind, TAG_TargetTest_Plant.GetTag());
	TestEqual(TEXT("It has the component's value"), Found->Value, 4.f);
	TestEqual(TEXT("It is where the actor is"), Found->Location, FVector(250.0, -40.0, 10.0));
	TestTrue(TEXT("It refers to the actor"), Found->Actor.Get() == Clover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetComponentTest_UnregistersOnEndPlay, EcoSimTests::FTestBase, "EcoSim.Targets.Component.UnregistersOnEndPlay", EcoSimTests::TestFlags)

bool FEcoTargetComponentTest_UnregistersOnEndPlay::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	const UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	AActor* const Pond = TestWorld.World->SpawnActor<AActor>();
	UEcoTargetComponent* const Target = NewObject<UEcoTargetComponent>(Pond);
	Target->Kind = TAG_TargetTest_Water.GetTag();
	Target->RegisterComponent();
	const FEcoTargetHandle Handle = Target->GetTargetHandle();

	Pond->Destroy();

	TestFalse(TEXT("After EndPlay the component no longer holds a handle"), Target->GetTargetHandle().IsSet());
	TestNull(TEXT("The target is gone from the subsystem"), Simulation->FindTarget(Handle));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetComponentTest_NoKindIsNoTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Component.NoKindIsNoTarget", EcoSimTests::TestFlags)

bool FEcoTargetComponentTest_NoKindIsNoTarget::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	AActor* const Rock = TestWorld.World->SpawnActor<AActor>();
	UEcoTargetComponent* const Target = NewObject<UEcoTargetComponent>(Rock);

	AddExpectedMessagePlain(TEXT("has no Kind, so it is not a target; pick a kind under Target"), ELogVerbosity::Warning);
	Target->RegisterComponent();

	TestFalse(TEXT("A component with no kind gets no handle"), Target->GetTargetHandle().IsSet());
	return true;
}

#endif
