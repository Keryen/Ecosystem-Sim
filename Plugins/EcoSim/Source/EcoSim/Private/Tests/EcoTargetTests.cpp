// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Components/SceneComponent.h"
#include "EcoFakeLocomotion.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "EcoTargetTestHelpers.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Targets/EcoTargetComponent.h"
#include "Targets/EcoTargetList.h"
#include "Tests/EnsureScope.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_Plant, "Target.Test.Plant");
UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_Clover, "Target.Test.Plant.Clover");
UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_Water, "Target.Test.Water");
UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_Stone, "Target.Test.Stone");
UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_Wanted, "Fact.Test.Target.Wanted");
UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_Never, "Fact.Test.Target.Never");
UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_Fed, "Fact.Test.Target.Fed");
UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_Hidden, "Fact.Test.Target.Hidden");
UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_KnowsFood, "Fact.Test.Target.KnowsFood");
UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_Rested, "Fact.Test.Target.Rested");
UE_DEFINE_GAMEPLAY_TAG(TAG_TargetTest_Washed, "Fact.Test.Target.Washed");

namespace
{
	using EcoSimTests::MakeCreatureAtOrigin;
	using EcoSimTests::TestRange;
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetListTest_RemovedHandleFindsNothing, EcoSimTests::FTestBase, "EcoSim.Targets.List.RemovedHandleFindsNothing", EcoSimTests::TestFlags)

bool FEcoTargetListTest_RemovedHandleFindsNothing::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 300.0, 0.0) });
	const auto TestPondUnchanged = [this, &Targets, Pond](const TCHAR* const When)
	{
		const FEcoTarget* const Found = Targets.Find(Pond);
		if (TestNotNull(FString::Printf(TEXT("%s, the other target is still found"), When), Found))
		{
			TestEqual(TEXT("Where it was"), Found->Location, FVector(0.0, 300.0, 0.0));
		}
	};

	TestTrue(TEXT("Removing a target reports it was there"), Targets.Remove(Clover));
	TestEqual(TEXT("Only the other is left"), Targets.Num(), 1);
	TestNull(TEXT("Its handle finds nothing"), Targets.Find(Clover));
	TestFalse(TEXT("Removing it again reports nothing was removed"), Targets.Remove(Clover));
	TestPondUnchanged(TEXT("After the removal"));

	const FEcoTargetHandle Dandelion = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(-50.0, 0.0, 0.0) });
	TestEqual(TEXT("A new target reuses the freed slot"), Dandelion.Index, Clover.Index);
	TestNull(TEXT("The old handle still finds nothing, not the new target in its slot"), Targets.Find(Clover));
	const FEcoTarget* const Found = Targets.Find(Dandelion);
	if (TestNotNull(TEXT("The new handle finds the new target"), Found))
	{
		TestEqual(TEXT("At the new target's location"), Found->Location, FVector(-50.0, 0.0, 0.0));
	}

	TestPondUnchanged(TEXT("After the add"));
	TestFalse(TEXT("Removing with a default handle removes nothing"), Targets.Remove(FEcoTargetHandle()));
	TestEqual(TEXT("Both targets are still there"), Targets.Num(), 2);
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

#endif
