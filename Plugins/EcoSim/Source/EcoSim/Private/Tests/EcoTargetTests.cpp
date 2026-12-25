// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Components/SceneComponent.h"
#include "EcoAgentComponent.h"
#include "EcoAgentState.h"
#include "EcoAgentUpdate.h"
#include "EcoFakeLocomotion.h"
#include "EcoPlanExecution.h"
#include "EcoPlanTypes.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Targets/EcoTargetComponent.h"
#include "Targets/EcoTargetList.h"
#include "Tests/EnsureScope.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Plant, "Target.Test.Plant");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Clover, "Target.Test.Plant.Clover");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Water, "Target.Test.Water");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_JumpDone, "Fact.Test.Targets.JumpDone");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetListTest_AddFindsTarget, EcoSimTests::FTestBase, "EcoSim.Targets.List.AddFindsTarget", EcoSimTests::TestFlags)

bool FEcoTargetListTest_AddFindsTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 300.0, 0.0) });

	TestEqual(TEXT("The list holds two targets"), Targets.Num(), 2);
	TestFalse(TEXT("The two handles differ"), Clover == Pond);

	const FEcoTarget* const Found = Targets.Find(Clover);
	if (TestNotNull(TEXT("The first handle finds its target"), Found))
	{
		TestEqual(TEXT("It keeps its kind"), Found->Kind, TAG_TargetTest_Plant.GetTag());
		TestEqual(TEXT("It keeps its location"), Found->Location, FVector(100.0, 0.0, 0.0));
	}

	const FEcoTarget* const FoundPond = Targets.Find(Pond);
	if (TestNotNull(TEXT("The second handle finds its own target"), FoundPond))
	{
		TestEqual(TEXT("Not the first one"), FoundPond->Kind, TAG_TargetTest_Water.GetTag());
	}

	TestNull(TEXT("A default handle finds nothing"), Targets.Find(FEcoTargetHandle()));
	TestNull(TEXT("A handle one past the last slot finds nothing"), Targets.Find({ .Index = 2, .Generation = 1 }));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetListTest_RemoveKeepsOtherTargets, EcoSimTests::FTestBase, "EcoSim.Targets.List.RemoveKeepsOtherTargets", EcoSimTests::TestFlags)

bool FEcoTargetListTest_RemoveKeepsOtherTargets::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 300.0, 0.0) });

	Targets.Remove(Clover);
	const FEcoTarget* const PondBefore = Targets.Find(Pond);
	if (TestNotNull(TEXT("Removing the first target leaves the second"), PondBefore))
	{
		TestEqual(TEXT("Unchanged"), PondBefore->Location, FVector(0.0, 300.0, 0.0));
	}

	const FEcoTargetHandle Dandelion = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(-50.0, 0.0, 0.0) });
	TestEqual(TEXT("The new target takes the removed target's slot"), Dandelion.Index, Clover.Index);
	const FEcoTarget* const PondAfter = Targets.Find(Pond);
	if (TestNotNull(TEXT("The second target is still found after the add"), PondAfter))
	{
		TestEqual(TEXT("Still where it was, not overwritten"), PondAfter->Location, FVector(0.0, 300.0, 0.0));
	}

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

	const FEcoTargetHandle Dandelion = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(-50.0, 0.0, 0.0) });
	TestEqual(TEXT("A new target reuses the freed slot"), Dandelion.Index, Clover.Index);
	TestNull(TEXT("The old handle still finds nothing, not the new target in its slot"), Targets.Find(Clover));
	const FEcoTarget* const Found = Targets.Find(Dandelion);
	if (TestNotNull(TEXT("The new handle finds the new target"), Found))
	{
		TestEqual(TEXT("At the new target's location"), Found->Location, FVector(-50.0, 0.0, 0.0));
	}

	TestFalse(TEXT("Removing with a default handle removes nothing"), Targets.Remove(FEcoTargetHandle()));
	TestEqual(TEXT("The new target is still there"), Targets.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetListTest_SetLocationMovesOnlyThatTarget, EcoSimTests::FTestBase, "EcoSim.Targets.List.SetLocationMovesOnlyThatTarget", EcoSimTests::TestFlags)

bool FEcoTargetListTest_SetLocationMovesOnlyThatTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 300.0, 0.0) });

	TestTrue(TEXT("Setting a target's location reports it was there"), Targets.SetLocation(Clover, FVector(120.0, 0.0, -5.0)));
	if (const FEcoTarget* const Moved = Targets.Find(Clover); TestNotNull(TEXT("The moved target is still found"), Moved))
	{
		TestEqual(TEXT("It is at its new location"), Moved->Location, FVector(120.0, 0.0, -5.0));
	}

	if (const FEcoTarget* const Other = Targets.Find(Pond); TestNotNull(TEXT("The other target is still found"), Other))
	{
		TestEqual(TEXT("The other target has not moved"), Other->Location, FVector(0.0, 300.0, 0.0));
	}

	TestTrue(TEXT("Setting a later slot's location reports it was there"), Targets.SetLocation(Pond, FVector(0.0, 320.0, 0.0)));
	if (const FEcoTarget* const Moved = Targets.Find(Pond); TestNotNull(TEXT("The later target is still found"), Moved))
	{
		TestEqual(TEXT("The later target is at its new location"), Moved->Location, FVector(0.0, 320.0, 0.0));
	}

	if (const FEcoTarget* const First = Targets.Find(Clover); TestNotNull(TEXT("The first target is still found"), First))
	{
		TestEqual(TEXT("The first target stays where it was set"), First->Location, FVector(120.0, 0.0, -5.0));
	}

	Targets.Remove(Clover);
	const FEcoTargetHandle Dandelion = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(-50.0, 0.0, 0.0) });
	TestFalse(TEXT("A removed target's handle moves nothing"), Targets.SetLocation(Clover, FVector(999.0, 0.0, 0.0)));
	if (const FEcoTarget* const InSameSlot = Targets.Find(Dandelion); TestNotNull(TEXT("The target in the reused slot is found"), InSameSlot))
	{
		TestEqual(TEXT("The target now in that slot has not moved"), InSameSlot->Location, FVector(-50.0, 0.0, 0.0));
	}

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

	TestFalse(TEXT("Before it begins play, the component has no handle"), Target->GetTargetHandle().IsSet());
	Target->RegisterComponent();

	TestTrue(TEXT("Beginning play gives the component a handle"), Target->GetTargetHandle().IsSet());
	const FEcoTarget* const Found = Simulation->FindTarget(Target->GetTargetHandle());
	if (!TestNotNull(TEXT("The handle finds the target in the subsystem"), Found))
	{
		return true;
	}

	TestEqual(TEXT("It has the component's kind"), Found->Kind, TAG_TargetTest_Plant.GetTag());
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
	TestTrue(TEXT("The target was added when it began play"), Handle.IsSet());
	TestNotNull(TEXT("The subsystem has it before EndPlay"), Simulation->FindTarget(Handle));

	Pond->Destroy();

	TestFalse(TEXT("After EndPlay the component no longer holds a handle"), Target->GetTargetHandle().IsSet());
	TestNull(TEXT("The target is gone from the subsystem"), Simulation->FindTarget(Handle));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetComponentTest_UpdateLocationMovesTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Component.UpdateLocationMovesTarget", EcoSimTests::TestFlags)

bool FEcoTargetComponentTest_UpdateLocationMovesTarget::RunTest(const FString& Parameters)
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
	UEcoTargetComponent* const Target = NewObject<UEcoTargetComponent>(Clover);
	Target->Kind = TAG_TargetTest_Plant.GetTag();
	Target->RegisterComponent();

	// As a spawner moving the actor after it began play, or the actor's own Event BeginPlay snapping it to the ground.
	Clover->SetActorLocation(FVector(250.0, -40.0, 10.0));
	const FEcoTarget* Found = Simulation->FindTarget(Target->GetTargetHandle());
	if (!TestNotNull(TEXT("The target was added when it began play"), Found))
	{
		return true;
	}

	TestEqual(TEXT("Moving the actor alone leaves the target where it began play"), Found->Location, FVector::ZeroVector);

	Target->UpdateLocation();
	Found = Simulation->FindTarget(Target->GetTargetHandle());
	if (TestNotNull(TEXT("The target is still there after the update"), Found))
	{
		TestEqual(TEXT("Update Location moves the target to where the actor is now"), Found->Location, FVector(250.0, -40.0, 10.0));
	}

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

	Target->UpdateLocation();
	TestFalse(TEXT("Update Location on a component that is not a target adds nothing, silently"), Target->GetTargetHandle().IsSet());
	return true;
}

namespace
{
	/** An agent standing at the origin, for the selector tests. */
	TStrongObjectPtr<UEcoFakeLocomotion> MakeCreatureAtOrigin()
	{
		TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
		Legs->Location = FVector::ZeroVector;
		return Legs;
	}

	/** The selector tests' Sense Range, in centimetres. */
	constexpr float TestRange = 2000.f;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_ChoosesTheNearestOfTheKind, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.ChoosesTheNearestOfTheKind", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_ChoosesTheNearestOfTheKind::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(0.0, 500.0, 0.0) });
	const FEcoTargetHandle Dandelion = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(-300.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	const FEcoTargetSelection Selection = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, TestRange);

	TestTrue(TEXT("The selection says a target was chosen"), Selection.Outcome == EEcoTargetSelectionOutcome::Chosen);
	TestTrue(TEXT("The nearest plant is chosen, not the nearer pond of another kind"), Selection.TargetHandle == Dandelion);
	TestEqual(TEXT("At its straight-line distance"), Selection.Distance, 300.0);
	TestEqual(TEXT("With no reason"), Selection.FailureReason, FName());
	TestEqual(TEXT("Only the chosen one was tested, since it was reachable"), Selection.ReachTests, 1);
	TestTrue(TEXT("At its location"), Legs->ReachQueries == TArray<FVector>{ FVector(-300.0, 0.0, 0.0) });
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_KindsUnderTheKindCount, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.KindsUnderTheKindCount", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_KindsUnderTheKindCount::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(200.0, 0.0, 0.0) });
	const FEcoTargetHandle Plant = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	TestTrue(TEXT("Asking for clover finds only clover, not the nearer plant of the parent kind"), Targets.Select(FGameplayTagContainer(TAG_TargetTest_Clover.GetTag()), *Legs->Location, *Legs, TestRange).TargetHandle == Clover);

	Targets.Remove(Plant);
	TestTrue(TEXT("Asking for a plant finds clover, a kind under it"), Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, TestRange).TargetHandle == Clover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_EqualDistancesGoToTheLowerSlot, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.EqualDistancesGoToTheLowerSlot", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_EqualDistancesGoToTheLowerSlot::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(50.0, 0.0, 0.0) });
	const FEcoTargetHandle East = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(400.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(-400.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	TestTrue(TEXT("Of two plants at the same distance, the one in the lower slot wins, so the same state gives the same choice"), Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, TestRange).TargetHandle == East);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_RemovedTargetsAreNotChosen, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.RemovedTargetsAreNotChosen", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_RemovedTargetsAreNotChosen::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Eaten = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Farther = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(600.0, 0.0, 0.0) });
	Targets.Remove(Eaten);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	TestTrue(TEXT("A removed target is not chosen, even where it was nearest"), Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, TestRange).TargetHandle == Farther);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_OnlyTargetsCloserThanTheRangeCount, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.OnlyTargetsCloserThanTheRangeCount", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_OnlyTargetsCloserThanTheRangeCount::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(1500.0, 0.0, 0.0) });
	const FEcoTargetHandle AtEdge = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector::ZeroVector });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->Location = FVector(-1000.0, 0.0, 0.0);

	const FEcoTargetSelection Far = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, 1000.f);
	TestFalse(TEXT("A plant 25 m away and one exactly at the range's edge are both out of a 10 m range"), Far.TargetHandle.IsSet());
	TestTrue(TEXT("Ending with NoneInRange"), Far.Outcome == EEcoTargetSelectionOutcome::NoneInRange);
	TestEqual(TEXT("Saying none is in range"), Far.FailureReason, EcoTargetFailure::NoneInRange);
	TestEqual(TEXT("With the nearest one's distance, to show against the range"), Far.NearestOutOfRange, 1000.0);
	TestTrue(TEXT("And which target it is, the nearer of the two"), Far.NearestOutOfRangeHandle == AtEdge);
	TestEqual(TEXT("Without testing any"), Far.ReachTests, 0);

	const FEcoTargetHandle JustInside = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(-1.0, 0.0, 0.0) });
	const FEcoTargetSelection Near = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, 1000.f);
	TestTrue(TEXT("A plant 1 cm inside the range's edge is chosen"), Near.TargetHandle == JustInside);
	TestEqual(TEXT("At 999 cm"), Near.Distance, 999.0);
	Targets.Remove(JustInside);

	Legs->Location = FVector::ZeroVector;
	TestEqual(TEXT("A range of 0 senses nothing, not even a plant where the creature stands"), Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, 0.f).FailureReason, EcoTargetFailure::NoneInRange);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_UnreachableTargetsAreSkippedNearestFirst, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.UnreachableTargetsAreSkippedNearestFirst", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_UnreachableTargetsAreSkippedNearestFirst::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Reachable = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(200.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(FVector(100.0, 0.0, 0.0), { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	Legs->ReachAnswers.Add(FVector(200.0, 0.0, 0.0), { .Result = EEcoReach::Unreachable, .FailureReason = TEXT("TargetOffNavMesh") });

	const FEcoTargetSelection Selection = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, TestRange);

	TestTrue(TEXT("A target is chosen past the unreachable ones"), Selection.Outcome == EEcoTargetSelectionOutcome::Chosen);
	TestTrue(TEXT("The nearest reachable plant is chosen"), Selection.TargetHandle == Reachable);
	TestTrue(TEXT("Each was tested nearest first, until one was reachable"), Legs->ReachQueries == TArray<FVector>{ FVector(100.0, 0.0, 0.0), FVector(200.0, 0.0, 0.0), FVector(300.0, 0.0, 0.0) });
	TestEqual(TEXT("Three tests"), Selection.ReachTests, 3);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_NoneReachableKeepsTheNearest, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.NoneReachableKeepsTheNearest", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_NoneReachableKeepsTheNearest::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const FEcoTargetHandle Nearest = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(FVector(100.0, 0.0, 0.0), { .Result = EEcoReach::Unreachable, .FailureReason = TEXT("TargetOffNavMesh") });
	Legs->ReachAnswers.Add(FVector(300.0, 0.0, 0.0), { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });

	const FEcoTargetSelection Selection = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, TestRange);

	TestFalse(TEXT("With no plant reachable, none is chosen"), Selection.TargetHandle.IsSet());
	TestTrue(TEXT("Ending with NoneReachable"), Selection.Outcome == EEcoTargetSelectionOutcome::NoneReachable);
	TestEqual(TEXT("Saying none is reachable"), Selection.FailureReason, EcoTargetFailure::NoneReachable);
	TestTrue(TEXT("Keeping the nearest, for the debugger"), Selection.NearestUnreachableHandle == Nearest);
	TestEqual(TEXT("With its own reason"), Selection.NearestUnreachableReason, FName(TEXT("TargetOffNavMesh")));
	TestEqual(TEXT("Both were tested"), Selection.ReachTests, 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_CannotTellStopsTesting, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.CannotTellStopsTesting", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_CannotTellStopsTesting::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(200.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(FVector(100.0, 0.0, 0.0), { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("OffNavMesh") });

	const FEcoTargetSelection Selection = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, TestRange);

	TestFalse(TEXT("When the creature cannot test any target, none is chosen"), Selection.TargetHandle.IsSet());
	TestTrue(TEXT("Ending with CannotTell, which a caller can tell from the reason alone"), Selection.Outcome == EEcoTargetSelectionOutcome::CannotTell);
	TestEqual(TEXT("With the locomotion's reason"), Selection.FailureReason, FName(TEXT("OffNavMesh")));
	TestEqual(TEXT("After one test, not one per target"), Selection.ReachTests, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_AnswerWithoutReasonIsRefused, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.AnswerWithoutReasonIsRefused", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_AnswerWithoutReasonIsRefused::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(FVector(100.0, 0.0, 0.0), { .Result = EEcoReach::Unreachable });

	// Handles only this ensure, so any other still fails the test;
	// it fires once per session, so its count is not checked.
	const FEnsureScope MissingReason([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("answered a reach test without a reason")) != nullptr; });
	AddExpectedMessagePlain(TEXT("answered a reach test without a reason"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	const FEcoTargetSelection Unreachable = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, TestRange);

	TestTrue(TEXT("An Unreachable answer still counts: no plant is reachable"), Unreachable.Outcome == EEcoTargetSelectionOutcome::NoneReachable);
	TestEqual(TEXT("Its reason is named for the debugger"), Unreachable.NearestUnreachableReason, EcoTargetFailure::MissingReason);

	// What a locomotion that returns a default answer gives.
	Legs->ReachAnswers.Add(FVector(100.0, 0.0, 0.0), FEcoReachTest());
	const FEcoTargetSelection CannotTell = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, TestRange);

	TestTrue(TEXT("A CannotTell answer still ends the selection"), CannotTell.Outcome == EEcoTargetSelectionOutcome::CannotTell);
	TestEqual(TEXT("With a named reason, never none"), CannotTell.FailureReason, EcoTargetFailure::MissingReason);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_NoneOfTheKindSaysSo, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.NoneOfTheKindSaysSo", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_NoneOfTheKindSaysSo::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	const FEcoTargetSelection Selection = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, TestRange);
	TestTrue(TEXT("With no plant in the world, the selection says so, apart from none in range"), Selection.Outcome == EEcoTargetSelectionOutcome::NoneOfKind);
	TestEqual(TEXT("Saying why"), Selection.FailureReason, EcoTargetFailure::NoneOfKind);

	// Handles only this ensure, so any other still fails the test;
	// it fires once per session, so its count is not checked.
	const FEnsureScope EmptyKind([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("selected targets with no kind")) != nullptr; });
	AddExpectedMessagePlain(TEXT("selected targets with no kind"), ELogVerbosity::Warning);
	TestTrue(TEXT("Selecting with no kind is refused, and finds none of it"), Targets.Select(FGameplayTagContainer(), *Legs->Location, *Legs, TestRange).Outcome == EEcoTargetSelectionOutcome::NoneOfKind);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_DistanceIsMeasuredIn3D, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.DistanceIsMeasuredIn3D", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_DistanceIsMeasuredIn3D::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(600.0, 0.0, 800.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	const FEcoTargetSelection Selection = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, 900.f);
	TestTrue(TEXT("A plant 6 m away on the flat but 8 m up is 10 m away, out of a 9 m range"), Selection.Outcome == EEcoTargetSelectionOutcome::NoneInRange);
	TestEqual(TEXT("At its distance in 3D"), Selection.NearestOutOfRange, 1000.0);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Stone, "Target.Test.Stone");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_ASetFindsTheNearestOfAnyOfItsKinds, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.ASetFindsTheNearestOfAnyOfItsKinds", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_ASetFindsTheNearestOfAnyOfItsKinds::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Stone.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(200.0, 0.0, 0.0) });
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FGameplayTagContainer WaterOrPlant(TAG_TargetTest_Water.GetTag());
	WaterOrPlant.AddTag(TAG_TargetTest_Plant);

	TestTrue(TEXT("The nearest target of any kind in the set, or under one of them, wins; a nearer kind outside the set does not count"),
		Targets.Select(WaterOrPlant, *Legs->Location, *Legs, TestRange).TargetHandle == Clover);

	Targets.Remove(Clover);
	TestTrue(TEXT("Without the clover, the pond of the set's other kind is chosen"), Targets.Select(WaterOrPlant, *Legs->Location, *Legs, TestRange).TargetHandle == Pond);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_PriorityComesBeforeDistance, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.PriorityComesBeforeDistance", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_PriorityComesBeforeDistance::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle FarClover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(400.0, 0.0, 0.0) });
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const FGameplayTagContainer Kinds(TAG_TargetTest_Plant.GetTag());
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const auto PreferClover = [](const FEcoTargetHandle& Handle, const FEcoTarget& Target, const double Distance)
	{
		return Target.Kind == TAG_TargetTest_Clover.GetTag() ? 2.f : 1.f;
	};

	const FEcoTargetSelection Best = Targets.Select(Kinds, *Legs->Location, *Legs, TestRange, PreferClover);
	TestTrue(TEXT("Clover comes before a nearer plant, and of two clovers the nearest"), Best.TargetHandle == Clover);
	TestEqual(TEXT("The selection keeps its distance"), Best.Distance, 300.0);
	TestTrue(TEXT("Only it was tested"), Legs->ReachQueries == TArray<FVector>{ FVector(300.0, 0.0, 0.0) });

	const auto PreferNone = [](const FEcoTargetHandle&, const FEcoTarget&, const double) { return 0.f; };
	TestTrue(TEXT("A priority of 0 only comes last: with nothing better, the nearest is still chosen"), Targets.Select(Kinds, *Legs->Location, *Legs, TestRange, PreferNone).TargetHandle == Near);

	Legs->ReachAnswers.Add(FVector(300.0, 0.0, 0.0), { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	TestTrue(TEXT("Out of reach, the other clover is next"), Targets.Select(Kinds, *Legs->Location, *Legs, TestRange, PreferClover).TargetHandle == FarClover);

	Legs->ReachAnswers.Add(FVector(400.0, 0.0, 0.0), { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	Legs->ReachAnswers.Add(FVector(100.0, 0.0, 0.0), { .Result = EEcoReach::Unreachable, .FailureReason = TEXT("TargetOffNavMesh") });
	const FEcoTargetSelection None = Targets.Select(Kinds, *Legs->Location, *Legs, TestRange, PreferClover);
	TestTrue(TEXT("With none in reach, the debugger names the nearest, though it was tested last"), None.NearestUnreachableHandle == Near);
	TestEqual(TEXT("With its own reason"), None.NearestUnreachableReason, FName(TEXT("TargetOffNavMesh")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetListTest_AddRefusesAnEmptyKind, EcoSimTests::FTestBase, "EcoSim.Targets.List.AddRefusesAnEmptyKind", EcoSimTests::TestFlags)

bool FEcoTargetListTest_AddRefusesAnEmptyKind::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;

	// Handles only this ensure, so any other still fails the test;
	// it fires once per session, so its count is not checked.
	const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("a target with no kind was refused")) != nullptr; });
	AddExpectedMessagePlain(TEXT("a target with no kind was refused"), ELogVerbosity::Warning);
	TestFalse(TEXT("A target with no kind gets no handle"), Targets.Add({ .Location = FVector(100.0, 0.0, 0.0) }).IsSet());
	TestEqual(TEXT("It was not added"), Targets.Num(), 0);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Wanted, "Fact.Test.Target.Wanted");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Never, "Fact.Test.Target.Never");

	/**
	 * Adds a goal that can use every action already in Definitions but never has a plan,
	 * so each re-score looks for the targets of them all and nothing runs.
	 */
	void GiveGoalWithoutPlan(FEcoAgentDefinitions& Definitions)
	{
		Definitions.Goals.AddDefaulted_GetRef().RequiredFacts.AddTag(TAG_TargetTest_Wanted);
		for (TInstancedStruct<FEcoAction>& Action : Definitions.Actions)
		{
			Action.GetMutable().PreconditionsTrue.AddTag(TAG_TargetTest_Never);
			Action.GetMutable().EffectsTrue.AddTag(TAG_TargetTest_Wanted);
		}
	}

	/**
	 * An agent with one test action per kind, built for planning; an empty kind gives an action with no target.
	 * Each re-score looks for every kind and nothing runs, as GiveGoalWithoutPlan.
	 */
	FEcoAgentState MakeCreatureWithKinds(const TArray<FGameplayTag>& Kinds)
	{
		FEcoAgentState State;
		for (const FGameplayTag& Kind : Kinds)
		{
			FEcoTestAction Action;
			Action.TargetKinds = FGameplayTagContainer(Kind);
			State.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
		}

		GiveGoalWithoutPlan(State.Definitions);
		State.Planning.Build(State.Definitions);
		return State;
	}

	/** Simulation seconds between two frames in the agent tests. */
	constexpr float TargetTestFrame = 0.1f;

}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_KindsComeFromTheActions, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.KindsComeFromTheActions", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_KindsComeFromTheActions::RunTest(const FString& Parameters)
{
	const FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Water, FGameplayTag(), TAG_TargetTest_Plant, TAG_TargetTest_Water, TAG_TargetTest_Clover });

	const TArray<FGameplayTagContainer> Expected{ FGameplayTagContainer(TAG_TargetTest_Water.GetTag()), FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()),
		FGameplayTagContainer(TAG_TargetTest_Clover.GetTag()) };
	TestTrue(TEXT("Each kind the actions name, once, first mention first; a kind under another is a kind of its own"), Rabbit.Planning.TargetKinds == Expected);
	const TArray<int32> ExpectedActionKinds{ 0, INDEX_NONE, 1, 0, 2 };
	TestTrue(TEXT("Each action knows its kind's place in that list; an action with no kind has none"), Rabbit.Planning.ActionTargetKinds == ExpectedActionKinds);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_SameSetInAnyOrderIsOneSelection, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.SameSetInAnyOrderIsOneSelection", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_SameSetInAnyOrderIsOneSelection::RunTest(const FString& Parameters)
{
	FGameplayTagContainer WaterThenPlant(TAG_TargetTest_Water.GetTag());
	WaterThenPlant.AddTag(TAG_TargetTest_Plant);
	FGameplayTagContainer PlantThenWater(TAG_TargetTest_Plant.GetTag());
	PlantThenWater.AddTag(TAG_TargetTest_Water);
	const FGameplayTagContainer OnlyPlant(TAG_TargetTest_Plant.GetTag());

	FEcoAgentState Rabbit;
	for (const FGameplayTagContainer& Kinds : { WaterThenPlant, PlantThenWater, OnlyPlant })
	{
		FEcoTestAction Action;
		Action.TargetKinds = Kinds;
		Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
	}

	Rabbit.Planning.Build(Rabbit.Definitions);

	TestEqual(TEXT("Two sets holding the same kinds in another order are one selection; a set inside another is its own"), Rabbit.Planning.TargetKinds.Num(), 2);
	const TArray<int32> ExpectedActionKinds{ 0, 0, 1 };
	TestTrue(TEXT("Both actions naming the same set share its selection"), Rabbit.Planning.ActionTargetKinds == ExpectedActionKinds);

	FEcoAgentState Fox;
	for (const FGameplayTagContainer& Kinds : { OnlyPlant, WaterThenPlant })
	{
		FEcoTestAction Action;
		Action.TargetKinds = Kinds;
		Fox.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
	}

	Fox.Planning.Build(Fox.Definitions);
	const TArray<int32> SmallerFirst{ 0, 1 };
	TestTrue(TEXT("A set named after one it contains is still its own selection"), Fox.Planning.ActionTargetKinds == SmallerFirst);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_RepeatedOrEmptyTagsDoNotChangeASet, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.RepeatedOrEmptyTagsDoNotChangeASet", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_RepeatedOrEmptyTagsDoNotChangeASet::RunTest(const FString& Parameters)
{
	FGameplayTagContainer WaterOrPlant(TAG_TargetTest_Water.GetTag());
	WaterOrPlant.AddTag(TAG_TargetTest_Plant);
	// Built from arrays, which keep repeated and empty tags as given.
	const FGameplayTagContainer WaterTwice = FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{ TAG_TargetTest_Water, TAG_TargetTest_Water });
	const FGameplayTagContainer OnlyEmpty = FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{ FGameplayTag() });

	FEcoAgentState Rabbit;
	for (const FGameplayTagContainer& Kinds : { WaterOrPlant, WaterTwice, OnlyEmpty })
	{
		FEcoTestAction Action;
		Action.TargetKinds = Kinds;
		Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
	}

	Rabbit.Planning.Build(Rabbit.Definitions);

	const TArray<int32> ExpectedActionKinds{ 0, 1, INDEX_NONE };
	TestTrue(TEXT("A repeated tag counts once, so water twice is water alone and not water or plant; a set of empty tags needs no target"),
		Rabbit.Planning.ActionTargetKinds == ExpectedActionKinds);
	TestTrue(TEXT("The creature's second set is water alone"), Rabbit.Planning.TargetKinds.Num() == 2 && Rabbit.Planning.TargetKinds[1] == FGameplayTagContainer(TAG_TargetTest_Water.GetTag()));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_CreatureSelectsWithTheWholeSet, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.CreatureSelectsWithTheWholeSet", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_CreatureSelectsWithTheWholeSet::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FGameplayTagContainer WaterOrPlant(TAG_TargetTest_Water.GetTag());
	WaterOrPlant.AddTag(TAG_TargetTest_Plant);

	FEcoAgentState Rabbit;
	FEcoTestAction Action;
	Action.TargetKinds = WaterOrPlant;
	Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
	GiveGoalWithoutPlan(Rabbit.Definitions);
	Rabbit.Planning.Build(Rabbit.Definitions);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The creature selects with every kind of the set, so the clover under its second kind is chosen"),
		Rabbit.TargetSelections.Num() == 1 && Rabbit.TargetSelections[0].TargetHandle == Clover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_UnknownKindReadsNoneOfKind, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.UnknownKindReadsNoneOfKind", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_UnknownKindReadsNoneOfKind::RunTest(const FString& Parameters)
{
	// What an action keeps after its kind was deleted from the project's tags: the old name, loaded as is.
	FGameplayTag Deleted;
	Deleted.FromExportString(TEXT("(TagName=\"Target.Test.Deleted\")"), PPF_SerializedAsImportText);

	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ Deleted });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	// No warning or ensure: an unexpected one fails the test. MatchesTag is called on each target's own kind,
	// which the list holds only when the project has it, and an unknown kind passed to it matches nothing.
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("A kind the project no longer has finds no target, as a kind with none placed"), Rabbit.TargetSelections.Num() == 1 && Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::NoneOfKind);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_SelectsEachKindAtARescore, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.SelectsEachKindAtARescore", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_SelectsEachKindAtARescore::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 500.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant, TAG_TargetTest_Water });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	Rabbit.NextEvaluationTime = 1.0;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.9, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("Nothing is selected before the first re-score"), Rabbit.TargetSelections.Num(), 0);

	EcoAgentUpdate::Tick(Rabbit, Scratch, 1.0, TargetTestFrame, nullptr, &Targets);
	if (!TestEqual(TEXT("At the re-score, one selection per kind"), Rabbit.TargetSelections.Num(), 2))
	{
		return false;
	}

	TestTrue(TEXT("The plant kind finds the clover under it"), Rabbit.TargetSelections[0].TargetHandle == Clover);
	TestEqual(TEXT("At its distance"), Rabbit.TargetSelections[0].Distance, 300.0);
	TestTrue(TEXT("The water kind finds the pond"), Rabbit.TargetSelections[1].TargetHandle == Pond);

	// Between re-scores nothing is selected, so a nearer plant waits for the next one.
	const FEcoTargetHandle Nearer = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const int32 TestsBefore = Legs->ReachQueries.Num();
	EcoAgentUpdate::Tick(Rabbit, Scratch, 1.1, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("No reach test between re-scores"), Legs->ReachQueries.Num(), TestsBefore);
	TestTrue(TEXT("The selection stays until the next re-score"), Rabbit.TargetSelections[0].TargetHandle == Clover);

	EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The next re-score finds the nearer plant"), Rabbit.TargetSelections[0].TargetHandle == Nearer);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_SenseRangeLimitsSelection, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.SenseRangeLimitsSelection", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_SenseRangeLimitsSelection::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Sense Range is 20 m unless set"), FEcoAgentDefinitions().SenseRange, 2000.f);
	TestEqual(TEXT("On the agent component too"), GetDefault<UEcoAgentComponent>()->SenseRange, 2000.f);

	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(1000.0, 0.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	Rabbit.Definitions.SenseRange = 500.f;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("A plant 10 m away is out of a 5 m Sense Range"), Rabbit.TargetSelections.Num() == 1 && Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::NoneInRange);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_NoLocomotionSelectsNothing, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.NoLocomotionSelectsNothing", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_NoLocomotionSelectsNothing::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	if (!TestEqual(TEXT("One selection per kind"), Rabbit.TargetSelections.Num(), 1))
	{
		return false;
	}

	TestTrue(TEXT("An agent with no locomotion can go to no target"), Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::NoLocomotion);
	TestEqual(TEXT("And says so"), Rabbit.TargetSelections[0].FailureReason, EcoMoveFailure::NoLocomotion);
	TestFalse(TEXT("It is not asked again before the next re-score"), EcoAgentUpdate::IsRetryingSelection(Rabbit));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_NoLocationSelectsNothing, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.NoLocationSelectsNothing", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_NoLocationSelectsNothing::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	if (!TestEqual(TEXT("One selection per kind"), Rabbit.TargetSelections.Num(), 1))
	{
		return false;
	}

	TestTrue(TEXT("An agent that is nowhere chooses nothing"), Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::NoLocation);
	TestEqual(TEXT("And says so"), Rabbit.TargetSelections[0].FailureReason, EcoTargetFailure::NoLocation);
	TestEqual(TEXT("Without testing any target"), Legs->ReachQueries.Num(), 0);

	Rabbit.Location = FVector::ZeroVector;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("An agent with no actor selects from the location its state holds"), Rabbit.TargetSelections[0].TargetHandle == Plant);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_SelectsFromWhereTheActionMovedIt, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.SelectsFromWhereTheActionMovedIt", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_SelectsFromWhereTheActionMovedIt::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	ACharacter* const Body = TestWorld.World->SpawnActor<ACharacter>();
	const FVector FromFeet = Body->GetActorLocation() - Body->GetNavAgentLocation();
	Body->SetActorLocation(FromFeet);
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(1000.0, 0.0, 0.0) });

	FEcoTestActionCalls Calls;
	FEcoTestAction Jump;
	Jump.Calls = &Calls;
	Jump.TicksToFinish = 10;
	Jump.EffectsTrue.AddTag(TAG_TargetTest_JumpDone);
	Jump.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
	Jump.OnTick = [Body, &FromFeet](FEcoActionContext&) { Body->SetActorLocation(FVector(700.0, 0.0, 0.0) + FromFeet); };
	FEcoAgentState Rabbit;
	Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Jump));
	Rabbit.Definitions.Goals.AddDefaulted_GetRef().RequiredFacts.AddTag(TAG_TargetTest_JumpDone);
	Rabbit.Planning.Build(Rabbit.Definitions);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Actor = Body;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The first selection measures from the actor's feet"), Rabbit.TargetSelections.Num() == 1 && FMath::IsNearlyEqual(Rabbit.TargetSelections[0].Distance, 1000.0));
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The action starts, and moves nothing yet"), Calls.Starts == 1 && Calls.Ticks == 0);
	Rabbit.NextEvaluationTime = 0.2;
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("A selection in the update whose action moved the agent measures from where it is now"),
		Calls.Ticks == 1 && Rabbit.TargetSelections[0].TargetHandle == Plant && FMath::IsNearlyEqual(Rabbit.TargetSelections[0].Distance, 300.0));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_ARetrySelectsFromWhereTheActorIs, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.ARetrySelectsFromWhereTheActorIs", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_ARetrySelectsFromWhereTheActorIs::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	AActor* const Body = TestWorld.World->SpawnActor<AActor>();
	Body->SetRootComponent(NewObject<USceneComponent>(Body));
	const FVector PlantLocation(1000.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = PlantLocation });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PlantLocation, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("OffNavMesh") });
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Actor = Body;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The first selection cannot tell, so the next update retries it"), EcoAgentUpdate::IsRetryingSelection(Rabbit));
	Legs->ReachAnswers.Empty();
	Body->SetActorLocation(FVector(600.0, 0.0, 0.0));
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The retry measures from where the actor is at that update"),
		Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::Chosen && FMath::IsNearlyEqual(Rabbit.TargetSelections[0].Distance, 400.0));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_CannotTellIsRetriedAtEveryUpdate, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.CannotTellIsRetriedAtEveryUpdate", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_CannotTellIsRetriedAtEveryUpdate::RunTest(const FString& Parameters)
{
	const FVector PlantLocation(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = PlantLocation });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PlantLocation, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("OffNavMesh") });
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	const double Interval = Rabbit.Definitions.GoalSelection.EvaluationSeconds;
	FEcoPlanScratch Scratch;

	// An agent still falling after it spawned stands off its NavMesh.
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	if (!TestEqual(TEXT("One selection per kind"), Rabbit.TargetSelections.Num(), 1))
	{
		return false;
	}

	TestTrue(TEXT("The re-score's selection cannot tell"), Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::CannotTell);
	TestEqual(TEXT("One reach test"), Legs->ReachQueries.Num(), 1);

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("The next update selects again, before the next re-score"), Legs->ReachQueries.Num(), 2);
	TestEqual(TEXT("Without re-scoring, since nothing changed"), Rabbit.NextEvaluationTime, Interval);

	EcoAgentUpdate::Tick(Rabbit, Scratch, Interval, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("A re-score due while it still cannot tell selects once, not twice"), Legs->ReachQueries.Num(), 3);
	TestEqual(TEXT("And the re-score happens on its schedule"), Rabbit.NextEvaluationTime, 2.0 * Interval);

	// The agent lands.
	Legs->ReachAnswers.Empty();
	const double Landing = Interval + 0.1;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Landing, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("Once it can tell, the plant is chosen"), Rabbit.TargetSelections[0].TargetHandle == Plant);
	TestEqual(TEXT("The changed outcome re-scores at once"), Rabbit.NextEvaluationTime, Landing + Interval);
	TestEqual(TEXT("Reusing that selection rather than testing again"), Legs->ReachQueries.Num(), 4);

	EcoAgentUpdate::Tick(Rabbit, Scratch, Landing + 0.1, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("With a target chosen, updates between re-scores test nothing"), Legs->ReachQueries.Num(), 4);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_SubsystemSelectsFromItsTargets, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.SubsystemSelectsFromItsTargets", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_SubsystemSelectsFromItsTargets::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	const FEcoTargetHandle Plant = Simulation->AddTarget({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const FEcoAgentHandle Rabbit = Simulation->AddAgent(MakeCreatureWithKinds({ TAG_TargetTest_Plant }).Definitions, Legs.Get());
	FEcoAgentState* const State = Simulation->FindAgent(Rabbit);
	if (!TestNotNull(TEXT("The creature was added"), State))
	{
		return true;
	}

	State->Location = Legs->Location;
	State->NextEvaluationTime = 0.0;
	TestWorld.World->Tick(LEVELTICK_All, 1.f);
	TestTrue(TEXT("The subsystem's update selects from the subsystem's own targets"), State->TargetSelections.Num() == 1 && State->TargetSelections[0].TargetHandle == Plant);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_OtherOutcomesWaitForTheRescore, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.OtherOutcomesWaitForTheRescore", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_OtherOutcomesWaitForTheRescore::RunTest(const FString& Parameters)
{
	const FVector PlantLocation(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = PlantLocation });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PlantLocation, { .Result = EEcoReach::Unreachable, .FailureReason = TEXT("NoPath") });
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The plant is out of reach"), Rabbit.TargetSelections.Num() == 1 && Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::NoneReachable);

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("Only CannotTell is retried: none reachable waits for the next re-score"), Legs->ReachQueries.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_MissingReasonIsNotRetried, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.MissingReasonIsNotRetried", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_MissingReasonIsNotRetried::RunTest(const FString& Parameters)
{
	const FVector PlantLocation(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = PlantLocation });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	// What a locomotion that returns a default answer gives: CannotTell without a reason.
	Legs->ReachAnswers.Add(PlantLocation, FEcoReachTest());
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	// Handles only this ensure, so any other still fails the test;
	// it fires once per session, so its count is not checked.
	const FEnsureScope MissingReason([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("answered a reach test without a reason")) != nullptr; });
	AddExpectedMessagePlain(TEXT("answered a reach test without a reason"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);

	TestEqual(TEXT("A CannotTell without a reason is not retried, so its warning is not repeated every frame"), Legs->ReachQueries.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_TargetSettingsReachTheCreature, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.TargetSettingsReachTheCreature", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_TargetSettingsReachTheCreature::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	const UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	AActor* const Rabbit = TestWorld.World->SpawnActor<AActor>();
	UEcoAgentComponent* const AgentComponent = NewObject<UEcoAgentComponent>(Rabbit);
	AgentComponent->SenseRange = 500.f;
	AgentComponent->FailedTargetSeconds = 45.f;
	AgentComponent->RegisterComponent();

	const FEcoAgentState* const State = Simulation->FindAgent(AgentComponent->GetAgentHandle());
	TestTrue(TEXT("The component's Sense Range is the creature's"), State && State->Definitions.SenseRange == 500.f);
	TestTrue(TEXT("And its Failed Target Seconds"), State && State->Definitions.FailedTargetSeconds == 45.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_RootKindIsAnyTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.RootKindIsAnyTarget", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_RootKindIsAnyTarget::RunTest(const FString& Parameters)
{
	const FGameplayTag Root = FGameplayTag::RequestGameplayTag(TEXT("Target"), false);
	if (!TestTrue(TEXT("The root Target tag exists, as the parent of the test kinds"), Root.IsValid()))
	{
		return true;
	}

	FEcoTargetList Targets;
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(500.0, 0.0, 0.0) });

	// No warning: an unexpected one fails the test.
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ Root });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The root kind is accepted silently and chooses the nearest target of any kind"), Rabbit.TargetSelections.Num() == 1 && Rabbit.TargetSelections[0].TargetHandle == Pond);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_NegativeSenseRangeIsWarnedAbout, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.NegativeSenseRangeIsWarnedAbout", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_NegativeSenseRangeIsWarnedAbout::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Definitions;
	Definitions.SenseRange = -1.f;
	AddExpectedMessagePlain(TEXT("Sense Range is -1 cm, below 0, so the creature senses nothing"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Definitions);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Fed, "Fact.Test.Target.Fed");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Hidden, "Fact.Test.Target.Hidden");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_PlansWithTheSelectionOfTheSameRescore, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.PlansWithTheSelectionOfTheSameRescore", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_PlansWithTheSelectionOfTheSameRescore::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });

	FEcoTestActionCalls Calls;
	FEcoTestAction EatPlant;
	EatPlant.Calls = &Calls;
	EatPlant.EffectsTrue.AddTag(TAG_TargetTest_Fed);
	EatPlant.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
	FEcoTestAction Forage = EatPlant;
	Forage.TargetKinds.Reset();
	Forage.Cost = 5.f;
	FEcoGoalDefinition Fed;
	Fed.RequiredFacts.AddTag(TAG_TargetTest_Fed);

	FEcoAgentState Rabbit;
	Rabbit.Definitions.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(EatPlant), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Forage) };
	Rabbit.Definitions.Goals = { Fed };
	Rabbit.Planning.Build(Rabbit.Definitions);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("A re-score selects before it plans, so the cheaper action that needs the plant is planned at once"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_SelectedDistancesReachThePlanner, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.SelectedDistancesReachThePlanner", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_SelectedDistancesReachThePlanner::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	FEcoTestAction HideInPlants;
	HideInPlants.Calls = &Calls;
	HideInPlants.EffectsTrue.AddTag(TAG_TargetTest_Hidden);
	HideInPlants.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
	HideInPlants.ExtraCost = [](const FEcoActionCostContext& Context) { return static_cast<float>(Context.TargetDistance * 0.001); };
	FEcoTestAction HideBehindStone = HideInPlants;
	HideBehindStone.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Stone.GetTag());
	FEcoGoalDefinition Hide;
	Hide.RequiredFacts.AddTag(TAG_TargetTest_Hidden);

	const auto PlanWith = [&](const double PlantAt, const double StoneAt)
	{
		FEcoTargetList Targets;
		Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(PlantAt, 0.0, 0.0) });
		Targets.Add({ .Kind = TAG_TargetTest_Stone.GetTag(), .Location = FVector(0.0, StoneAt, 0.0) });
		FEcoAgentState Rabbit;
		Rabbit.Definitions.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(HideInPlants), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(HideBehindStone) };
		Rabbit.Definitions.Goals = { Hide };
		Rabbit.Planning.Build(Rabbit.Definitions);
		const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
		Rabbit.Locomotion = Legs.Get();
		Rabbit.Location = Legs->Location;
		FEcoPlanScratch Scratch;
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
		return Rabbit.RunningPlan.Cursor.GetCurrentAction();
	};

	TestEqual(TEXT("The plants are nearer, so the creature hides in them"), PlanWith(300.0, 500.0), 0);
	TestEqual(TEXT("The stone is nearer, so it hides behind it"), PlanWith(500.0, 300.0), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_ActionsOfASetRankItsTargetsTogether, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.ActionsOfASetRankItsTargetsTogether", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_ActionsOfASetRankItsTargetsTogether::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Grass = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	constexpr double Now = 5.0;

	const auto ChooseWithCloverWorth = [&](const float CloverWorth)
	{
		FEcoTestAction Walk;
		Walk.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
		Walk.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return static_cast<float>(1.0 / Context.Distance); };
		FEcoTestAction Eat;
		Eat.TargetKinds = Walk.TargetKinds;
		Eat.TargetPriority = [CloverWorth](const FEcoTargetPriorityContext& Context) { return Context.Target.Kind == TAG_TargetTest_Clover.GetTag() ? CloverWorth : 1.f; };

		// Works on other kinds, so its strong wish for grass must not count.
		FEcoTestAction Hide;
		Hide.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Stone.GetTag());
		Hide.TargetPriority = [Grass](const FEcoTargetPriorityContext& Context) { return Context.TargetHandle == Grass ? 1000.f : 1.f; };

		FEcoAgentState Rabbit;
		// Ranks nothing itself, so the others decide as if it were not there.
		FEcoTestAction Rest;
		Rest.TargetKinds = Walk.TargetKinds;
		Rabbit.Definitions.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Hide), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Walk), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Rest) };
		GiveGoalWithoutPlan(Rabbit.Definitions);
		Rabbit.Planning.Build(Rabbit.Definitions);
		Rabbit.Locomotion = Legs.Get();
		Rabbit.Location = Legs->Location;
		FEcoPlanScratch Scratch;
		EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, nullptr, &Targets);
		return Rabbit.TargetSelections[1].TargetHandle;
	};

	TestTrue(TEXT("Clover three times as far and worth twice as much loses to the grass"), ChooseWithCloverWorth(2.f) == Grass);
	TestTrue(TEXT("Worth four times as much, it wins"), ChooseWithCloverWorth(4.f) == Clover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_PriorityIsAskedAboutTheTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.PriorityIsAskedAboutTheTarget", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_PriorityIsAskedAboutTheTarget::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(0.0, 300.0, 400.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(FVector(0.0, 300.0, 400.0), { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("OffNavMesh") });

	FEcoAgentState Rabbit;
	int32 Asked = 0;
	double Now = 5.0;
	FEcoTestAction Eat;
	Eat.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
	Eat.TargetPriority = [this, &Rabbit, &Asked, &Now, Clover, Simulation](const FEcoTargetPriorityContext& Context)
	{
		++Asked;
		TestTrue(TEXT("The action sees the creature choosing"), &Context.State == &Rabbit);
		TestTrue(TEXT("The target's handle"), Context.TargetHandle == Clover);
		TestEqual(TEXT("The target itself"), Context.Target.Kind, TAG_TargetTest_Clover.GetTag());
		TestEqual(TEXT("Its distance, height included"), Context.Distance, 500.0);
		TestTrue(TEXT("The subsystem"), Context.Simulation == Simulation);
		TestEqual(TEXT("And the time"), Context.Now, Now);
		return 1.f;
	};
	Rabbit.Definitions.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat) };
	GiveGoalWithoutPlan(Rabbit.Definitions);
	Rabbit.Planning.Build(Rabbit.Definitions);
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, Simulation, &Targets);
	TestEqual(TEXT("It is asked once for the only target"), Asked, 1);

	Now = 5.1;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, Simulation, &Targets);
	TestEqual(TEXT("And again, about the same, when the selection is retried between re-scores"), Asked, 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_AnActionNoPlanCanUseRanksNothing, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.AnActionNoPlanCanUseRanksNothing", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_AnActionNoPlanCanUseRanksNothing::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Grass = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	FEcoTestAction Eat;
	Eat.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
	FEcoTestAction Free = Eat;
	Free.Label = TEXT("Free");
	Free.Cost = 0.f;
	Free.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return Context.Target.Kind == TAG_TargetTest_Clover.GetTag() ? 10.f : 1.f; };
	FEcoAgentState Rabbit;
	Rabbit.Definitions.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Free) };
	AddExpectedMessagePlain(TEXT("action Free costs 0.00, so the planner never uses it"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("action Free costs 0 (its own cost), so this search never uses it"), ELogVerbosity::Warning);
	const FEnsureScope Guard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("so this search never uses it")) != nullptr; });
	GiveGoalWithoutPlan(Rabbit.Definitions);
	Rabbit.Planning.Build(Rabbit.Definitions);
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("Its wish for clover does not count, so the nearest plant is chosen"), Rabbit.TargetSelections[0].TargetHandle == Grass);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_PriorityBelowZeroCountsAsZero, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.PriorityBelowZeroCountsAsZero", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_PriorityBelowZeroCountsAsZero::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	// Two answers below 0 would multiply into the highest priority.
	FEcoTestAction Eat;
	Eat.Label = TEXT("Eat");
	Eat.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
	Eat.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return Context.Target.Kind == TAG_TargetTest_Clover.GetTag() ? 1.f : -2.f; };
	FEcoAgentState Rabbit;
	Rabbit.Definitions.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat) };
	GiveGoalWithoutPlan(Rabbit.Definitions);
	Rabbit.Planning.Build(Rabbit.Definitions);
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	AddExpectedMessagePlain(TEXT("action Eat gave a target a priority of -2, which counts as 0; a priority cannot be below 0"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	const FEnsureScope Guard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("a priority cannot be below 0")) != nullptr; });
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The target ranked below 0 comes last"), Rabbit.TargetSelections[0].TargetHandle == Clover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSelectionTest_SaysWhetherTheCreatureIsThere, EcoSimTests::FTestBase, "EcoSim.Targets.Selection.SaysWhetherTheCreatureIsThere", EcoSimTests::TestFlags)

bool FEcoTargetSelectionTest_SaysWhetherTheCreatureIsThere::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const FGameplayTagContainer Kinds(TAG_TargetTest_Plant.GetTag());
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	TestFalse(TEXT("A creature 3 m from the chosen target is not at it"), Targets.Select(Kinds, *Legs->Location, *Legs, TestRange).bIsAtTarget);
	TestFalse(TEXT("With none in range, it is at none"), Targets.Select(Kinds, *Legs->Location, *Legs, 100.f).bIsAtTarget);
	Legs->Location = FVector(270.0, 0.0, 0.0);
	TestTrue(TEXT("Within its locomotion's arrival, it is at the target"), Targets.Select(Kinds, *Legs->Location, *Legs, TestRange).bIsAtTarget);

	// The locomotion decides, not the distance alone.
	Legs->ArrivalDistance = 10.0;
	TestFalse(TEXT("A locomotion that arrives closer says it is not"), Targets.Select(Kinds, *Legs->Location, *Legs, TestRange).bIsAtTarget);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_KnowsFood, "Fact.Test.Target.KnowsFood");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Rested, "Fact.Test.Target.Rested");

	/** An action that makes Fact true after TicksToFinish ticks, working on a plant if bOnPlant. */
	FEcoTestAction MakeActionFor(FEcoTestActionCalls& Calls, const FGameplayTag Fact, const int32 TicksToFinish, const bool bOnPlant)
	{
		FEcoTestAction Action;
		Action.Calls = &Calls;
		Action.TicksToFinish = TicksToFinish;
		Action.EffectsTrue.AddTag(Fact);
		if (bOnPlant)
		{
			Action.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
		}

		return Action;
	}

	/** Puts the agent and its fake locomotion, which answers whether it is at a place, at Location. */
	void MoveAgent(FEcoAgentState& State, UEcoFakeLocomotion& Legs, const FVector& Location)
	{
		State.Location = Location;
		Legs.Location = Location;
	}

	/** An agent where Legs is, moved by it, with Actions and one goal per fact in GoalFacts, with no need. */
	FEcoAgentState MakePlanningCreature(UEcoFakeLocomotion& Legs, const TArray<FEcoTestAction>& Actions, const TArray<FGameplayTag>& GoalFacts)
	{
		FEcoAgentState Rabbit;
		for (const FEcoTestAction& Action : Actions)
		{
			Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
		}

		for (const FGameplayTag Fact : GoalFacts)
		{
			Rabbit.Definitions.Goals.AddDefaulted_GetRef().RequiredFacts.AddTag(Fact);
		}

		Rabbit.Planning.Build(Rabbit.Definitions);
		Rabbit.Locomotion = &Legs;
		Rabbit.Location = Legs.Location;
		return Rabbit;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_LostTargetReplansInTheSameUpdate, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.LostTargetReplansInTheSameUpdate", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_LostTargetReplansInTheSameUpdate::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Far = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	FEcoTestActionCalls Calls;
	FEcoTargetHandle StartRead;
	FEcoTargetHandle EndRead;
	FEcoTestAction EatPlant = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
	EatPlant.OnStart = [&StartRead](FEcoActionContext& Context) { StartRead = Context.TargetHandle; };
	EatPlant.OnEnd = [&EndRead](FEcoActionContext& Context) { EndRead = Context.TargetHandle; };
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { EatPlant }, { TAG_TargetTest_Fed });
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The creature eats the near plant, and goes on while it exists"), StartRead == Near && Calls.Ticks == 1 && Calls.Ends == 0);

	Targets.Remove(Near);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.3, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("The action is not ticked once its target is gone"), Calls.Ticks, 1);
	TestTrue(TEXT("It ends once, as aborted"), Calls.Ends == 1 && Calls.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("Its End still reads the handle it worked with"), EndRead == Near);
	TestTrue(TEXT("In the same update, before its re-score was due, a new plan holds the far plant"), Rabbit.RunningPlan.TargetHandles.Num() == 1 && Rabbit.RunningPlan.TargetHandles[0] == Far);
	TestEqual(TEXT("The goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 0.3, Rabbit.Definitions.GoalSelection), 1.f);
	TestEqual(TEXT("Nothing counts as failed"), Rabbit.GoalMemory.LastPlanFailure.Goal, static_cast<int32>(INDEX_NONE));
	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("The debugger can say which goal and action lost their target, and when"), Stopped.Goal == 0 && Stopped.LostTargetAction == 0 && Stopped.Time == 0.3);

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.4, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The next update starts eating the far plant"), Calls.Starts == 2 && StartRead == Far);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_LostTargetKeepsTheGoalsInertia, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.LostTargetKeepsTheGoalsInertia", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_LostTargetKeepsTheGoalsInertia::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	FEcoTestActionCalls Calls;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true), MakeActionFor(Calls, TAG_TargetTest_Rested, 10, false) },
		{ TAG_TargetTest_Rested, TAG_TargetTest_Fed });
	// Resting scores a little more, but not more than eating with the current goal's inertia of 1.25.
	Rabbit.Definitions.Goals[0].Weight = 1.1f;
	Rabbit.GoalMemory.CurrentGoal = 1;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	Targets.Remove(Near);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("Losing one plant does not cost the goal its inertia, so the creature goes for another"), Rabbit.RunningPlan.Goal, 1);
	TestTrue(TEXT("The lost target names the eating goal, second in the list, and its action, the first"), Rabbit.GoalMemory.LastStoppedPlan.Goal == 1 && Rabbit.GoalMemory.LastStoppedPlan.LostTargetAction == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_LostTargetWithNoOtherLeavesTheGoalReady, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.LostTargetWithNoOtherLeavesTheGoalReady", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_LostTargetWithNoOtherLeavesTheGoalReady::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Only = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoTestActionCalls Eat;
	FEcoTestActionCalls Rest;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(Eat, TAG_TargetTest_Fed, 10, true), MakeActionFor(Rest, TAG_TargetTest_Rested, 100, false) },
		{ TAG_TargetTest_Fed, TAG_TargetTest_Rested });
	Rabbit.Definitions.Goals[0].Weight = 5.f;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	Targets.Remove(Only);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("With no plant left, the next goal with a plan is followed at once"), Rabbit.RunningPlan.Goal == 1 && Rabbit.GoalMemory.CurrentGoal == 1);

	const FEcoTargetHandle Grown = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(200.0, 0.0, 0.0) });
	EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("Once a plant grows, eating interrupts at the next re-score, as a goal that failed could not"),
		Rabbit.RunningPlan.Goal == 0 && Rabbit.RunningPlan.TargetHandles.Num() == 1 && Rabbit.RunningPlan.TargetHandles[0] == Grown);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_ActionNeverStartsOnALostTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.ActionNeverStartsOnALostTarget", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_ActionNeverStartsOnALostTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoTestActionCalls Sniff;
	FEcoTestActionCalls Eat;
	FEcoTestAction EatPlant = MakeActionFor(Eat, TAG_TargetTest_Fed, 1, true);
	EatPlant.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { EatPlant, MakeActionFor(Sniff, TAG_TargetTest_KnowsFood, 2, false) }, { TAG_TargetTest_Fed });
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	Targets.Remove(Plant);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("An action with no target goes on, though a later one's target is gone"), Sniff.Ticks == 1 && Sniff.Ends == 0);

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.3, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("It succeeds, and its effect is kept"), Sniff.LastEnd == EEcoActionEnd::Succeeded && Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_TargetTest_KnowsFood)));
	TestTrue(TEXT("The next action, whose target is gone, never starts nor ends"), Eat.Starts == 0 && Eat.Ends == 0);
	TestEqual(TEXT("It is the one named as having lost its target"), Rabbit.GoalMemory.LastStoppedPlan.LostTargetAction, 0);
	TestTrue(TEXT("With no plant left, the creature follows no plan"), Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.GoalMemory.CurrentGoal == INDEX_NONE);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_AbortWhileLosingATargetDropsTheGoal, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.AbortWhileLosingATargetDropsTheGoal", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_AbortWhileLosingATargetDropsTheGoal::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoTestActionCalls Calls;
	FEcoTestAction EatPlant = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
	EatPlant.OnEnd = [](FEcoActionContext& Context) { EcoPlanExecution::Abort(Context.State, Context.Now, nullptr); };
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { EatPlant }, { TAG_TargetTest_Fed });
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	const double NextEvaluationTime = Rabbit.NextEvaluationTime;
	Targets.Remove(Near);
	EcoPlanExecution::Tick(Rabbit, 0.2, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("The action ends once, though its End aborts its creature"), Calls.Ends, 1);
	TestTrue(TEXT("The abort drops the plan and the goal, as any abort of the creature"), Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.GoalMemory.CurrentGoal == INDEX_NONE);
	TestEqual(TEXT("And no re-score is asked for"), Rabbit.NextEvaluationTime, NextEvaluationTime);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_LaterStepsTargetWaitsItsTurn, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.LaterStepsTargetWaitsItsTurn", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_LaterStepsTargetWaitsItsTurn::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 100.0, 0.0) });
	const FEcoTargetHandle Plant = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoTestActionCalls Sniff;
	FEcoTestActionCalls Eat;
	FEcoTestAction SniffWater = MakeActionFor(Sniff, TAG_TargetTest_KnowsFood, 10, false);
	SniffWater.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	FEcoTestAction EatPlant = MakeActionFor(Eat, TAG_TargetTest_Fed, 1, true);
	EatPlant.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { SniffWater, EatPlant }, { TAG_TargetTest_Fed });
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	Targets.Remove(Plant);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("An action whose own target exists goes on, though a later action's target is gone"), Sniff.Ticks == 1 && Sniff.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_ActionMayUseUpItsTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.ActionMayUseUpItsTarget", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_ActionMayUseUpItsTarget::RunTest(const FString& Parameters)
{
	const auto RemoveOwnTarget = [](FEcoTargetList& Targets)
	{
		return [&Targets](FEcoActionContext& Context) { Targets.Remove(Context.TargetHandle); };
	};
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoPlanScratch Scratch;

	{
		FEcoTargetList Targets;
		Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
		FEcoTestActionCalls Calls;
		FEcoTestAction EatWhole = MakeActionFor(Calls, TAG_TargetTest_Fed, 1, true);
		EatWhole.OnTick = RemoveOwnTarget(Targets);
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { EatWhole }, { TAG_TargetTest_Fed });
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
		TestTrue(TEXT("An action that uses up its target and succeeds in that call has succeeded"), Calls.Ends == 1 && Calls.LastEnd == EEcoActionEnd::Succeeded);
		TestTrue(TEXT("Its effect holds"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_TargetTest_Fed)));
		TestTrue(TEXT("Nothing was lost and nothing failed"), Rabbit.GoalMemory.LastStoppedPlan.Goal == INDEX_NONE && Rabbit.GoalMemory.LastPlanFailure.Goal == INDEX_NONE);
	}

	{
		FEcoTargetList Targets;
		Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
		const FEcoTargetHandle Next = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
		FEcoTestActionCalls Calls;
		FEcoTestAction EatPart = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
		EatPart.OnStart = RemoveOwnTarget(Targets);
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { EatPart }, { TAG_TargetTest_Fed });
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
		TestTrue(TEXT("One that uses it up and is not done keeps running"), Calls.Starts == 1 && Calls.Ends == 0);

		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
		TestTrue(TEXT("At the next update it is aborted, without another tick"), Calls.Ticks == 0 && Calls.Ends == 1 && Calls.LastEnd == EEcoActionEnd::Aborted);
		TestTrue(TEXT("And the creature goes for the next plant, its goal not held back"), Rabbit.RunningPlan.TargetHandles.Num() == 1 && Rabbit.RunningPlan.TargetHandles[0] == Next
			&& !Rabbit.GoalMemory.IsDiscouraged(0, 0.2, Rabbit.Definitions.GoalSelection));
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_DestroyedActorIsALostTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.DestroyedActorIsALostTarget", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_DestroyedActorIsALostTarget::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	AActor* const Clover = TestWorld.World->SpawnActor<AActor>();
	UEcoTargetComponent* const CloverTarget = NewObject<UEcoTargetComponent>(Clover);
	CloverTarget->Kind = TAG_TargetTest_Plant.GetTag();
	CloverTarget->RegisterComponent();
	const FEcoTargetHandle Other = Simulation->AddTarget({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });

	FEcoTestActionCalls Calls;
	const UEcoSimSubsystem* SimulationAtEnd = nullptr;
	FEcoTestAction EatPlant = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
	EatPlant.OnEnd = [&SimulationAtEnd](FEcoActionContext& Context) { SimulationAtEnd = Context.Simulation; };
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const FEcoAgentHandle Rabbit = Simulation->AddAgent(MakePlanningCreature(*Legs, { EatPlant }, { TAG_TargetTest_Fed }).Definitions, Legs.Get());
	FEcoAgentState* const State = Simulation->FindAgent(Rabbit);
	if (!TestNotNull(TEXT("The creature was added"), State))
	{
		return true;
	}

	State->Location = Legs->Location;
	State->NextEvaluationTime = 0.0;
	TestWorld.World->Tick(LEVELTICK_All, 0.1f);
	TestWorld.World->Tick(LEVELTICK_All, 0.1f);
	TestTrue(TEXT("The creature eats the nearer plant"), Calls.Starts == 1 && State->RunningPlan.TargetHandles.Num() == 1 && State->RunningPlan.TargetHandles[0] == CloverTarget->GetTargetHandle());

	Clover->Destroy();
	TestWorld.World->Tick(LEVELTICK_All, 0.1f);
	TestTrue(TEXT("Once its actor is destroyed, the action ends once, as aborted"), Calls.Ends == 1 && Calls.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("Its End gets the subsystem, to release what it holds"), SimulationAtEnd == Simulation);
	TestTrue(TEXT("The new plan holds the other plant"), State->RunningPlan.TargetHandles.Num() == 1 && State->RunningPlan.TargetHandles[0] == Other);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_Washed, "Fact.Test.Target.Washed");

	/** A walk to the nearest plant that takes one tick. */
	FEcoTestAction MakeGoToFood(FEcoTestActionCalls& Calls, const FEcoTargetList& Targets, UEcoFakeLocomotion& Legs)
	{
		FEcoTestAction GoToFood;
		GoToFood.Calls = &Calls;
		GoToFood.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
		GoToFood.bGoesToTarget = true;
		GoToFood.OnTick = [&Targets, &Legs](FEcoActionContext& Context)
		{
			if (const FEcoTarget* const Plant = Targets.Find(Context.TargetHandle))
			{
				MoveAgent(Context.State, Legs, Plant->Location);
			}
		};
		return GoToFood;
	}

	/** Eats a plant for 10 ticks, where the plant is. */
	FEcoTestAction MakeEatAtFood(FEcoTestActionCalls& Calls)
	{
		FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
		Eat.bWorksFromAfar = false;
		return Eat;
	}

	/** The fact that says the agent is at its target, of an agent with one set of target kinds something is done at. */
	FEcoFactId GetOnlyArrivalFact(const FEcoAgentState& State)
	{
		return State.Planning.ArrivalFacts.Num() == 1 ? State.Planning.ArrivalFacts[0].Fact : INDEX_NONE;
	}

	/** Updates the agent every 0.1 s from frame First up to but not including frame Last. */
	void RunTargetFrames(FEcoAgentState& State, const FEcoTargetList& Targets, const int32 First, const int32 Last)
	{
		FEcoPlanScratch Scratch;
		for (int32 Frame = First; Frame < Last; ++Frame)
		{
			EcoAgentUpdate::Tick(State, Scratch, Frame * 0.1, TargetTestFrame, nullptr, &Targets);
		}
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_ArrivalFactFollowsTheCreature, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.ArrivalFactFollowsTheCreature", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_ArrivalFactFollowsTheCreature::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(500.0, 0.0, 0.0) });
	FEcoTestActionCalls Calls;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestAction Eat = MakeEatAtFood(Calls);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Never);

	// The goal needs to know whether the agent is at the food, but never has a plan, so nothing runs.
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeGoToFood(Calls, Targets, *Legs), Eat }, { TAG_TargetTest_Fed });
	const FEcoFactId AtFood = GetOnlyArrivalFact(Rabbit);
	FEcoPlanScratch Scratch;
	const auto IsAtFoodAfterRescore = [&]
	{
		EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime, TargetTestFrame, nullptr, &Targets);
		return Rabbit.Planning.Facts.Get(AtFood);
	};

	TestFalse(TEXT("Away from the plant, the fact is false"), IsAtFoodAfterRescore());
	MoveAgent(Rabbit, *Legs, FVector(470.0, 0.0, 0.0));
	EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime - 0.1, TargetTestFrame, nullptr, &Targets);
	TestFalse(TEXT("Between re-scores it does not change"), Rabbit.Planning.Facts.Get(AtFood));
	TestTrue(TEXT("Standing at the plant, it is true from the next re-score, with no action run"), IsAtFoodAfterRescore() && Calls.Starts == 0);
	MoveAgent(Rabbit, *Legs, FVector::ZeroVector);
	TestFalse(TEXT("After walking away, it is false again"), IsAtFoodAfterRescore());

	MoveAgent(Rabbit, *Legs, FVector(500.0, 0.0, 0.0));
	TestTrue(TEXT("Back at the plant, it is true"), IsAtFoodAfterRescore());
	Targets.Remove(Clover);
	TestFalse(TEXT("With the plant gone and no other, it is false"), IsAtFoodAfterRescore());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_GoesToItsTargetWithNoFactNamed, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.GoesToItsTargetWithNoFactNamed", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_GoesToItsTargetWithNoFactNamed::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(500.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	const FEcoTestAction GoToFood = MakeGoToFood(Walks, Targets, *Legs);
	FEcoTestAction Eat = MakeEatAtFood(Meals);
	FVector AteAt = FVector::ZeroVector;
	Eat.OnStart = [&AteAt](FEcoActionContext& Context) { AteAt = *Context.State.Location; };

	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, GoToFood }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 10);
	TestTrue(TEXT("Away from the plant, it walks there and then eats"), Walks.Starts == 1 && Meals.Starts == 1);
	TestEqual(TEXT("At the plant"), AteAt, FVector(500.0, 0.0, 0.0));

	FEcoAgentState Settled = MakePlanningCreature(*Legs, { Eat, GoToFood }, { TAG_TargetTest_Fed });
	RunTargetFrames(Settled, Targets, 0, 10);
	TestTrue(TEXT("Already at the plant, it eats without a walk"), Walks.Starts == 1 && Meals.Starts == 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_AMetGoalHoldsNoOtherBack, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.AMetGoalHoldsNoOtherBack", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_AMetGoalHoldsNoOtherBack::RunTest(const FString& Parameters)
{
	const FEcoTargetList Targets;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Rests;
	FEcoTestActionCalls Fallback;
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_KnowsFood, 1, false);
	Eat.bFails = true;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, MakeActionFor(Rests, TAG_TargetTest_Rested, 1000, false), MakeActionFor(Fallback, TAG_TargetTest_Fed, 1000000, false) }, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Rested, TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].Weight = 10.f;
	Rabbit.Definitions.Goals[2].Weight = 0.2f;

	RunTargetFrames(Rabbit, Targets, 0, 15);
	TestTrue(TEXT("The failed goal does not interrupt the rest"), Meals.Starts == 1 && Rests.Starts == 1 && Rests.Ends == 0);

	// Something else meets the rest's goal before the rest ends.
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested), true);
	Rabbit.NextEvaluationTime = 1.5;
	RunTargetFrames(Rabbit, Targets, 15, 17);
	TestTrue(TEXT("Once the rest's goal is met, the rest ends and the failed goal takes its turn"), Rests.Ends == 1 && Meals.Starts == 2);
	TestEqual(TEXT("Before the fallback"), Fallback.Starts, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_AnotherGoalMetChangesNothing, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.AnotherGoalMetChangesNothing", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_AnotherGoalMetChangesNothing::RunTest(const FString& Parameters)
{
	const FEcoTargetList Targets;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Rest;
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_KnowsFood, 1, false);
	Eat.bFails = true;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, MakeActionFor(Rest, TAG_TargetTest_Fed, 1000000, false) }, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Fed, TAG_TargetTest_Rested });
	Rabbit.Definitions.Goals[0].Weight = 20.f;
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested), true);

	RunTargetFrames(Rabbit, Targets, 0, 30);
	TestTrue(TEXT("With a third goal met, the running action goes on"), Rest.Starts == 1 && Rest.Ends == 0);
	TestTrue(TEXT("And the failed goal is still held back"), Meals.Starts == 1 && Rabbit.LastEvaluation.Ranked[0].Goal == 0 && Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::HeldBackWhileBusy);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_TargetLostAfterArrivingSendsItToTheNext, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.TargetLostAfterArrivingSendsItToTheNext", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_TargetLostAfterArrivingSendsItToTheNext::RunTest(const FString& Parameters)
{
	const FVector FarPlace(-900.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(500.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FarPlace });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	TOptional<FVector> AteAt;
	FEcoTestAction Eat = MakeEatAtFood(Meals);
	Eat.OnStart = [&AteAt, &Legs](FEcoActionContext&) { AteAt = Legs->Location; };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeGoToFood(Walks, Targets, *Legs), Eat }, { TAG_TargetTest_Fed });

	RunTargetFrames(Rabbit, Targets, 0, 5);
	if (!TestTrue(TEXT("The creature walks to the near plant and starts eating it"), Walks.Starts == 1 && Meals.Starts == 1 && Meals.Ends == 0))
	{
		return true;
	}

	Targets.Remove(Near);
	RunTargetFrames(Rabbit, Targets, 5, 10);
	TestEqual(TEXT("When that plant is gone, it walks again"), Walks.Starts, 2);
	TestEqual(TEXT("And eats again"), Meals.Starts, 2);
	TestEqual(TEXT("At the far plant, not from where the near one stood"), AteAt.Get(FVector::ZeroVector), FarPlace);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_ACreatureAlreadyThereDoesNotWalk, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.ACreatureAlreadyThereDoesNotWalk", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_ACreatureAlreadyThereDoesNotWalk::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(20.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeGoToFood(Walks, Targets, *Legs), MakeEatAtFood(Meals) }, { TAG_TargetTest_Fed });

	RunTargetFrames(Rabbit, Targets, 0, 3);
	TestTrue(TEXT("A creature that starts beside a plant eats it without a walk"), Walks.Starts == 0 && Meals.Starts == 1);
	return true;
}

namespace
{
	/** A plant at Location. */
	FEcoTarget MakePlantAt(const FVector& Location)
	{
		return { .Kind = TAG_TargetTest_Plant.GetTag(), .Location = Location };
	}

	/** A long walk to a plant that accepts a new one, ranks plants by 1 / distance and makes KnowsFood true. */
	FEcoTestAction MakeLongWalk(FEcoTestActionCalls& Calls)
	{
		FEcoTestAction Walk = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1000, true);
		Walk.bAcceptsNewTarget = true;
		Walk.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return static_cast<float>(1.0 / Context.Distance); };
		return Walk;
	}

	/** Runs one update at the time of the agent's next re-score. */
	void RunRescore(FEcoAgentState& State, const FEcoTargetList& Targets)
	{
		FEcoPlanScratch Scratch;
		EcoAgentUpdate::Tick(State, Scratch, State.NextEvaluationTime, TargetTestFrame, nullptr, &Targets);
	}

	/** The target the agent's plan holds for the set of target kinds at Set; a default handle with none. */
	FEcoTargetHandle GetHeldTarget(const FEcoAgentState& State, const int32 Set)
	{
		return State.RunningPlan.TargetHandles.IsValidIndex(Set) ? State.RunningPlan.TargetHandles[Set] : FEcoTargetHandle();
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_OnlyToAClearlyBetterTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.OnlyToAClearlyBetterTarget", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_OnlyToAClearlyBetterTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTargetHandle TickRead;
	FEcoTestAction Walk = MakeLongWalk(Calls);
	Walk.OnTick = [&TickRead](FEcoActionContext& Context) { TickRead = Context.TargetHandle; };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk }, { TAG_TargetTest_KnowsFood });
	Rabbit.Definitions.Goals[0].TargetInertia = 2.f;
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("The creature sets off for the only plant"), Calls.Starts == 1 && GetHeldTarget(Rabbit, 0) == First);

	const FEcoTargetHandle TwiceAsNear = Targets.Add(MakePlantAt(FVector(0.0, 500.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A plant exactly as many times better as the inertia is selected"), Rabbit.TargetSelections[0].TargetHandle == TwiceAsNear);
	TestTrue(TEXT("But the creature keeps going to the first"), GetHeldTarget(Rabbit, 0) == First);
	TestFalse(TEXT("Which is no switch"), Rabbit.LastTargetSwitches[0].OldTargetHandle.IsSet());

	const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(0.0, 400.0, 0.0)));
	const double RescoreTime = Rabbit.NextEvaluationTime;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("It changes to one that beats the inertia"), GetHeldTarget(Rabbit, 0) == Nearer);
	const FEcoTargetSwitch& Switch = Rabbit.LastTargetSwitches[0];
	TestTrue(TEXT("The switch is kept with both targets"), Switch.OldTargetHandle == First && Switch.NewTargetHandle == Nearer);
	TestTrue(TEXT("And both priorities"), FMath::IsNearlyEqual(Switch.OldPriority, 0.001f) && FMath::IsNearlyEqual(Switch.NewPriority, 0.0025f));
	TestTrue(TEXT("And why, with the inertia it beat"), Switch.Reason == EEcoTargetSwitchReason::Better && Switch.Inertia == 2.f);
	TestTrue(TEXT("And when"), RescoreTime > 0.0 && Switch.Time == RescoreTime);
	RunTargetFrames(Rabbit, Targets, 1000, 1001);
	TestTrue(TEXT("The action reads the new target at its next tick"), TickRead == Nearer);
	TestTrue(TEXT("In the same run of the same plan"), Calls.Starts == 1 && Calls.Ends == 0 && Rabbit.RunningPlan.Goal == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_MeasuresTheOldTargetFromWhereTheCreatureIsNow, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.MeasuresTheOldTargetFromWhereTheCreatureIsNow", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_MeasuresTheOldTargetFromWhereTheCreatureIsNow::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// 100 cm from the first plant and 80 cm from the new one, which is far nearer than the first was at the start.
	MoveAgent(Rabbit, *Legs, FVector(900.0, 0.0, 0.0));
	const FEcoTargetHandle Beside = Targets.Add(MakePlantAt(FVector(900.0, 80.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The new plant is a little better, so it is selected"), Rabbit.TargetSelections[0].TargetHandle == Beside);
	TestTrue(TEXT("Almost there, the creature does not turn away for it"), GetHeldTarget(Rabbit, 0) == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_AFailedTargetLosesToAnyOther, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.AFailedTargetLosesToAnyOther", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_AFailedTargetLosesToAnyOther::RunTest(const FString& Parameters)
{
	const FVector FirstPlace(1000.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FirstPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// The failed one is ten times as near, and the one the agent goes to is out of its senses.
	const FEcoTargetHandle Failed = Targets.Add(MakePlantAt(FVector(0.0, 100.0, 0.0)));
	Rabbit.RecordFailedTarget(Failed, 0, EcoMoveFailure::NoPath, 0.1);
	Rabbit.Definitions.SenseRange = 500.f;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The failed target is the only one left to select"), Rabbit.TargetSelections[0].TargetHandle == Failed && Rabbit.TargetSelections[0].bFailedRecently);
	TestTrue(TEXT("It does not draw the agent away, however good"), GetHeldTarget(Rabbit, 0) == First);

	Legs->ReachAnswers.Add(FirstPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Unless the agent can no longer reach its own"), GetHeldTarget(Rabbit, 0) == Failed);
	TestTrue(TEXT("Which is why it switched"), Rabbit.LastTargetSwitches[0].Reason == EEcoTargetSwitchReason::OldOutOfReach);

	const FEcoTargetHandle Other = Targets.Add(MakePlantAt(FVector(0.0, 0.0, 450.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("An agent retrying a failed target leaves it for any other, though not as good"), GetHeldTarget(Rabbit, 0) == Other);
	TestTrue(TEXT("Because the old one failed, with the priorities no reason"), Rabbit.LastTargetSwitches[0].Reason == EEcoTargetSwitchReason::OldFailedRecently && Rabbit.LastTargetSwitches[0].Inertia == 0.f);
	TestTrue(TEXT("In the same walk"), Calls.Starts == 1 && Calls.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_AWalkNotStartedKeepsOffFailedTargets, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.AWalkNotStartedKeepsOffFailedTargets", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_AWalkNotStartedKeepsOffFailedTargets::RunTest(const FString& Parameters)
{
	const FVector FirstPlace(1000.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FirstPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Rests;
	FEcoTestActionCalls Walks;
	FEcoTestAction Walk = MakeLongWalk(Walks);
	Walk.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(Rests, TAG_TargetTest_Rested, 1000, false), Walk }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// The planned target is out of the agent's senses, so only the failed one is left to select.
	const FEcoTargetHandle Failed = Targets.Add(MakePlantAt(FVector(0.0, 400.0, 0.0)));
	Rabbit.RecordFailedTarget(Failed, 0, EcoMoveFailure::NoPath, 0.1);
	Rabbit.Definitions.SenseRange = 500.f;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The failed target is selected"), Rests.Starts == 1 && Walks.Starts == 0 && Rabbit.TargetSelections[0].TargetHandle == Failed);
	TestTrue(TEXT("The walk to come keeps the target it can still reach"), GetHeldTarget(Rabbit, 0) == First);

	Legs->ReachAnswers.Add(FirstPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once that is out of reach, it takes the failed one"), GetHeldTarget(Rabbit, 0) == Failed);
	TestTrue(TEXT("As the walk has not started"), Rabbit.LastTargetSwitches[0].OldTargetHandle == First && Rabbit.LastTargetSwitches[0].Reason == EEcoTargetSwitchReason::NotStarted);
	TestTrue(TEXT("With both priorities there too"), FMath::IsNearlyEqual(Rabbit.LastTargetSwitches[0].OldPriority, 0.001f) && FMath::IsNearlyEqual(Rabbit.LastTargetSwitches[0].NewPriority, 0.0025f));

	const FEcoTargetHandle AlsoFailed = Targets.Add(MakePlantAt(FVector(0.0, 390.0, 0.0)));
	Rabbit.RecordFailedTarget(AlsoFailed, 0, EcoMoveFailure::NoPath, 0.1);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Between two failed ones it follows the selection freely"), GetHeldTarget(Rabbit, 0) == AlsoFailed);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_IsSelectedLast, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.IsSelectedLast", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_IsSelectedLast::RunTest(const FString& Parameters)
{
	const FVector FarPlace(900.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Nearest = Targets.Add(MakePlantAt(FVector(50.0, 0.0, 0.0)));
	const FEcoTargetHandle Far = Targets.Add(MakePlantAt(FarPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const FGameplayTagContainer Kinds(TAG_TargetTest_Plant.GetTag());
	const auto ByNearness = [](const FEcoTargetHandle&, const FEcoTarget&, const double Distance) { return static_cast<float>(1.0 / Distance); };
	const TArray<FEcoFailedTarget> Failed{ { .TargetHandle = Near }, { .TargetHandle = Nearest } };

	const FEcoTargetSelection Another = Targets.Select(Kinds, FVector::ZeroVector, *Legs, TestRange, ByNearness, Failed);
	TestTrue(TEXT("A target that did not fail comes first, whatever its priority"), Another.TargetHandle == Far && !Another.bFailedRecently);

	Legs->ReachAnswers.Add(FarPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	const FEcoTargetSelection Retried = Targets.Select(Kinds, FVector::ZeroVector, *Legs, TestRange, ByNearness, Failed);
	TestTrue(TEXT("With no other in reach, the best failed one is chosen"), Retried.TargetHandle == Nearest && Retried.bFailedRecently);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AnotherIsTriedNext, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AnotherIsTriedNext", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AnotherIsTriedNext::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	const FEcoTargetHandle Third = Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	TArray<FEcoTargetHandle> Tried;
	FEcoTestAction Blocked = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, true);
	Blocked.bFails = true;
	Blocked.bBlamesTarget = true;
	Blocked.OnStart = [&Tried](FEcoActionContext& Context) { Tried.Add(Context.TargetHandle); };

	// The failing action is second in the agent's list and first in the plan, so the two indices differ.
	FEcoTestActionCalls UnusedCalls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(UnusedCalls, TAG_TargetTest_Fed, 1, false), Blocked }, { TAG_TargetTest_KnowsFood });

	RunTargetFrames(Rabbit, Targets, 0, 10);
	TestEqual(TEXT("With all tried, the goal waits before it tries one again"), Tried.Num(), 3);

	for (int32 Frame = 10; Frame < 100 && Tried.Num() < 4; ++Frame)
	{
		RunTargetFrames(Rabbit, Targets, Frame, Frame + 1);
	}

	TestTrue(TEXT("Each failure sends the agent to the nearest it has not tried; with all tried, to the nearest again"), Tried == TArray<FEcoTargetHandle>{ First, Second, Third, First });
	TestTrue(TEXT("Each is remembered with the action that failed and its reason"),
		Rabbit.FailedTargets.Num() == 3 && Rabbit.FailedTargets[0].TargetHandle == First && Rabbit.FailedTargets[0].Action == 1 && Rabbit.FailedTargets[0].Reason == Blocked.FailureReason);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_TwoFailedOnesKeepTheInertia, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.TwoFailedOnesKeepTheInertia", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_TwoFailedOnesKeepTheInertia::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	Rabbit.RecordFailedTarget(First, 0, EcoMoveFailure::NoPath, 0.0);
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(0.0, 900.0, 0.0)));
	Rabbit.RecordFailedTarget(Second, 0, EcoMoveFailure::NoPath, 0.1);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Of two failed targets, a little better is not enough to change during a walk"), Rabbit.TargetSelections[0].TargetHandle == Second && GetHeldTarget(Rabbit, 0) == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_ANewTargetInItsSlotDidNotFail, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.ANewTargetInItsSlotDidNotFail", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_ANewTargetInItsSlotDidNotFail::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Failed = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
	Targets.Remove(Failed);
	const FEcoTargetHandle Regrown = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const TArray<FEcoFailedTarget> FailedTargets{ { .TargetHandle = Failed } };

	const FEcoTargetSelection Selection = Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), FVector::ZeroVector, *Legs, TestRange,
		[](const FEcoTargetHandle&, const FEcoTarget&, const double) { return 1.f; }, FailedTargets);
	TestTrue(TEXT("A new target in the failed one's slot is as good as any"), Regrown.Index == Failed.Index && Selection.TargetHandle == Regrown && !Selection.bFailedRecently);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AnAbortIsNoFailure, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AnAbortIsNoFailure", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AnAbortIsNoFailure::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	EcoPlanExecution::Abort(Rabbit, 0.2, nullptr);
	TestTrue(TEXT("The target of an aborted action did not fail"), Calls.LastEnd == EEcoActionEnd::Aborted && Calls.Ends == 1 && Rabbit.FailedTargets.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_IsForgottenAfterFailedTargetSeconds, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.IsForgottenAfterFailedTargetSeconds", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_IsForgottenAfterFailedTargetSeconds::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Far = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	Rabbit.Definitions.FailedTargetSeconds = 10.f;
	const auto SelectedAt = [&](const double Now)
	{
		FEcoPlanScratch Scratch;
		Rabbit.NextEvaluationTime = Now;
		EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, nullptr, &Targets);
		return Rabbit.TargetSelections[0].TargetHandle;
	};

	Rabbit.RecordFailedTarget(Near, 0, EcoMoveFailure::NoPath, 1.0);
	Rabbit.RecordFailedTarget(Near, 0, EcoMoveFailure::NoPath, 2.0);
	TestEqual(TEXT("A later failure on the same target replaces the earlier one"), Rabbit.FailedTargets.Num(), 1);
	TestTrue(TEXT("Until Failed Target Seconds after the latest failure, another is chosen"), SelectedAt(11.9) == Far);
	TestTrue(TEXT("Then the failed one is as good as before"), SelectedAt(12.0) == Near && Rabbit.FailedTargets.IsEmpty());
	return true;
}

namespace
{
	/** An action on a plant that fails at its first tick, blaming the plant, and notes each one it tried. */
	FEcoTestAction MakeBlocked(FEcoTestActionCalls& Calls, TArray<FEcoTargetHandle>& Tried)
	{
		FEcoTestAction Blocked = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, true);
		Blocked.bFails = true;
		Blocked.bBlamesTarget = true;
		Blocked.OnStart = [&Tried](FEcoActionContext& Context) { Tried.Add(Context.TargetHandle); };
		return Blocked;
	}

	/** An agent whose heavy first goal needs one of Ways, and whose fallback goal has an action that never ends. */
	FEcoAgentState MakeAgentWithFallback(UEcoFakeLocomotion& Legs, const TArray<FEcoTestAction>& Ways, FEcoTestActionCalls& Fallback)
	{
		TArray<FEcoTestAction> Actions = Ways;
		Actions.Add(MakeActionFor(Fallback, TAG_TargetTest_Fed, 1000000, false));
		FEcoAgentState Agent = MakePlanningCreature(Legs, Actions, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Fed });
		Agent.Definitions.Goals[0].Weight = 10.f;
		Agent.Definitions.Goals[1].Weight = 0.2f;
		return Agent;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_EveryOtherIsTriedBeforeTheHoldBack, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.EveryOtherIsTriedBeforeTheHoldBack", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_EveryOtherIsTriedBeforeTheHoldBack::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("The agent component remembers a failed target as long as the definitions do"), GetDefault<UEcoAgentComponent>()->FailedTargetSeconds, FEcoAgentDefinitions().FailedTargetSeconds);

	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	const FEcoTargetHandle Third = Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried) }, Fallback);

	// Heavy enough to win over the first goal once that one is held back.
	Rabbit.Definitions.Goals[1].Weight = 2.f;

	RunTargetFrames(Rabbit, Targets, 0, 10);
	TestTrue(TEXT("Each failure sends the agent to a target it has not tried at once, and the fallback starts after the last"), Tried == TArray<FEcoTargetHandle>{ First, Second, Third } && Fallback.Starts == 1);

	RunTargetFrames(Rabbit, Targets, 10, 300);
	TestTrue(TEXT("With all tried, the goal is held back and the fallback runs on"), Tried.Num() == 3 && Fallback.Starts == 1);

	RunTargetFrames(Rabbit, Targets, 300, 330);
	TestTrue(TEXT("Then it tries the best of them again"), Tried.Num() == 4 && Tried[3] == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_OtherFailuresHoldTheGoalBack, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.OtherFailuresHoldTheGoalBack", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_OtherFailuresHoldTheGoalBack::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const auto CountTries = [&Legs](const float FailedTargetSeconds, const bool bBlamesTarget, const int32 TicksToFail)
	{
		FEcoTargetList Targets;
		const FEcoTargetHandle Near = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestActionCalls Fallback;
		TArray<FEcoTargetHandle> Tried;
		FEcoTestAction Blocked = MakeBlocked(Calls, Tried);
		Blocked.bBlamesTarget = bBlamesTarget;
		Blocked.TicksToFinish = TicksToFail;
		FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { Blocked }, Fallback);
		Rabbit.Definitions.FailedTargetSeconds = FailedTargetSeconds;

		// The action runs on a target that failed earlier, so it is remembered whatever this failure blames;
		// the other one comes within reach while it runs.
		Rabbit.RecordFailedTarget(Near, 0, EcoMoveFailure::NoPath, 0.0);
		RunTargetFrames(Rabbit, Targets, 0, 2);
		Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
		RunTargetFrames(Rabbit, Targets, 2, 200);
		return Tried.Num();
	};

	TestEqual(TEXT("A failure not blamed on the target, with another in reach"), CountTries(60.f, false, 1), 1);
	TestEqual(TEXT("A target forgotten at once, which would be chosen again"), CountTries(0.f, true, 1), 1);
	TestEqual(TEXT("Targets forgotten before the next one fails: the second failure holds it back"), CountTries(0.15f, true, 1), 2);
	TestEqual(TEXT("The same when each try takes long"), CountTries(4.f, true, 40), 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_ALocomotionThatCannotTellHoldsNothingBack, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.ALocomotionThatCannotTellHoldsNothingBack", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_ALocomotionThatCannotTellHoldsNothingBack::RunTest(const FString& Parameters)
{
	const FVector FirstPlace(100.0, 0.0, 0.0);
	const FVector SecondPlace(200.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FirstPlace));
	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(SecondPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried) }, Fallback);
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// For a moment, around the failure, the agent is where nothing can be reached from.
	const FEcoReachTest CannotTell{ .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") };
	Legs->ReachAnswers = { { FirstPlace, CannotTell }, { SecondPlace, CannotTell } };
	RunTargetFrames(Rabbit, Targets, 2, 4);
	TestTrue(TEXT("The first target failed and the fallback took over"), Tried == TArray<FEcoTargetHandle>{ First } && Calls.Ends == 1 && Rabbit.RunningPlan.Goal == 1);

	Legs->ReachAnswers.Reset();
	RunTargetFrames(Rabbit, Targets, 4, 6);
	TestTrue(TEXT("The goal still waits before it is tried again"), Tried.Num() == 1 && Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::WaitingToRetry);

	RunTargetFrames(Rabbit, Targets, 6, 15);
	TestTrue(TEXT("Once it can tell again, the other target is tried"), Tried == TArray<FEcoTargetHandle>{ First, Second });
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AnotherWayComesFirst, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AnotherWayComesFirst", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AnotherWayComesFirst::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(1500.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls OtherCalls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	FEcoTestAction OtherWay = MakeActionFor(OtherCalls, TAG_TargetTest_KnowsFood, 1000, false);
	OtherWay.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	OtherWay.Cost = 50.f;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried), OtherWay }, Fallback);

	RunTargetFrames(Rabbit, Targets, 0, 30);
	TestTrue(TEXT("The cheaper way is tried once, then the other, however much it costs"), Tried == TArray<FEcoTargetHandle>{ Plant } && OtherCalls.Starts == 1);
	TestEqual(TEXT("At once, without the fallback between them"), Fallback.Starts, 0);
	TestTrue(TEXT("It runs with its own target"), Rabbit.RunningPlan.Goal == 0 && GetHeldTarget(Rabbit, 1) == Pond);
	TestTrue(TEXT("The goal has been failing since the first try"), Rabbit.GoalMemory.GetSecondsFailing(0, 3.0) > 2.0);

	// A new plan while the plant is still remembered.
	EcoPlanExecution::Abort(Rabbit, 3.0, nullptr);
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("A later plan leaves the failed target out too"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 1);

	EcoPlanExecution::Abort(Rabbit, 3.5, nullptr);
	Targets.Remove(Pond);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With no other way left, the failed target is planned with again"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0 && GetHeldTarget(Rabbit, 0) == Plant);

	FEcoTestActionCalls QuickCalls;
	FEcoTestAction QuickWay = MakeActionFor(QuickCalls, TAG_TargetTest_KnowsFood, 1, false);
	QuickWay.Cost = 50.f;
	FEcoAgentState Fox = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried), QuickWay }, Fallback);
	RunTargetFrames(Fox, Targets, 0, 30);
	TestTrue(TEXT("Once another way has met the goal, it is not failing any more"), QuickCalls.Ends == 1 && Fox.FailedTargets.Num() == 1 && Fox.GoalMemory.GetSecondsFailing(0, 3.0) == 0.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AWayWithoutATargetIsNoOtherWay, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AWayWithoutATargetIsNoOtherWay", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AWayWithoutATargetIsNoOtherWay::RunTest(const FString& Parameters)
{
	// The other way needs water, and there is none.
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls OtherCalls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	FEcoTestAction OtherWay = MakeActionFor(OtherCalls, TAG_TargetTest_KnowsFood, 1000, false);
	OtherWay.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried), OtherWay }, Fallback);

	RunTargetFrames(Rabbit, Targets, 0, 30);
	TestTrue(TEXT("The goal is held back after one try, and the fallback goes on"), Tried == TArray<FEcoTargetHandle>{ Plant } && OtherCalls.Starts == 0 && Rabbit.RunningPlan.Goal == 1 && Fallback.Starts == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AMetGoalStartsAfresh, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AMetGoalStartsAfresh", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AMetGoalStartsAfresh::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls OtherCalls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	FEcoTestAction OtherWay = MakeActionFor(OtherCalls, TAG_TargetTest_KnowsFood, 1000000, false);
	OtherWay.Cost = 50.f;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried), OtherWay }, Fallback);
	RunTargetFrames(Rabbit, Targets, 0, 30);
	TestTrue(TEXT("The goal failed on its target and goes the other way"), OtherCalls.Starts == 1 && Rabbit.GoalMemory.GetSecondsFailing(0, 3.0) > 2.0);

	// Met by something else than its plan, which never finishes.
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_KnowsFood), true);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once it is met, its next failure is the first of a new row"), OtherCalls.Ends == 1 && Rabbit.GoalMemory.GetSecondsFailing(0, 4.0) == 0.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AGoalMetDuringAnotherPlanStartsAfresh, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AGoalMetDuringAnotherPlanStartsAfresh", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AGoalMetDuringAnotherPlanStartsAfresh::RunTest(const FString& Parameters)
{
	for (const bool bHeldBack : { false, true })
	{
		AddInfo(bHeldBack ? TEXT("Held back for its failure") : TEXT("With its hold-back lifted"));
		const FEcoTargetList Targets;
		const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
		FEcoTestActionCalls Fallback;
		FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, {}, Fallback);
		Rabbit.GoalMemory.RecordFailure(0, 0.0);
		if (!bHeldBack)
		{
			Rabbit.GoalMemory.LiftDiscouragement(0);
		}

		RunTargetFrames(Rabbit, Targets, 0, 10);
		TestTrue(TEXT("The goal that failed has no plan, so the fallback runs"), Rabbit.RunningPlan.Goal == 1 && Rabbit.GoalMemory.GetSecondsFailing(0, 1.0) == 1.0);

		Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_KnowsFood), true);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("The fallback goes on once the goal is met"), Rabbit.RunningPlan.Goal == 1 && Fallback.Ends == 0);
		if (bHeldBack)
		{
			TestTrue(TEXT("A goal held back stays so when it is met"), Rabbit.GoalMemory.IsDiscouraged(0, 2.0, Rabbit.Definitions.GoalSelection));
		}
		else
		{
			TestEqual(TEXT("Its next failure is the first of a new row"), Rabbit.GoalMemory.GetSecondsFailing(0, 2.0), 0.0);
		}
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AHoldBackStartsAfresh, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AHoldBackStartsAfresh", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AHoldBackStartsAfresh::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	TArray<double> TriedAt;
	FEcoTestAction Blocked = MakeBlocked(Calls, Tried);
	Blocked.OnStart = [&TriedAt](FEcoActionContext& Context) { TriedAt.Add(Context.Now); };
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { Blocked }, Fallback);
	RunTargetFrames(Rabbit, Targets, 0, 1000);

	// The three tries at the start end in the first hold-back. A later one follows another
	// at once only if the goal has not been failing for Failed Target Seconds since the start.
	int32 TriesInARow = 0;
	for (int32 Index = 1; Index < TriedAt.Num(); ++Index)
	{
		TriesInARow += TriedAt[Index - 1] > 10.0 && TriedAt[Index] - TriedAt[Index - 1] < 1.0 ? 1 : 0;
	}

	TestTrue(TEXT("After a hold-back, the goal goes from one target to the next again"), TriesInARow > 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AUsedUpTargetStartsAfresh, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AUsedUpTargetStartsAfresh", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AUsedUpTargetStartsAfresh::RunTest(const FString& Parameters)
{
	// The nearest plant is blocked. The agent eats the other whole and is still hungry, and a new one grows.
	FEcoTargetList Targets;
	const FEcoTargetHandle BlockedPlant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;

	// It fails at its second tick, which it reaches only on the blocked plant: the others are gone by then.
	FEcoTestAction Eat = MakeBlocked(Calls, Tried);
	Eat.TicksToFinish = 2;
	Eat.OnTick = [&Targets, BlockedPlant](FEcoActionContext& Context)
	{
		if (Context.TargetHandle != BlockedPlant)
		{
			Targets.Remove(Context.TargetHandle);
			Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
		}
	};
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { Eat }, Fallback);
	RunTargetFrames(Rabbit, Targets, 0, 1000);

	const int32 TimesBlocked = Tried.FilterByPredicate([BlockedPlant](const FEcoTargetHandle& Plant) { return Plant == BlockedPlant; }).Num();
	TestEqual(TEXT("The blocked plant fails again once it is forgotten"), TimesBlocked, 2);
	TestEqual(TEXT("That holds nothing back, as the agent ate in between"), Fallback.Starts, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AFactThatStopsAPlanDoesNot, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AFactThatStopsAPlanDoesNot", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AFactThatStopsAPlanDoesNot::RunTest(const FString& Parameters)
{
	// The way that is left takes two actions, and the second needs a fact that turns false during the first.
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Washes;
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Fallback;
	TArray<FEcoTargetHandle> Tried;
	const FEcoTestAction Wash = MakeActionFor(Washes, TAG_TargetTest_Washed, 10, false);
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_KnowsFood, 1000, false);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Washed);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
	Eat.Cost = 50.f;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeBlocked(Calls, Tried), Wash, Eat }, Fallback);
	const FEcoFactId Rested = Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested);
	Rabbit.Planning.Facts.Set(Rested, true);
	RunTargetFrames(Rabbit, Targets, 0, 5);
	TestTrue(TEXT("The goal failed on its target and goes the other way"), Tried.Num() == 1 && Washes.Starts == 1 && Washes.Ends == 0);

	Rabbit.Planning.Facts.Set(Rested, false);
	RunTargetFrames(Rabbit, Targets, 5, 30);
	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("That plan is stopped for the fact, not for a target"), Stopped.UnmetFact.IsSet() && Stopped.LostTargetAction == INDEX_NONE && Meals.Starts == 0);
	TestTrue(TEXT("The goal has been failing since its first failure"), Rabbit.GoalMemory.GetSecondsFailing(0, 3.0) > 2.5);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_AWalkToAFailedOneIsLeft, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.AWalkToAFailedOneIsLeft", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_AWalkToAFailedOneIsLeft::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls ToPlant;
	FEcoTestActionCalls ToPond;
	FEcoTestAction WayToPlant = MakeActionFor(ToPlant, TAG_TargetTest_Fed, 1000, true);
	WayToPlant.bAcceptsNewTarget = true;
	FEcoTestAction WayToPond = MakeActionFor(ToPond, TAG_TargetTest_Fed, 1000, false);
	WayToPond.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	WayToPond.Cost = 50.f;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { WayToPlant, WayToPond }, { TAG_TargetTest_Fed });
	Rabbit.RecordFailedTarget(Plant, 0, EcoMoveFailure::Stuck, 0.0);
	RunTargetFrames(Rabbit, Targets, 0, 2);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With no other way, the walk to the failed target goes on"), ToPlant.Starts == 1 && ToPlant.Ends == 0);

	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(1500.0, 0.0, 0.0) });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Another way is taken as soon as there is one, however much it costs"), ToPlant.Ends == 1 && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && GetHeldTarget(Rabbit, 1) == Pond);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_NoPlanIsNotSearchedAgain, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.NoPlanIsNotSearchedAgain", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_NoPlanIsNotSearchedAgain::RunTest(const FString& Parameters)
{
	// The action needs a fact nothing makes true, so its goal has no plan with the failed target or without it.
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 1, true);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat }, { TAG_TargetTest_Fed });
	Rabbit.RecordFailedTarget(Plant, 0, EcoMoveFailure::Stuck, 0.0);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The first re-score searches"), Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::None && Rabbit.LastEvaluation.Ranked[0].PlanStatus == EEcoPlanSearchStatus::NoPlan);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The next one does not while nothing changed"), Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::NothingChanged);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_OnlyABlamedTargetIsRemembered, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.OnlyABlamedTargetIsRemembered", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_OnlyABlamedTargetIsRemembered::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Meals;
	FEcoAgentState Eater = MakePlanningCreature(*Legs, { MakeActionFor(Meals, TAG_TargetTest_Fed, 1, true) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Eater, Targets, 0, 5);
	TestTrue(TEXT("Not the target of an action that succeeded"), Meals.LastEnd == EEcoActionEnd::Succeeded && Meals.Ends == 1 && Eater.FailedTargets.IsEmpty());

	FEcoTestActionCalls BadMeals;
	FEcoTestAction BrokenEat = MakeActionFor(BadMeals, TAG_TargetTest_Fed, 1, true);
	BrokenEat.bFails = true;
	FEcoAgentState Hungry = MakePlanningCreature(*Legs, { BrokenEat }, { TAG_TargetTest_Fed });
	RunTargetFrames(Hungry, Targets, 0, 5);
	TestTrue(TEXT("Nor the target of an action that failed without blaming it"), BadMeals.LastEnd == EEcoActionEnd::Failed && BadMeals.Ends >= 1 && Hungry.FailedTargets.IsEmpty());

	FEcoTestActionCalls Naps;
	FEcoTestAction Nap = MakeActionFor(Naps, TAG_TargetTest_Fed, 1, false);
	Nap.bFails = true;
	Nap.bBlamesTarget = true;
	FEcoAgentState Sleeper = MakePlanningCreature(*Legs, { Nap }, { TAG_TargetTest_Fed });
	RunTargetFrames(Sleeper, Targets, 0, 5);
	TestTrue(TEXT("Nor anything for a failed action that works on none"), Naps.LastEnd == EEcoActionEnd::Failed && Naps.Ends >= 1 && Sleeper.FailedTargets.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_EveryActionOfTheSetRanksBothTargets, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.EveryActionOfTheSetRanksBothTargets", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_EveryActionOfTheSetRanksBothTargets::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_Fed, 1, true);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	Eat.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return Context.Target.Kind == TAG_TargetTest_Clover.GetTag() ? 2.f : 1.f; };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Walks), Eat }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(0.0, 900.0, 0.0) });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Clover hardly nearer but worth twice as much to eat makes the walk change"), GetHeldTarget(Rabbit, 0) == Clover);

	// Grass more than twice as near: selected, but not better by the inertia than clover worth twice as much.
	const FEcoTargetHandle Grass = Targets.Add(MakePlantAt(FVector(0.0, 0.0, 400.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Grass much nearer is selected"), Rabbit.TargetSelections[0].TargetHandle == Grass);
	TestTrue(TEXT("But the clover's worth counts for the clover the creature goes to"), GetHeldTarget(Rabbit, 0) == Clover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_EachSetKeepsItsLastSwitch, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.EachSetKeepsItsLastSwitch", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_EachSetKeepsItsLastSwitch::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle FarPlant = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const FEcoTargetHandle FarPond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(1500.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Drinks;
	FEcoTestAction WalkToWater = MakeLongWalk(Drinks);
	WalkToWater.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	WalkToWater.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	WalkToWater.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_Fed.GetTag());
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Walks), WalkToWater }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle NearPlant = Targets.Add(MakePlantAt(FVector(0.0, 400.0, 0.0)));
	RunRescore(Rabbit, Targets);
	const FEcoTargetHandle NearPond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, -500.0, 0.0) });
	RunRescore(Rabbit, Targets);
	const TArray<FEcoTargetSwitch>& Switches = Rabbit.LastTargetSwitches;
	if (!TestTrue(TEXT("One per set, with the first walk under way"), Switches.Num() == 2 && Walks.Starts == 1 && Drinks.Starts == 0))
	{
		return true;
	}

	TestEqual(TEXT("Only the change of the walk under way makes the next one harder"), Rabbit.RunningPlan.TargetChanges, 1);
	TestTrue(TEXT("The walk to come changed its pond"), Switches[1].OldTargetHandle == FarPond && Switches[1].NewTargetHandle == NearPond && Switches[1].Reason == EEcoTargetSwitchReason::NotStarted);
	TestTrue(TEXT("Which leaves the switch of the walk under way"), Switches[0].OldTargetHandle == FarPlant && Switches[0].NewTargetHandle == NearPlant && Switches[0].Reason == EEcoTargetSwitchReason::Better);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_TheInertiaIsThePlansGoals, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.TheInertiaIsThePlansGoals", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_TheInertiaIsThePlansGoals::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const auto Changes = [&](const float OtherGoalsInertia, const float PlansGoalsInertia)
	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;

		// Nothing makes the first goal's fact true, so the plan serves the second.
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_Rested, TAG_TargetTest_KnowsFood });
		Rabbit.Definitions.Goals[0].TargetInertia = OtherGoalsInertia;
		Rabbit.Definitions.Goals[1].TargetInertia = PlansGoalsInertia;
		RunTargetFrames(Rabbit, Targets, 0, 2);
		const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(0.0, 800.0, 0.0)));
		RunRescore(Rabbit, Targets);
		return GetHeldTarget(Rabbit, 0) == Nearer;
	};

	TestTrue(TEXT("With an inertia of 1, any better target will do"), Changes(100.f, 1.f));
	TestFalse(TEXT("With a high one, the creature keeps its target, whatever the other goal's"), Changes(1.f, 100.f));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_AnActionThatDoesNotAcceptKeepsItsTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.AnActionThatDoesNotAcceptKeepsItsTarget", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_AnActionThatDoesNotAcceptKeepsItsTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Eat = MakeLongWalk(Calls);
	Eat.bAcceptsNewTarget = false;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Add(MakePlantAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A creature eating a plant does not change to another"), GetHeldTarget(Rabbit, 0) == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_ATargetTheCreatureWentToStays, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.ATargetTheCreatureWentToStays", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_ATargetTheCreatureWentToStays::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoTestAction Walk = MakeLongWalk(Walks);
	Walk.TicksToFinish = 1;

	// Accepts too, but only the first action on the plant decides.
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_Fed, 1000, true);
	Eat.bAcceptsNewTarget = true;
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 4);
	TestTrue(TEXT("The walk is over and the creature eats"), Walks.Ends == 1 && Meals.Starts == 1 && Meals.Ends == 0);
	Targets.Add(MakePlantAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once the walk is over, the plan keeps the plant it led to"), GetHeldTarget(Rabbit, 0) == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_AWalkNotStartedFollowsTheSelection, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.AWalkNotStartedFollowsTheSelection", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_AWalkNotStartedFollowsTheSelection::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 500.0, 0.0) });
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Drinks;
	FEcoTestActionCalls Walks;
	FEcoTestAction Drink = MakeActionFor(Drinks, TAG_TargetTest_Rested, 1000, false);
	Drink.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	FEcoTestAction Walk = MakeLongWalk(Walks);
	Walk.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Drink, Walk }, { TAG_TargetTest_KnowsFood });
	Rabbit.Definitions.Goals[0].TargetInertia = 100.f;
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("The creature drinks before its walk"), Drinks.Starts == 1 && Walks.Starts == 0);

	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 100.0, 0.0) });
	const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(990.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The walk to come takes any better plant, whatever the inertia"), GetHeldTarget(Rabbit, 1) == Nearer);
	TestTrue(TEXT("The drink that runs keeps its pond"), GetHeldTarget(Rabbit, 0) == Pond);

	Targets.Remove(Nearer);
	const FEcoTargetHandle Farther = Targets.Add(MakePlantAt(FVector(995.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A plant that is gone before its walk is replaced, without ending the plan"), GetHeldTarget(Rabbit, 1) == Farther && Drinks.Ends == 0);

	Rabbit.Definitions.SenseRange = 600.f;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With none in range any more, the plan keeps the last one"), GetHeldTarget(Rabbit, 1) == Farther);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_ATargetOutOfRangeStillCounts, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.ATargetOutOfRangeStillCounts", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_ATargetOutOfRangeStillCounts::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// As when the way to it leads around something, past the range.
	Rabbit.Definitions.SenseRange = 900.f;
	const FEcoTargetHandle InRange = Targets.Add(MakePlantAt(FVector(0.0, 800.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Only the plant in range is selected"), Rabbit.TargetSelections[0].TargetHandle == InRange);
	TestTrue(TEXT("Not clearly better, it does not replace the one out of range"), GetHeldTarget(Rabbit, 0) == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_ATargetTheActionRemovedIsReplaced, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.ATargetTheActionRemovedIsReplaced", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_ATargetTheActionRemovedIsReplaced::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Far = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Walk = MakeLongWalk(Calls);
	Walk.OnTick = [&Targets, First](FEcoActionContext&) { Targets.Remove(First); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("The creature goes to the near plant"), Calls.Ticks == 0 && GetHeldTarget(Rabbit, 0) == First);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Removed in the update of a re-score, it is replaced at once"), Calls.Ticks == 1 && GetHeldTarget(Rabbit, 0) == Far);
	TestEqual(TEXT("Without ending the action"), Calls.Ends, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_BothPrioritiesAreAskedTheSameWay, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.BothPrioritiesAreAskedTheSameWay", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_BothPrioritiesAreAskedTheSameWay::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(600.0, 0.0, 800.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit;
	double Now = 0.0;
	int32 AskedAboutFirst = 0;
	FEcoTestAction Walk = MakeLongWalk(Calls);
	Walk.TargetPriority = [this, &Rabbit, &Now, &AskedAboutFirst, First, Simulation](const FEcoTargetPriorityContext& Context)
	{
		TestTrue(TEXT("Every ask gives the creature, the subsystem and the time"), &Context.State == &Rabbit && Context.Simulation == Simulation && Context.Now == Now);
		if (Context.TargetHandle == First)
		{
			++AskedAboutFirst;
			TestEqual(TEXT("And the distance, height included"), Context.Distance, 1000.0);
		}

		return static_cast<float>(1.0 / Context.Distance);
	};
	Rabbit = MakePlanningCreature(*Legs, { Walk }, { TAG_TargetTest_KnowsFood });
	FEcoPlanScratch Scratch;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, Simulation, &Targets);
	Now = 0.1;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, Simulation, &Targets);
	TestEqual(TEXT("The first selection asks once"), AskedAboutFirst, 1);

	Targets.Add(MakePlantAt(FVector(900.0, 0.0, 0.0)));
	Now = Rabbit.NextEvaluationTime;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, Simulation, &Targets);
	TestEqual(TEXT("With another target selected, one more ask compares the one the plan holds"), AskedAboutFirst, 3);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetListTest_MeasuresAsTheSelectionDoes, EcoSimTests::FTestBase, "EcoSim.Targets.List.MeasuresAsTheSelectionDoes", EcoSimTests::TestFlags)

bool FEcoTargetListTest_MeasuresAsTheSelectionDoes::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(600.0, 0.0, 800.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	TestEqual(TEXT("The distance counts height"), Targets.Measure(Plant, *Legs->Location).Get(0.0), 1000.0);
	TestEqual(TEXT("And is the one a selection gives"), Targets.Select(FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()), *Legs->Location, *Legs, 2000.f).Distance, 1000.0);

	Targets.Remove(Plant);
	TestFalse(TEXT("A target that is gone has none"), Targets.Measure(Plant, *Legs->Location).IsSet());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_EachChangeMakesTheNextHarder, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.EachChangeMakesTheNextHarder", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_EachChangeMakesTheNextHarder::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	Rabbit.Definitions.Goals[0].TargetInertia = 1.5f;
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle TwiceAsGood = Targets.Add(MakePlantAt(FVector(0.0, 500.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The first change takes the goal's inertia"), GetHeldTarget(Rabbit, 0) == TwiceAsGood);

	const FEcoTargetHandle TwiceAsGoodAgain = Targets.Add(MakePlantAt(FVector(0.0, 250.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The second takes twice that, so the same gain is not enough"), Rabbit.TargetSelections[0].TargetHandle == TwiceAsGoodAgain && GetHeldTarget(Rabbit, 0) == TwiceAsGood);

	const FEcoTargetHandle FourTimesAsGood = Targets.Add(MakePlantAt(FVector(0.0, 125.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A larger one is"), GetHeldTarget(Rabbit, 0) == FourTimesAsGood);
	TestEqual(TEXT("The switch is kept with the inertia it beat, not the goal's"), Rabbit.LastTargetSwitches[0].Inertia, 3.f);

	// The same walk in a new plan, from a place where the nearest plant is far.
	EcoPlanExecution::Abort(Rabbit, Rabbit.NextEvaluationTime, nullptr);
	MoveAgent(Rabbit, *Legs, FVector(0.0, 2000.0, 0.0));
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	const FEcoTargetHandle Close = Targets.Add(MakePlantAt(FVector(0.0, 1200.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A new walk starts from the goal's inertia again"), Calls.Starts == 2 && GetHeldTarget(Rabbit, 0) == Close);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_WhichChangesCount, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.WhichChangesCount", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_WhichChangesCount::RunTest(const FString& Parameters)
{
	const FVector FirstPlace(500.0, 0.0, 0.0);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const auto CountChanges = [&](const TFunctionRef<void(FEcoAgentState&, const FEcoTargetHandle&)> GiveUpFirst)
	{
		FEcoTargetList Targets;
		const FEcoTargetHandle First = Targets.Add(MakePlantAt(FirstPlace));
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(0.0, 900.0, 0.0)));
		GiveUpFirst(Rabbit, First);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("The walk changes to the second target"), GetHeldTarget(Rabbit, 0) == Second && Calls.Starts == 1);
		return Rabbit.RunningPlan.TargetChanges;
	};

	TestEqual(TEXT("Leaving a target that failed makes the next change harder"),
		CountChanges([](FEcoAgentState& State, const FEcoTargetHandle& First) { State.RecordFailedTarget(First, 0, EcoMoveFailure::Stuck, 0.1); }), 1);
	TestEqual(TEXT("Leaving one out of reach does not"),
		CountChanges([&](FEcoAgentState&, const FEcoTargetHandle&) { Legs->ReachAnswers.Add(FirstPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath }); }), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_TurningBackAndForthEnds, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.TurningBackAndForthEnds", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_TurningBackAndForthEnds::RunTest(const FString& Parameters)
{
	const FVector LeftPlace(-1000.0, 0.0, 0.0);
	const FVector RightPlace(1000.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle Left = Targets.Add(MakePlantAt(LeftPlace));
	Targets.Add(MakePlantAt(RightPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// The way to each plant leads past the other one, which is then more than twice as near.
	int32 Changes = 0;
	int32 LastChange = 0;
	for (int32 Rescore = 1; Rescore <= 20; ++Rescore)
	{
		const FEcoTargetHandle Before = GetHeldTarget(Rabbit, 0);
		MoveAgent(Rabbit, *Legs, (Before == Left ? RightPlace : LeftPlace) * 0.4);
		RunRescore(Rabbit, Targets);
		if (GetHeldTarget(Rabbit, 0) != Before)
		{
			++Changes;
			LastChange = Rescore;
		}
	}

	TestTrue(TEXT("The agent changes its mind, then settles"), Changes == 1 && LastChange == 1);
	TestTrue(TEXT("In the same walk"), Calls.Starts == 1 && Calls.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_ATargetOutOfReachIsGivenUp, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.ATargetOutOfReachIsGivenUp", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_ATargetOutOfReachIsGivenUp::RunTest(const FString& Parameters)
{
	const FVector FirstPlace(1000.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FirstPlace));
	const FEcoTargetHandle Worse = Targets.Add(MakePlantAt(FVector(0.0, 1200.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	const int32 TestsBefore = Legs->ReachQueries.Num();
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("While its own target is selected, it is not tested again"), GetHeldTarget(Rabbit, 0) == First && Legs->ReachQueries.Num() == TestsBefore + 1);

	Legs->ReachAnswers.Add(FirstPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once out of reach, it is left for one that is worse"), GetHeldTarget(Rabbit, 0) == Worse);
	TestTrue(TEXT("In the same walk"), Calls.Starts == 1 && Calls.Ends == 0);

	// Back in reach and a little better than the new one, about which the locomotion now cannot tell.
	Legs->ReachAnswers.Reset();
	Legs->ReachAnswers.Add(FVector(0.0, 1200.0, 0.0), { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("OffNavMesh") });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Not knowing whether it can be reached is no reason to leave it"), Rabbit.TargetSelections[0].TargetHandle == First && GetHeldTarget(Rabbit, 0) == Worse);
	return true;
}

namespace
{
	/** A long walk to a target of Kind that feeds the agent there. Costs 1, plus 1 for each 10 m to the target. */
	FEcoTestAction MakeWayTo(FEcoTestActionCalls& Calls, const FGameplayTag Kind)
	{
		FEcoTestAction Way = MakeActionFor(Calls, TAG_TargetTest_Fed, 1000, false);
		Way.TargetKinds = FGameplayTagContainer(Kind);
		Way.bAcceptsNewTarget = true;
		Way.ExtraCost = [](const FEcoActionCostContext& Context) { return static_cast<float>(0.001 * Context.TargetDistance); };
		return Way;
	}

	/** A pond at Location. */
	FEcoTarget MakePondAt(const FVector& Location)
	{
		return { .Kind = TAG_TargetTest_Water.GetTag(), .Location = Location };
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_LeavesForAClearlyCheaperWay, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.LeavesForAClearlyCheaperWay", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_LeavesForAClearlyCheaperWay::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls ToPlant;
	FEcoTestActionCalls ToPond;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(ToPlant, TAG_TargetTest_Plant), MakeWayTo(ToPond, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// The plant's way costs 2.5, and the default margin is 0.5.
	Targets.Add(MakePondAt(FVector(0.0, 1000.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A way cheaper by exactly the margin is not taken"), ToPlant.Ends == 0 && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0);

	const FEcoTargetHandle NearPond = Targets.Add(MakePondAt(FVector(0.0, 900.0, 0.0)));
	const float HeldUrgency = Rabbit.RunningPlan.HeldUrgency;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("One cheaper by more is"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && GetHeldTarget(Rabbit, 1) == NearPond);
	TestFalse(TEXT("The new plan holds no target of the old one"), GetHeldTarget(Rabbit, 0).IsSet());
	TestTrue(TEXT("The walk it left ended once, as aborted"), ToPlant.Ends == 1 && ToPlant.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("The goal stays, with its urgency"), Rabbit.RunningPlan.Goal == 0 && Rabbit.GoalMemory.CurrentGoal == 0 && Rabbit.RunningPlan.HeldUrgency == HeldUrgency);
	TestTrue(TEXT("Nothing failed, so nothing is discouraged"), Rabbit.GoalMemory.LastPlanFailure.Goal == INDEX_NONE && Rabbit.GoalMemory.GetDiscouragement(0, Rabbit.NextEvaluationTime, Rabbit.Definitions.GoalSelection) == 1.f);
	TestTrue(TEXT("The debugger can say what the new plan cost"), FMath::IsNearlyEqual(Rabbit.RunningPlan.ActionCosts[1], 1.9f));

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The new way starts at the next update"), ToPond.Starts == 1 && ToPlant.Starts == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_RecordsEachComparison, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.RecordsEachComparison", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_RecordsEachComparison::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	const FEcoPlanComparison& Comparison = Rabbit.LastPlanComparison;
	RunTargetFrames(Rabbit, Targets, 0, 1);
	TestTrue(TEXT("A plan just made was not compared"), Comparison.Outcome == EEcoPlanComparisonOutcome::NotStarted && Comparison.Goal == 0);

	RunTargetFrames(Rabbit, Targets, 1, 2);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With one way, it is still the cheapest"), Comparison.Outcome == EEcoPlanComparisonOutcome::StillCheapest);
	TestTrue(TEXT("What is left has its cost"), Comparison.StepsLeft == FEcoPlanActionIndices({ 0 }) && FMath::IsNearlyEqual(Comparison.CostLeft, 2.5f));

	const FEcoTargetHandle FarPond = Targets.Add(MakePondAt(FVector(0.0, 1200.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A way not cheaper by enough is kept too, with its cost and the margin"), Comparison.Outcome == EEcoPlanComparisonOutcome::NotClearlyCheaper
		&& Comparison.OtherSteps == FEcoPlanActionIndices({ 1 }) && FMath::IsNearlyEqual(Comparison.OtherCost, 2.2f) && Comparison.Margin == 0.5f);
	TestEqual(TEXT("No plan has changed yet"), Rabbit.LastCheaperPlan.Goal, static_cast<int32>(INDEX_NONE));

	Targets.Add(MakePondAt(FVector(0.0, 900.0, 0.0)));
	const double ChangeTime = Rabbit.NextEvaluationTime;
	RunRescore(Rabbit, Targets);
	const FEcoPlanComparison& Changed = Rabbit.LastCheaperPlan;
	TestTrue(TEXT("A change says why"), Comparison.Outcome == EEcoPlanComparisonOutcome::ChangedForCheaper && Changed.Outcome == EEcoPlanComparisonOutcome::ChangedForCheaper);
	TestTrue(TEXT("Its record holds both plans"), Changed.StepsLeft == FEcoPlanActionIndices({ 0 }) && Changed.OtherSteps == FEcoPlanActionIndices({ 1 }));
	TestTrue(TEXT("Their costs, the goal and the time"), FMath::IsNearlyEqual(Changed.CostLeft, 2.5f) && FMath::IsNearlyEqual(Changed.OtherCost, 1.9f) && Changed.Goal == 0 && Changed.Time == ChangeTime);

	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The new plan is compared in its turn, with twice the margin"), Comparison.Outcome == EEcoPlanComparisonOutcome::StillCheapest && Comparison.Margin == 1.f);
	TestTrue(TEXT("No target failed, so no way is marked as closed by one"), Rabbit.RunningPlan.FailedTargetActions.IsEmpty());
	TestTrue(TEXT("The last change stays"), Changed.Outcome == EEcoPlanComparisonOutcome::ChangedForCheaper && Changed.Time == ChangeTime);

	// The only pond left fails, and the plant is dearer, but a way to a failed target is left for any other.
	Targets.Remove(FarPond);
	Rabbit.RecordFailedTarget(GetHeldTarget(Rabbit, 1), 1, EcoMoveFailure::Stuck, Rabbit.NextEvaluationTime);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Leaving a failed target is another reason"), Changed.Outcome == EEcoPlanComparisonOutcome::ChangedForFailedTarget && Changed.OtherSteps == FEcoPlanActionIndices({ 0 }));
	TestTrue(TEXT("What was left counts the way to the failed target: 1 and 0.9"), FMath::IsNearlyEqual(Changed.CostLeft, 1.9f));
	TestTrue(TEXT("The new plan keeps which way its target's failure closed"), Rabbit.RunningPlan.FailedTargetActions == TArray<bool>({ false, true }));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_RecordsWhyNothingWasCompared, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.RecordsWhyNothingWasCompared", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_RecordsWhyNothingWasCompared::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestAction Eat = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Eat.bAcceptsNewTarget = false;
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("An action that accepts no new target is finished first"), Rabbit.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::MustFinishAction);
	}

	{
		FEcoTargetList Targets;
		const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant) }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		Rabbit.RecordFailedTarget(Plant, 0, EcoMoveFailure::Stuck, 0.1);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("With its only target failed there is no other way"), Rabbit.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::NoOtherWay
			&& Rabbit.LastPlanComparison.SearchStatus == EEcoPlanSearchStatus::NoPlan && Rabbit.LastPlanComparison.OtherSteps.IsEmpty());
		TestTrue(TEXT("What is left counts the way to it: 1 and 1.5"), FMath::IsNearlyEqual(Rabbit.LastPlanComparison.CostLeft, 2.5f));
	}

	{
		// The walk goes to the pond, and the meal that follows needs the plant.
		FEcoTargetList Targets;
		const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
		Targets.Add(MakePondAt(FVector(0.0, 1500.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestAction Walk = MakeWayTo(Calls, TAG_TargetTest_Water);
		Walk.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_KnowsFood.GetTag());
		FEcoTestAction Eat = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("While both targets exist, both steps are compared"), Rabbit.LastPlanComparison.StepsLeft.Num(), 2);
		Targets.Remove(Plant);
		FEcoPlanScratch Scratch;
		const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("compared a plan whose target no longer exists")) != nullptr; });
		AddExpectedMessagePlain(TEXT("compared a plan whose target no longer exists"), ELogVerbosity::Warning);
		EcoPlanExecution::ChangeToCheaperPlan(Rabbit, Scratch, Rabbit.NextEvaluationTime, nullptr, Targets);
		TestTrue(TEXT("Called on a plan with a later target gone, which an update stops first, it compares nothing"), Rabbit.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::NotStarted && Calls.Ends == 0);
		TestTrue(TEXT("And nothing stays of the comparison before"), Rabbit.LastPlanComparison.StepsLeft.IsEmpty() && Rabbit.LastPlanComparison.CostLeft == 0.f);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_ComparesWithWhatIsLeft, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.ComparesWithWhatIsLeft", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_ComparesWithWhatIsLeft::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		MoveAgent(Rabbit, *Legs, FVector(1000.0, 0.0, 0.0));
		Targets.Add(MakePondAt(FVector(1000.0, 300.0, 0.0)));
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("With 1.5 left of the 2.5 it cost, a way of 1.3 is not enough"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 0);
	}

	Legs->Location = FVector::ZeroVector;
	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestAction Walk = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Walk.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_KnowsFood.GetTag());
		FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		Eat.Cost = 3.f;
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		Targets.Add(MakePondAt(FVector(0.0, 1500.0, 0.0)));
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("The steps to come count: 1.5 and 3 are left, so a way of 2.5 wins"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 2);
	}

	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestAction Sniff = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, false);
		Sniff.Cost = 5.f;
		FEcoTestAction Walk = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Walk.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Sniff, Walk, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 4);
		TestEqual(TEXT("The first step is done"), Rabbit.RunningPlan.Cursor.GetStep(), 1);
		Targets.Add(MakePondAt(FVector(0.0, 200.0, 0.0)));
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("The steps done do not count: 1.5 is left, so a way of 1.2 is not enough"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 1);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_OnlyWhileTheActionAcceptsANewTarget, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.OnlyWhileTheActionAcceptsANewTarget", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_OnlyWhileTheActionAcceptsANewTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Eat = MakeWayTo(Calls, TAG_TargetTest_Plant);
	Eat.bAcceptsNewTarget = false;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	Targets.Add(MakePondAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("An action that does not is finished, however cheap the other way"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0 && Calls.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_PlansWithTheTargetsThePlanHolds, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.PlansWithTheTargetsThePlanHolds", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_PlansWithTheTargetsThePlanHolds::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Held = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction OtherWalk = MakeWayTo(Calls, TAG_TargetTest_Plant);
	OtherWalk.Cost = 1.1f;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), OtherWalk, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(0.0, 200.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Another target of the same kinds, chosen but not better, is not reached by another walk"),
		Rabbit.TargetSelections[0].TargetHandle == Nearer && GetHeldTarget(Rabbit, 0) == Held && Calls.Ends == 0);

	Targets.Add(MakePondAt(FVector(0.0, 700.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("What is left is measured to the target held: 2.5, so a way of 1.7 wins"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_NotForATargetThatFailed, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.NotForATargetThatFailed", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_NotForATargetThatFailed::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle Pond = Targets.Add(MakePondAt(FVector(0.0, 100.0, 0.0)));
	Rabbit.RecordFailedTarget(Pond, 1, EcoMoveFailure::Stuck, 0.1);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A way to a target that failed recently is not taken, though it is chosen"),
		Rabbit.TargetSelections[1].TargetHandle == Pond && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0);

	Rabbit.FailedTargets.Empty();
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("Once forgotten, it is"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_EachChangeMakesTheNextHarder, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.EachChangeMakesTheNextHarder", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_EachChangeMakesTheNextHarder::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction ToPond = MakeWayTo(Calls, TAG_TargetTest_Water);
	ToPond.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return static_cast<float>(1.0 / Context.Distance); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), ToPond }, { TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].TargetInertia = 1.5f;
	RunTargetFrames(Rabbit, Targets, 0, 2);
	const FEcoTargetHandle FirstPond = Targets.Add(MakePondAt(FVector(0.0, 900.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The first change takes the goal's margin"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && Rabbit.RunningPlan.TargetChanges == 1);

	// 1.9 is left to the pond. The new walk starts in this update.
	Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The next takes twice that, so a way 0.6 cheaper is not enough"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && Rabbit.RunningPlan.bActionStarted);

	Targets.Add(MakePondAt(FVector(0.0, -450.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A change of plan makes a change of target harder too: twice as good is not enough"), GetHeldTarget(Rabbit, 1) == FirstPond);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_AFinishedActionStartsTheCountAgain, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.AFinishedActionStartsTheCountAgain", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_AFinishedActionStartsTheCountAgain::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Walk = MakeLongWalk(Calls);
	Walk.TicksToFinish = 3;
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 1000, true);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Add(MakePlantAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("The walk changed its target"), Rabbit.RunningPlan.TargetChanges, 1);

	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The next action starts from none"), Rabbit.RunningPlan.Cursor.GetStep() == 1 && Rabbit.RunningPlan.TargetChanges == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_TheSamePlanGoesOn, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.TheSamePlanGoesOn", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_TheSamePlanGoesOn::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Walk = MakeLongWalk(Calls);
	FEcoTestAction Sniff = MakeActionFor(Calls, TAG_TargetTest_Hidden, 10, false);
	Sniff.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, false);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Hidden);

	// Added from the last to the first, as the search does, these come out lower than from the first to the last.
	Walk.Cost = 1.1f;
	Sniff.Cost = 1.1f;
	Eat.Cost = 1.5f;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Sniff, Eat }, { TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].CheaperPlanMargin = 0.f;
	RunTargetFrames(Rabbit, Targets, 0, 2);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With no margin, a rounding error does not start the same plan again"), Calls.Starts == 1 && Calls.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_AFinishedStepsTargetMayBeGone, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.AFinishedStepsTargetMayBeGone", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_AFinishedStepsTargetMayBeGone::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTargetList Targets;
	const FEcoTargetHandle Pond = Targets.Add(MakePondAt(FVector(100.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	FEcoTestActionCalls Calls;
	FEcoTestAction Drink = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, false);
	Drink.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	FEcoTestAction ToPlant = MakeWayTo(Calls, TAG_TargetTest_Plant);
	ToPlant.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction Dig = MakeActionFor(Calls, TAG_TargetTest_Fed, 1000, false);
	Dig.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Drink, ToPlant, Dig }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 4);
	TestTrue(TEXT("The creature is on its second step"), Rabbit.RunningPlan.Cursor.GetStep() == 1 && Rabbit.RunningPlan.bActionStarted);

	Targets.Remove(Pond);
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested), true);
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("The target of a step already done does not matter, so a cheaper plan is taken"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_AnAbortWhileLeavingDropsThePlan, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.AnAbortWhileLeavingDropsThePlan", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_AnAbortWhileLeavingDropsThePlan::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction ToPlant = MakeWayTo(Calls, TAG_TargetTest_Plant);
	ToPlant.OnEnd = [](FEcoActionContext& Context) { EcoPlanExecution::Abort(Context.State, Context.Now, nullptr); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { ToPlant, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Add(MakePondAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("An action that aborts its creature as it is left leaves it with no plan"),
		Calls.Ends == 1 && Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.RunningPlan.Cursor.GetProgress() != EEcoPlanProgress::Running);
	return true;
}

namespace
{
	/** A way to Kind that ends with the agent at its target, instead of feeding it. */
	FEcoTestAction MakeWalkTo(FEcoTestActionCalls& Calls, const FGameplayTag Kind)
	{
		FEcoTestAction Walk = MakeWayTo(Calls, Kind);
		Walk.EffectsTrue.Reset();
		Walk.bGoesToTarget = true;
		return Walk;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_TheOldActionMayRemoveTheNewTarget, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.TheOldActionMayRemoveTheNewTarget", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_TheOldActionMayRemoveTheNewTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls ToPlant;
	FEcoTestActionCalls ToPond;
	FEcoTargetHandle Pond;
	FEcoTestAction WayToPlant = MakeWayTo(ToPlant, TAG_TargetTest_Plant);
	WayToPlant.OnEnd = [&Targets, &Pond](FEcoActionContext&) { Targets.Remove(Pond); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { WayToPlant, MakeWayTo(ToPond, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	Pond = Targets.Add(MakePondAt(FVector(0.0, 300.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The plan changes to a target that the old action removed as it ended"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && !Targets.Find(Pond));

	FEcoPlanScratch Scratch;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime - 0.1, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("The new action never starts on it"), ToPond.Starts, 0);
	TestTrue(TEXT("The agent goes back to what is left in the same update"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0 && GetHeldTarget(Rabbit, 0) == Plant);
	TestTrue(TEXT("And nothing failed"), Rabbit.GoalMemory.LastPlanFailure.Goal == INDEX_NONE && Rabbit.FailedTargets.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_BeingAtAnotherTargetIsNotArriving, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.BeingAtAnotherTargetIsNotArriving", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_BeingAtAnotherTargetIsNotArriving::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Held = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWalkTo(Walks, TAG_TargetTest_Plant), MakeEatAtFood(Meals) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// As good as the one it goes to, so it is chosen for being nearer, but the plan keeps its own.
	const FEcoTargetHandle Beside = Targets.Add(MakePlantAt(FVector(10.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The creature stands at a plant its plan does not hold"), Rabbit.TargetSelections[0].TargetHandle == Beside && Rabbit.TargetSelections[0].bIsAtTarget);
	TestTrue(TEXT("So it goes on walking to its own, and does not eat that one from here"), GetHeldTarget(Rabbit, 0) == Held && Walks.Ends == 0 && Meals.Starts == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_TheWalkDecidesWhenItArrives, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.TheWalkDecidesWhenItArrives", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_TheWalkDecidesWhenItArrives::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWalkTo(Walks, TAG_TargetTest_Plant), MakeEatAtFood(Meals) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// Near its target in a straight line, as behind a thin wall its path goes round.
	MoveAgent(Rabbit, *Legs, FVector(990.0, 0.0, 0.0));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The arrival fact is true while the walk goes on"), Rabbit.Planning.Facts.Get(GetOnlyArrivalFact(Rabbit)));
	TestEqual(TEXT("The walk is not cut short for a plan without it"), Walks.Ends, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_LaterTargetsAreCheckedWhereTheyAre, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.LaterTargetsAreCheckedWhereTheyAre", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_LaterTargetsAreCheckedWhereTheyAre::RunTest(const FString& Parameters)
{
	// It fetches a plant, washes it at the pond it stands at and eats it; a sniff, once possible, replaces the fetch.
	const auto MakeRabbit = [](UEcoFakeLocomotion& Legs, FEcoTestActionCalls& Calls)
	{
		FEcoTestAction Fetch = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Fetch.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_KnowsFood.GetTag());
		FEcoTestAction Wash = MakeActionFor(Calls, TAG_TargetTest_Washed, 10, false);
		Wash.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
		Wash.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		Wash.bWorksFromAfar = false;
		FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Washed);
		FEcoTestAction Sniff = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 10, false);
		Sniff.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
		return MakePlanningCreature(Legs, { Fetch, Wash, Eat, MakeWalkTo(Calls, TAG_TargetTest_Water), Sniff }, { TAG_TargetTest_Fed });
	};
	const auto AllowSniff = [](FEcoAgentState& Rabbit)
	{
		Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested), true);
	};
	constexpr FEcoActionIndex FetchIndex = 0;
	constexpr FEcoActionIndex SniffIndex = 4;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
		Targets.Add(MakePondAt(FVector(0.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakeRabbit(*Legs, Calls);
		RunTargetFrames(Rabbit, Targets, 0, 2);
		AllowSniff(Rabbit);
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("At the pond its plan holds, the way that washes from here is cheaper by 1"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), SniffIndex);
	}

	{
		Legs->Location = FVector::ZeroVector;
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
		const FEcoTargetHandle Held = Targets.Add(MakePondAt(FVector(0.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakeRabbit(*Legs, Calls);
		RunTargetFrames(Rabbit, Targets, 0, 2);
		MoveAgent(Rabbit, *Legs, FVector(0.0, 500.0, 0.0));
		Targets.Add(MakePondAt(FVector(0.0, 500.0, 0.0)));
		AllowSniff(Rabbit);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("At another pond it is not at its own, so that way needs a walk and is not cheaper"),
			Rabbit.RunningPlan.Cursor.GetCurrentAction() == FetchIndex && GetHeldTarget(Rabbit, 1) == Held);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_ABetterTargetOfTheSameKindsComesFirst, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.ABetterTargetOfTheSameKindsComesFirst", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_ABetterTargetOfTheSameKindsComesFirst::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction ToPlant = MakeWayTo(Calls, TAG_TargetTest_Plant);
	ToPlant.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return static_cast<float>(1.0 / Context.Distance); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { ToPlant, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	Targets.Add(MakePondAt(FVector(0.0, 300.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The pond is cheaper than the old plant, but the walk has turned to a nearer plant"),
		Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0 && GetHeldTarget(Rabbit, 0) == Nearer && Calls.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_ASecondChangeTakesTwiceTheMargin, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.ASecondChangeTakesTwiceTheMargin", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_ASecondChangeTakesTwiceTheMargin::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1900.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Add(MakePondAt(FVector(0.0, 1300.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A way 0.6 cheaper is taken first"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && Rabbit.RunningPlan.TargetChanges == 1);

	Targets.Add(MakePlantAt(FVector(250.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("One 1.05 cheaper is taken next, and counts as the second change"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0 && Rabbit.RunningPlan.TargetChanges == 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_ThePlansGoalDecides, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.ThePlansGoalDecides", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_ThePlansGoalDecides::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Rested, TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].CheaperPlanMargin = 100.f;
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestEqual(TEXT("Nothing makes the first goal's fact true, so the plan is the second's"), Rabbit.RunningPlan.Goal, 1);

	Targets.Add(MakePondAt(FVector(0.0, 500.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The other way to that goal is taken, by that goal's margin"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && Rabbit.RunningPlan.Goal == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_NoPlanIsNotACheaperOne, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.NoPlanIsNotACheaperOne", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_NoPlanIsNotACheaperOne::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("It walks"), Rabbit.RunningPlan.bActionStarted);

	Rabbit.RecordFailedTarget(Plant, 0, EcoMoveFailure::Stuck, 0.1);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("When a search finds nothing, the walk goes on"), Rabbit.RunningPlan.Goal == 0 && Calls.Ends == 0);
	return true;
}

namespace
{
	/** Whether the agent has no plan, still pursues Goal, and neither failed nor holds that goal back. */
	bool HasStoppedWithoutFailing(const FEcoAgentState& State, const int32 Goal)
	{
		return State.RunningPlan.Goal == INDEX_NONE && State.GoalMemory.CurrentGoal == Goal
			&& State.GoalMemory.LastPlanFailure.Goal == INDEX_NONE && !State.GoalMemory.IsDiscouraged(Goal, State.NextEvaluationTime, State.Definitions.GoalSelection);
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_ALaterTargetGoneStopsTheNextAction, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.ALaterTargetGoneStopsTheNextAction", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_ALaterTargetGoneStopsTheNextAction::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	FEcoTestActionCalls Sniffs;
	FEcoTestActionCalls Hides;
	FEcoTestActionCalls Meals;
	FEcoTestAction Hide = MakeActionFor(Hides, TAG_TargetTest_Hidden, 10, false);
	Hide.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_Fed, 10, true);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Hidden);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(Sniffs, TAG_TargetTest_KnowsFood, 2, false), Hide, Eat }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Remove(Plant);
	RunTargetFrames(Rabbit, Targets, 2, 3);
	TestTrue(TEXT("The action under way goes on"), Sniffs.Ticks == 1 && Sniffs.Ends == 0);

	EcoPlanExecution::Tick(Rabbit, 0.3, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("It finishes, but the next one, now pointless, never starts"), Sniffs.LastEnd == EEcoActionEnd::Succeeded && Hides.Starts == 0 && Hides.Ends == 0);
	TestTrue(TEXT("That is no failure"), HasStoppedWithoutFailing(Rabbit, 0));
	TestEqual(TEXT("And asks for a re-score now"), Rabbit.NextEvaluationTime, 0.3);
	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("The debugger can say the plan was on the second action, and the third lost its target"),
		Stopped.Goal == 0 && Stopped.Action == 1 && Stopped.LostTargetAction == 2 && !Stopped.UnmetFact.IsSet() && Stopped.Time == 0.3);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_ALaterTargetGoneEndsTheWalk, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.ALaterTargetGoneEndsTheWalk", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_ALaterTargetGoneEndsTheWalk::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePondAt(FVector(500.0, 0.0, 0.0)));
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(600.0, 0.0, 0.0)));
	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(900.0, 0.0, 0.0)));
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Digs;
	FEcoTestAction ToPond = MakeWayTo(Walks, TAG_TargetTest_Water);
	ToPond.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_KnowsFood.GetTag());
	FEcoTestAction ToPlant = MakeWayTo(Meals, TAG_TargetTest_Plant);
	ToPlant.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction Dig = MakeActionFor(Digs, TAG_TargetTest_Fed, 10, false);
	Dig.Cost = 100.f;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { ToPond, ToPlant, Dig }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	const int32 PlantSet = Rabbit.Planning.ActionTargetKinds[1];

	Targets.Remove(First);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("While there is another plant, the plan takes it and the walk goes on"), Walks.Ends == 0 && GetHeldTarget(Rabbit, PlantSet) == Second);

	Targets.Remove(Second);
	EcoPlanExecution::Tick(Rabbit, Rabbit.NextEvaluationTime - 0.1, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("With none left, the walk goes on until the next re-score"), Walks.Ends == 0 && Rabbit.RunningPlan.Goal == 0);

	// Comparing the plan before it is stopped logs a warning, which fails this test.
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("There it ends once, as aborted"), Walks.Ends == 1 && Walks.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("That is no failure"), HasStoppedWithoutFailing(Rabbit, 0));
	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("The debugger can say the plan was on the walk, and the second action lost its target"), Stopped.Action == 0 && Stopped.LostTargetAction == 1);
	TestEqual(TEXT("A re-score is asked for now"), Rabbit.NextEvaluationTime, Stopped.Time);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The next update plans the way that is left"), Rabbit.RunningPlan.Goal == 0 && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_AFactALaterActionNeedsStopsThePlan, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.AFactALaterActionNeedsStopsThePlan", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_AFactALaterActionNeedsStopsThePlan::RunTest(const FString& Parameters)
{
	for (const bool bAcceptsNewTarget : { true, false })
	{
		AddInfo(bAcceptsNewTarget ? TEXT("While it walks to a target it may change") : TEXT("While it works on a target it keeps"));
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
		FEcoTestActionCalls Walks;
		FEcoTestActionCalls Meals;
		FEcoTestAction Walk = MakeActionFor(Walks, TAG_TargetTest_KnowsFood, 12, true);
		Walk.bAcceptsNewTarget = bAcceptsNewTarget;
		Walk.PreconditionsTrue.AddTag(TAG_TargetTest_Washed);
		FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_Fed, 1000, false);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
		const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat }, { TAG_TargetTest_Fed });
		const FEcoFactId Rested = Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested);
		const FEcoFactId Washed = Rabbit.Planning.Registry.Find(TAG_TargetTest_Washed);
		Rabbit.Planning.Facts.Set(Rested, true);
		Rabbit.Planning.Facts.Set(Washed, true);
		RunTargetFrames(Rabbit, Targets, 0, 2);

		Rabbit.Planning.Facts.Set(Washed, false);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("A fact the action under way needed to start no longer matters"), Walks.Starts == 1 && Walks.Ends == 0);

		Rabbit.Planning.Facts.Set(Rested, false);
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("One a later action needs ends only an action that may change its target"), Walks.Ends, bAcceptsNewTarget ? 1 : 0);

		// The one that keeps its target finishes; its last tick does not reach the re-score.
		for (int32 Tick = 0; Tick < Walk.TicksToFinish && Walks.Ends == 0; ++Tick)
		{
			EcoPlanExecution::Tick(Rabbit, Rabbit.NextEvaluationTime - 0.1, TargetTestFrame, nullptr, &Targets);
		}

		TestTrue(TEXT("Either way it has ended, and the later action never starts"), Walks.Ends == 1 && Meals.Starts == 0);
		TestTrue(TEXT("That is no failure"), HasStoppedWithoutFailing(Rabbit, 0));
		const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
		TestEqual(TEXT("The debugger can say which action the plan was on"), Stopped.Action, bAcceptsNewTarget ? 0 : 1);
		TestTrue(TEXT("And which fact which action needed, and how"), Stopped.LostTargetAction == INDEX_NONE && Stopped.UnmetFact.IsSet()
			&& Stopped.UnmetFact->Action == 1 && Stopped.UnmetFact->Fact == Rested && Stopped.UnmetFact->bNeededValue);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_AGoalsFactTurningFalseDoesNot, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.AGoalsFactTurningFalseDoesNot", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_AGoalsFactTurningFalseDoesNot::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePondAt(FVector(500.0, 0.0, 0.0)));
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Walks;
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_Fed, 1, false);
	Eat.EffectsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction ToPond = MakeWayTo(Walks, TAG_TargetTest_Water);
	ToPond.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_Washed.GetTag());
	ToPond.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, ToPond }, { TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].RequiredFacts.AddTag(TAG_TargetTest_Washed);
	Rabbit.Planning.Build(Rabbit.Definitions);
	RunTargetFrames(Rabbit, Targets, 0, 4);
	TestTrue(TEXT("Fed, the agent is on its way to the pond"), Meals.Ends == 1 && Walks.Starts == 1);

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Fed), false);
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Hungry again, it does not turn back for the other half of its goal"), Walks.Ends == 0 && Meals.Starts == 1 && Rabbit.GoalMemory.LastStoppedPlan.Goal == INDEX_NONE);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_ArrivalFactsAreNotAskedForAgain, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.ArrivalFactsAreNotAskedForAgain", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_ArrivalFactsAreNotAskedForAgain::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Pond = Targets.Add(MakePondAt(FVector::ZeroVector));
	FEcoTestActionCalls Sniffs;
	FEcoTestActionCalls Drinks;
	FEcoTestActionCalls Walks;
	FEcoTestAction Drink = MakeActionFor(Drinks, TAG_TargetTest_Fed, 1000, false);
	Drink.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	Drink.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	Drink.bWorksFromAfar = false;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(Sniffs, TAG_TargetTest_KnowsFood, 3, false), Drink, MakeWalkTo(Walks, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	const FEcoFactId AtPond = GetOnlyArrivalFact(Rabbit);
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("At the pond already, the agent plans no walk"), Sniffs.Starts == 1 && Rabbit.RunningPlan.Cursor.GetActions().Num() == 2);

	Targets.SetLocation(Pond, FVector(900.0, 0.0, 0.0));
	RunRescore(Rabbit, Targets);
	TestFalse(TEXT("The pond is moved, and the agent knows it is no longer there"), Rabbit.Planning.Facts.Get(AtPond));
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("It counts as arrived for the rest of the plan, so it drinks where it stands"), Drinks.Starts == 1 && Walks.Starts == 0);

	MoveAgent(Rabbit, *Legs, FVector(0.0, 900.0, 0.0));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Pushed away while it drinks, it goes on"), Drinks.Ends == 0 && Rabbit.RunningPlan.Goal == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_WhatTheOldActionChangedIsSeen, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.WhatTheOldActionChangedIsSeen", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_WhatTheOldActionChangedIsSeen::RunTest(const FString& Parameters)
{
	// Leaving the first plan's walk undoes a fact the new plan was made with.
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Rests;
	FEcoTestAction Walk = MakeLongWalk(Walks);
	FEcoTestAction Rest = MakeActionFor(Rests, TAG_TargetTest_Rested, 1000, false);
	Rest.PreconditionsTrue.AddTag(TAG_TargetTest_Hidden);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoFactId Hidden = INDEX_NONE;
	Walk.OnEnd = [&Hidden](FEcoActionContext& Context) { Context.State.Planning.Facts.Set(Hidden, false); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Rest }, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Rested });
	Hidden = Rabbit.Planning.Registry.Find(TAG_TargetTest_Hidden);
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Rabbit.Planning.Facts.Set(Hidden, true);
	Rabbit.Definitions.Goals[1].Weight = 100.f;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The better goal's plan replaces the walk"), Walks.Ends == 1 && Rabbit.RunningPlan.Goal == 1);

	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("Its first action does not start on a fact that is gone"), Rests.Starts, 0);
	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("The debugger can say why"), Stopped.Goal == 1 && Stopped.Action == 1 && Stopped.UnmetFact.IsSet() && Stopped.UnmetFact->Fact == Hidden);
	TestEqual(TEXT("In the same update the agent goes back to the goal it can reach"), Rabbit.RunningPlan.Goal, 0);
	return true;
}

namespace
{
	/** An action that makes Fact true, works on a target of Kind and never ends. */
	FEcoTestAction MakeUseOf(FEcoTestActionCalls& Calls, const FGameplayTag Kind, const FGameplayTag Fact)
	{
		FEcoTestAction Use = MakeActionFor(Calls, Fact, 1000000, false);
		Use.TargetKinds = FGameplayTagContainer(Kind);
		return Use;
	}

	/** How the agent's last selection ended for the set at Set. */
	EEcoTargetSelectionOutcome GetOutcome(const FEcoAgentState& State, const int32 Set)
	{
		return State.TargetSelections[Set].Outcome;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_OnlyForTheGoalsItGetsTo, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.OnlyForTheGoalsItGetsTo", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_OnlyForTheGoalsItGetsTo::RunTest(const FString& Parameters)
{
	const FVector PlantPlace(300.0, 0.0, 0.0);
	const FVector PondPlace(0.0, 300.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(PlantPlace));
	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = PondPlace });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Drinks;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeUseOf(Meals, TAG_TargetTest_Plant, TAG_TargetTest_Fed), MakeUseOf(Drinks, TAG_TargetTest_Water, TAG_TargetTest_Washed) },
		{ TAG_TargetTest_Fed, TAG_TargetTest_Washed });
	Rabbit.Definitions.Goals[0].Weight = 2.f;
	const FEcoFactId Fed = Rabbit.Planning.Registry.Find(TAG_TargetTest_Fed);
	const FEcoFactId Washed = Rabbit.Planning.Registry.Find(TAG_TargetTest_Washed);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The best goal has a plan, so only its targets are looked for"), Rabbit.RunningPlan.Goal == 0 && Legs->ReachQueries == TArray<FVector>{ PlantPlace });
	TestTrue(TEXT("Nothing is known about the other's"), GetOutcome(Rabbit, 1) == EEcoTargetSelectionOutcome::NotLookedFor);

	Legs->ReachQueries.Reset();
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A plan that goes on looks for its goal's targets again"), Meals.Starts == 1 && Legs->ReachQueries == TArray<FVector>{ PlantPlace });

	Rabbit.Planning.Facts.Set(Fed, true);
	Legs->ReachQueries.Reset();
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once that goal is met, only the next one's are looked for"), Rabbit.RunningPlan.Goal == 1 && Legs->ReachQueries == TArray<FVector>{ PondPlace });
	TestTrue(TEXT("The plant found before is forgotten"), GetOutcome(Rabbit, 0) == EEcoTargetSelectionOutcome::NotLookedFor && !Rabbit.TargetSelections[0].TargetHandle.IsSet());

	Rabbit.Planning.Facts.Set(Washed, true);
	Legs->ReachQueries.Reset();
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With every goal met, nothing is looked for"), Rabbit.RunningPlan.Goal == INDEX_NONE && Legs->ReachQueries.IsEmpty());

	Rabbit.Planning.Facts.Set(Fed, false);
	Rabbit.Planning.Facts.Set(Washed, false);
	Legs->ReachAnswers.Add(PlantPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("When the best goal has no target, the next one's are looked for too"), Rabbit.RunningPlan.Goal == 1 && Legs->ReachQueries == TArray<FVector>{ PlantPlace, PondPlace });
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_AGoalThatMustWaitLooksForNothing, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.AGoalThatMustWaitLooksForNothing", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_AGoalThatMustWaitLooksForNothing::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Fallback;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeUseOf(Meals, TAG_TargetTest_Plant, TAG_TargetTest_KnowsFood) }, Fallback);
	Rabbit.GoalMemory.RecordFailure(0, 0.0);

	RunTargetFrames(Rabbit, Targets, 0, 1);
	TestTrue(TEXT("The goal that just failed waits, so the fallback runs"), Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::WaitingToRetry && Rabbit.RunningPlan.Goal == 1);
	TestTrue(TEXT("Nothing is looked for on its behalf"), Legs->ReachQueries.IsEmpty() && GetOutcome(Rabbit, 0) == EEcoTargetSelectionOutcome::NotLookedFor);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Nor while it is held back by the plan that runs"), Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::HeldBackWhileBusy && Legs->ReachQueries.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_GoalsThatShareASetAskOnce, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.GoalsThatShareASetAskOnce", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_GoalsThatShareASetAskOnce::RunTest(const FString& Parameters)
{
	// Both goals can use the walk; neither has a plan, as what each needs besides it is never true.
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	int32 WalkCosts = 0;
	int32 LastCosts = 0;
	FEcoTestAction Walk = MakeActionFor(Calls, TAG_TargetTest_Hidden, 1, true);
	Walk.ExtraCost = [&WalkCosts](const FEcoActionCostContext&) { ++WalkCosts; return 1.f; };
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 1, false);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Hidden);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Never);
	FEcoTestAction Wash = MakeActionFor(Calls, TAG_TargetTest_Washed, 1, false);
	Wash.PreconditionsTrue = Eat.PreconditionsTrue;
	FEcoTestAction Rest = MakeActionFor(Calls, TAG_TargetTest_Rested, 1000000, false);
	FEcoTestAction Last = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, false);
	Last.ExtraCost = [&LastCosts](const FEcoActionCostContext&) { ++LastCosts; return 1.f; };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat, Wash, Rest, Last }, { TAG_TargetTest_Fed, TAG_TargetTest_Washed, TAG_TargetTest_Rested, TAG_TargetTest_KnowsFood });
	Rabbit.Definitions.Goals[0].Weight = 4.f;
	Rabbit.Definitions.Goals[1].Weight = 3.f;
	Rabbit.Definitions.Goals[2].Weight = 2.f;

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The first two goals have no plan, the third has one"), Rabbit.RunningPlan.Goal == 2);
	TestEqual(TEXT("Their shared kinds are looked for once"), Legs->ReachQueries.Num(), 1);
	TestEqual(TEXT("And the action they share is asked its cost once"), WalkCosts, 1);
	TestEqual(TEXT("An action only a goal further down can use is not asked"), LastCosts, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_TheArrivalFactOfKindsNotLookedForIsFalse, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.TheArrivalFactOfKindsNotLookedForIsFalse", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_TheArrivalFactOfKindsNotLookedForIsFalse::RunTest(const FString& Parameters)
{
	// The only goal is already met, so nothing is looked for, though the agent is at the plant.
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector::ZeroVector));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeGoToFood(Calls, Targets, *Legs), MakeEatAtFood(Calls) }, { TAG_TargetTest_Fed });
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Fed), true);
	const FEcoFactId AtFood = GetOnlyArrivalFact(Rabbit);
	Rabbit.Planning.Facts.Set(AtFood, true);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The plant is not looked for"), Legs->ReachQueries.IsEmpty());
	TestFalse(TEXT("So the agent does not count as being there"), Rabbit.Planning.Facts.Get(AtFood));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_ARetryLooksOnlyForWhatWasLookedFor, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.ARetryLooksOnlyForWhatWasLookedFor", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_ARetryLooksOnlyForWhatWasLookedFor::RunTest(const FString& Parameters)
{
	const FVector PlantPlace(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(PlantPlace));
	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 300.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PlantPlace, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") });
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeUseOf(Calls, TAG_TargetTest_Plant, TAG_TargetTest_Fed), MakeActionFor(Calls, TAG_TargetTest_Rested, 1000000, false), MakeUseOf(Calls, TAG_TargetTest_Water, TAG_TargetTest_Washed) },
		{ TAG_TargetTest_Fed, TAG_TargetTest_Rested, TAG_TargetTest_Washed });
	Rabbit.Definitions.Goals[0].Weight = 3.f;
	Rabbit.Definitions.Goals[1].Weight = 2.f;

	RunTargetFrames(Rabbit, Targets, 0, 3);
	TestTrue(TEXT("It cannot tell about the plant, so the next goal runs and the plant is tried at each update"), Rabbit.RunningPlan.Goal == 1 && Legs->ReachQueries == TArray<FVector>{ PlantPlace, PlantPlace, PlantPlace });
	TestTrue(TEXT("The water, which no goal got to, is not looked for"), GetOutcome(Rabbit, 1) == EEcoTargetSelectionOutcome::NotLookedFor);

	Legs->ReachAnswers.Reset();
	RunTargetFrames(Rabbit, Targets, 3, 4);
	TestTrue(TEXT("Once it can tell, the better goal takes over at once"), Rabbit.RunningPlan.Goal == 0 && Legs->ReachQueries.Num() == 4);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_ARetryNoticesAnySetThatChanged, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.ARetryNoticesAnySetThatChanged", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_ARetryNoticesAnySetThatChanged::RunTest(const FString& Parameters)
{
	// The best goal can use a plant or water; there is no water, so the set looked for last never changes.
	const FVector PlantPlace(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(PlantPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PlantPlace, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") });
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeUseOf(Calls, TAG_TargetTest_Plant, TAG_TargetTest_KnowsFood), MakeUseOf(Calls, TAG_TargetTest_Water, TAG_TargetTest_KnowsFood) }, Fallback);

	RunTargetFrames(Rabbit, Targets, 0, 3);
	TestTrue(TEXT("Both sets are looked for, and only the plant's cannot be told about"), GetOutcome(Rabbit, 0) == EEcoTargetSelectionOutcome::CannotTell
		&& GetOutcome(Rabbit, 1) != EEcoTargetSelectionOutcome::CannotTell && GetOutcome(Rabbit, 1) != EEcoTargetSelectionOutcome::NotLookedFor);
	TestEqual(TEXT("So the fallback runs"), Rabbit.RunningPlan.Goal, 1);

	Legs->ReachAnswers.Reset();
	RunTargetFrames(Rabbit, Targets, 3, 4);
	TestEqual(TEXT("Once it can tell about the plant, the better goal takes over at once"), Rabbit.RunningPlan.Goal, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_ARetryUpdatesTheArrivalFacts, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.ARetryUpdatesTheArrivalFacts", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_ARetryUpdatesTheArrivalFacts::RunTest(const FString& Parameters)
{
	// The best goal's water cannot be told about, so the agent looks again at each update while it goes to eat.
	const FVector PlantPlace(300.0, 0.0, 0.0);
	const FVector PondPlace(0.0, 300.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(PlantPlace));
	Targets.Add(MakePondAt(PondPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PondPlace, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") });
	FEcoTestActionCalls Drinks;
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeUseOf(Drinks, TAG_TargetTest_Water, TAG_TargetTest_Washed), MakeWalkTo(Walks, TAG_TargetTest_Plant), MakeEatAtFood(Meals) }, { TAG_TargetTest_Washed, TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].Weight = 10.f;
	const FEcoFactId AtFood = GetOnlyArrivalFact(Rabbit);

	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("It walks to the plant, and is not there yet"), Walks.Starts == 1 && !Rabbit.Planning.Facts.Get(AtFood));

	// No outcome changes, so no re-score comes before its time.
	MoveAgent(Rabbit, *Legs, PlantPlace);
	const double NextEvaluationTime = Rabbit.NextEvaluationTime;
	RunTargetFrames(Rabbit, Targets, 2, 3);
	TestTrue(TEXT("At the plant, the retry says so without a re-score"), Rabbit.Planning.Facts.Get(AtFood) && Rabbit.NextEvaluationTime == NextEvaluationTime);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_ARetryForgetsOldFailures, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.ARetryForgetsOldFailures", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_ARetryForgetsOldFailures::RunTest(const FString& Parameters)
{
	const FVector NearPlace(100.0, 0.0, 0.0);
	const FVector FarPlace(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add(MakePlantAt(NearPlace));
	Targets.Add(MakePlantAt(FarPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const FEcoReachTest CannotTell{ .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") };
	Legs->ReachAnswers.Add(NearPlace, CannotTell);
	Legs->ReachAnswers.Add(FarPlace, CannotTell);
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeUseOf(Calls, TAG_TargetTest_Plant, TAG_TargetTest_KnowsFood) }, Fallback);
	Rabbit.Definitions.FailedTargetSeconds = 0.25f;
	Rabbit.RecordFailedTarget(Near, 0, EcoMoveFailure::NoPath, 0.0);

	RunTargetFrames(Rabbit, Targets, 0, 3);
	TestTrue(TEXT("While it cannot tell, the failure is still remembered and the fallback runs"), Rabbit.HasFailedRecently(Near) && Rabbit.RunningPlan.Goal == 1);

	// The failure grows too old in the same update, between two re-scores.
	Legs->ReachAnswers.Reset();
	RunTargetFrames(Rabbit, Targets, 3, 4);
	TestTrue(TEXT("The nearest plant is as good as before, so the agent goes for it"), Rabbit.RunningPlan.Goal == 0 && GetHeldTarget(Rabbit, 0) == Near);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetFailedTest_OnlyTheGoalsOwnKindsAreLookedFor, EcoSimTests::FTestBase, "EcoSim.Targets.Failed.OnlyTheGoalsOwnKindsAreLookedFor", EcoSimTests::TestFlags)

bool FEcoTargetFailedTest_OnlyTheGoalsOwnKindsAreLookedFor::RunTest(const FString& Parameters)
{
	const FVector PondPlace(0.0, 300.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = PondPlace });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	TArray<FEcoTargetHandle> Tried;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeBlocked(Calls, Tried), MakeUseOf(Calls, TAG_TargetTest_Water, TAG_TargetTest_Washed) }, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Washed });
	Rabbit.Definitions.Goals[0].Weight = 10.f;

	// Planned, started, and failed at its first tick.
	RunTargetFrames(Rabbit, Targets, 0, 3);
	TestTrue(TEXT("The first plant failed, and the goal goes for the second in the same update"), Tried == TArray<FEcoTargetHandle>{ First } && Rabbit.RunningPlan.Goal == 0 && GetHeldTarget(Rabbit, 0) == Second);
	TestTrue(TEXT("The water, which that goal cannot use, is not looked for"), GetOutcome(Rabbit, 1) == EEcoTargetSelectionOutcome::NotLookedFor && !Legs->ReachQueries.Contains(PondPlace));
	return true;
}

#endif
