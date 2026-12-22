// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "AbilitySystemComponent.h"
#include "Curves/CurveFloat.h"
#include "EcoAgentStore.h"
#include "EcoFakeLocomotion.h"
#include "EcoGoalSelection.h"
#include "EcoNeedDefinition.h"
#include "EcoSimTests.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentStoreTest_Thirst, "Need.Test.AgentStore.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentStoreTest_Hunger, "Need.Test.AgentStore.Hunger");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentStoreTest_Fatigue, "Need.Test.AgentStore.Fatigue");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_AddCreatesNeeds, EcoSimTests::FTestBase, "EcoSim.Agents.Store.AddCreatesNeeds", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_AddCreatesNeeds::RunTest(const FString& Parameters)
{
	TArray<FEcoNeedDefinition> Needs;
	Needs.AddDefaulted(2);
	Needs[0].Tag = TAG_AgentStoreTest_Thirst.GetTag();
	Needs[0].StartingValue = 0.25f;
	Needs[0].SecondsToDesperate = 60.f;
	Needs[1].Tag = TAG_AgentStoreTest_Hunger.GetTag();
	Needs[1].StartingValue = 0.5f;

	FEcoAgentStore Store;
	const FEcoAgentHandle Rabbit = Store.Add({ .Needs = Needs }, 10.0);

	TestEqual(TEXT("The store holds one creature"), Store.Num(), 1);
	const FEcoAgentState* const State = Store.Find(Rabbit);
	if (!TestNotNull(TEXT("The new handle finds the creature"), State))
	{
		return true;
	}

	const FEcoNeedState* const Thirst = State->FindNeed(TAG_AgentStoreTest_Thirst.GetTag());
	const FEcoNeedState* const Hunger = State->FindNeed(TAG_AgentStoreTest_Hunger.GetTag());
	if (TestNotNull(TEXT("The creature has its thirst"), Thirst))
	{
		TestNearlyEqual(TEXT("Thirst starts at its starting value"), Thirst->GetValue(10.0), 0.25f);
		TestNearlyEqual(TEXT("Thirst grows at its definition's rate: 30 of its 60 seconds add 0.5"), Thirst->GetValue(10.0 + 30.0), 0.75f);
	}

	if (TestNotNull(TEXT("The creature has its hunger"), Hunger))
	{
		TestNearlyEqual(TEXT("Hunger starts at its own starting value"), Hunger->GetValue(10.0), 0.5f);
	}

	TestNull(TEXT("A need the species does not define is not found"), State->FindNeed(TAG_AgentStoreTest_Fatigue.GetTag()));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_CreatureKnowsItsHandle, EcoSimTests::FTestBase, "EcoSim.Agents.Store.CreatureKnowsItsHandle", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_CreatureKnowsItsHandle::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	const FEcoAgentHandle Dead = Store.Add({}, 0.0);
	Store.Remove(Dead);
	const FEcoAgentHandle Reborn = Store.Add({}, 0.0);
	FEcoAgentHandle Newborn;
	Store.ForEach([&](FEcoAgentState&) { Newborn = Store.Add({}, 0.0); });

	TestTrue(TEXT("A creature's state holds the handle Add returned"), Store.Find(Reborn)->Handle == Reborn);
	TestFalse(TEXT("Which, in a reused slot, is the new creature's, not the dead one's"), Store.Find(Reborn)->Handle == Dead);
	TestTrue(TEXT("A creature added during the loop holds its handle once created"), Store.Find(Newborn) && Store.Find(Newborn)->Handle == Newborn);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_RemovedHandleFindsNothing, EcoSimTests::FTestBase, "EcoSim.Agents.Store.RemovedHandleFindsNothing", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_RemovedHandleFindsNothing::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	const FEcoAgentHandle Fox = Store.Add({}, 0.0);

	TestTrue(TEXT("Removing a live creature succeeds"), Store.Remove(Fox));
	TestNull(TEXT("Its handle no longer finds anything"), Store.Find(Fox));
	TestFalse(TEXT("Removing it twice fails"), Store.Remove(Fox));
	TestEqual(TEXT("The store is empty"), Store.Num(), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_ReusedSlotRejectsOldHandle, EcoSimTests::FTestBase, "EcoSim.Agents.Store.ReusedSlotRejectsOldHandle", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_ReusedSlotRejectsOldHandle::RunTest(const FString& Parameters)
{
	TArray<FEcoNeedDefinition> Needs;
	Needs.AddDefaulted(1);
	Needs[0].Tag = TAG_AgentStoreTest_Fatigue.GetTag();

	FEcoAgentStore Store;
	const FEcoAgentHandle Dead = Store.Add({ .Needs = Needs }, 0.0);
	Store.Remove(Dead);
	const FEcoAgentHandle Born = Store.Add({ .Needs = Needs }, 5.0);

	TestEqual(TEXT("The newborn reuses the dead creature's slot"), Born.Index, Dead.Index);
	TestNull(TEXT("The dead creature's handle does not find the newborn"), Store.Find(Dead));
	const FEcoAgentState* const Newborn = Store.Find(Born);
	if (TestNotNull(TEXT("The newborn's handle finds it"), Newborn))
	{
		TestEqual(TEXT("The newborn has only its own needs, none left over from the dead creature"), Newborn->Needs.Num(), 1);
	}

	TestFalse(TEXT("Removing with the dead creature's handle leaves the newborn alone"), Store.Remove(Dead));
	TestEqual(TEXT("The newborn is still there"), Store.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_InvalidHandlesFindNothing, EcoSimTests::FTestBase, "EcoSim.Agents.Store.InvalidHandlesFindNothing", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_InvalidHandlesFindNothing::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	const FEcoAgentHandle Rabbit = Store.Add({}, 0.0);

	FEcoAgentHandle OutOfRange = Rabbit;
	OutOfRange.Index = 7;
	FEcoAgentHandle Zeroed;
	Zeroed.Index = 0;
	Zeroed.Generation = 0;

	TestFalse(TEXT("A default handle is not set"), FEcoAgentHandle().IsSet());
	TestTrue(TEXT("A handle from Add is set"), Rabbit.IsSet());
	TestNull(TEXT("A default handle finds nothing, even with a creature in slot 0"), Store.Find(FEcoAgentHandle()));
	TestNull(TEXT("A handle past the end finds nothing"), Store.Find(OutOfRange));
	TestNull(TEXT("A zero-filled handle finds nothing: slots start at generation 1"), Store.Find(Zeroed));
	return true;
}


IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_ForEachVisitsLiveCreatures, EcoSimTests::FTestBase, "EcoSim.Agents.Store.ForEachVisitsLiveCreatures", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_ForEachVisitsLiveCreatures::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	const FEcoAgentHandle First = Store.Add({}, 0.0);
	const FEcoAgentHandle Second = Store.Add({}, 0.0);
	Store.Add({}, 0.0);
	Store.Remove(Second);

	TArray<FEcoAgentState*> Visited;
	Store.ForEach([&Visited](FEcoAgentState& State) { Visited.Add(&State); });

	TestEqual(TEXT("Only the two live creatures are visited, not the freed slot"), Visited.Num(), 2);
	TestTrue(TEXT("The first creature is among them"), Visited.Contains(Store.Find(First)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_RemovingSelfDuringForEachKeepsState, EcoSimTests::FTestBase, "EcoSim.Agents.Store.RemovingSelfDuringForEachKeepsState", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_RemovingSelfDuringForEachKeepsState::RunTest(const FString& Parameters)
{
	TArray<FEcoNeedDefinition> Needs;
	Needs.AddDefaulted(2);
	Needs[0].Tag = TAG_AgentStoreTest_Thirst.GetTag();
	Needs[1].Tag = TAG_AgentStoreTest_Hunger.GetTag();

	FEcoAgentStore Store;
	const FEcoAgentHandle Rabbit = Store.Add({ .Needs = Needs }, 0.0);
	Store.Add({ .Needs = Needs }, 0.0);

	int32 Visits = 0;
	bool bRabbitFoundAfterRemoval = true;
	int32 CountAfterRemoval = 0;
	int32 NeedsAfterRemoval = 0;
	Store.ForEach([&](FEcoAgentState& State)
	{
		++Visits;
		if (&State == Store.Find(Rabbit))
		{
			// The rabbit is killed by its own action: its actor ends play and removes it from the store.
			Store.Remove(Rabbit);
			bRabbitFoundAfterRemoval = Store.Find(Rabbit) != nullptr;
			CountAfterRemoval = Store.Num();
			NeedsAfterRemoval = State.Needs.Num();
		}
	});

	TestEqual(TEXT("Both creatures are visited"), Visits, 2);
	TestFalse(TEXT("Removed mid-loop, the rabbit's handle finds nothing at once"), bRabbitFoundAfterRemoval);
	TestEqual(TEXT("And it is no longer counted"), CountAfterRemoval, 1);
	TestEqual(TEXT("But its state stays in place until the loop ends, as the action still runs on it"), NeedsAfterRemoval, 2);
	TestNull(TEXT("After the loop, its handle finds nothing"), Store.Find(Rabbit));
	TestEqual(TEXT("After the loop, one creature is left"), Store.Num(), 1);
	const FEcoAgentHandle Newcomer = Store.Add({}, 1.0);
	TestEqual(TEXT("And the rabbit's slot is recycled for the next creature"), Newcomer.Index, Rabbit.Index);
	TestNotNull(TEXT("Which is found, as a live creature"), Store.Find(Newcomer));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_RemovedBeforeItsTurnIsNotVisited, EcoSimTests::FTestBase, "EcoSim.Agents.Store.RemovedBeforeItsTurnIsNotVisited", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_RemovedBeforeItsTurnIsNotVisited::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	const FEcoAgentHandle Fox = Store.Add({}, 0.0);
	const FEcoAgentHandle Rabbit = Store.Add({}, 0.0);

	bool bSecondRemoveFailed = false;
	TArray<const FEcoAgentState*> Visited;
	Store.ForEach([&](FEcoAgentState& State)
	{
		Visited.Add(&State);
		if (&State == Store.Find(Fox))
		{
			Store.Remove(Rabbit);
			bSecondRemoveFailed = !Store.Remove(Rabbit);
		}
	});

	TestEqual(TEXT("The fox eats the rabbit before the rabbit's turn, so the rabbit is not updated again"), Visited.Num(), 1);
	TestNull(TEXT("After the loop, the rabbit is gone"), Store.Find(Rabbit));
	TestTrue(TEXT("Removing it twice in the same loop fails"), bSecondRemoveFailed);
	TestTrue(TEXT("Its slot is freed once, so two new creatures get different slots"), Store.Add({}, 1.0).Index != Store.Add({}, 1.0).Index);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_AddingDuringForEachMovesNothing, EcoSimTests::FTestBase, "EcoSim.Agents.Store.AddingDuringForEachMovesNothing", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_AddingDuringForEachMovesNothing::RunTest(const FString& Parameters)
{
	TArray<FEcoNeedDefinition> Needs;
	Needs.AddDefaulted(1);
	Needs[0].Tag = TAG_AgentStoreTest_Fatigue.GetTag();

	FEcoAgentStore Store;
	const FEcoAgentHandle Mother = Store.Add({ .Needs = Needs }, 0.0);
	const FEcoAgentState* const MotherBefore = Store.Find(Mother);

	int32 Visits = 0;
	bool bMotherStayedPut = true;
	FEcoAgentHandle Newborn;
	bool bNewbornFoundDuringLoop = true;
	Store.ForEach([&](FEcoAgentState& State)
	{
		++Visits;
		// A litter born during the mother's update: far more than the array can hold without growing.
		for (int32 Index = 0; Index < 500; ++Index)
		{
			Newborn = Store.Add({ .Needs = Needs }, 0.0);
		}

		bNewbornFoundDuringLoop = Store.Find(Newborn) != nullptr;
		bMotherStayedPut = &State == MotherBefore && State.Needs.Num() == 1;
	});

	TestTrue(TEXT("Adding creatures never moves existing ones, so the mother's state is still valid"), bMotherStayedPut);
	TestEqual(TEXT("Creatures born during the loop are not updated until the next tick"), Visits, 1);
	TestFalse(TEXT("A creature born during the loop is not findable until the loop ends"), bNewbornFoundDuringLoop);
	TestNotNull(TEXT("After the loop, its handle finds it"), Store.Find(Newborn));

	int32 NextTickVisits = 0;
	Store.ForEach([&NextTickVisits](FEcoAgentState&) { ++NextTickVisits; });
	TestEqual(TEXT("On the next tick, every creature is updated"), NextTickVisits, 501);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_AddStaggersFirstReScore, EcoSimTests::FTestBase, "EcoSim.Agents.Store.AddStaggersFirstReScore", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_AddStaggersFirstReScore::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.GoalSelection.EvaluationSeconds = 2.f;

	FEcoAgentStore Store;
	Store.Add(Rabbit, 0.0);
	const FEcoAgentHandle Second = Store.Add(Rabbit, 10.0);
	FEcoAgentHandle Newborn;
	Store.ForEach([&](FEcoAgentState&)
	{
		if (!Newborn.IsSet())
		{
			Newborn = Store.Add(Rabbit, 20.0);
		}
	});

	const FEcoAgentState* const SecondState = Store.Find(Second);
	const FEcoAgentState* const NewbornState = Store.Find(Newborn);
	if (!TestNotNull(TEXT("The second rabbit exists"), SecondState) || !TestNotNull(TEXT("The newborn exists after the loop"), NewbornState))
	{
		return true;
	}

	TestEqual(TEXT("A creature's first re-score is staggered by its slot, counted from when it was added"), SecondState->NextEvaluationTime, 10.0 + EcoGoals::GetFirstEvaluationDelay(Second.Index, 2.f));
	TestEqual(TEXT("A creature added during the loop is staggered the same way once it is created"), NewbornState->NextEvaluationTime, 20.0 + EcoGoals::GetFirstEvaluationDelay(Newborn.Index, 2.f));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_AddedDuringForEachWaitsEvenInFreeSlot, EcoSimTests::FTestBase, "EcoSim.Agents.Store.AddedDuringForEachWaitsEvenInFreeSlot", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_AddedDuringForEachWaitsEvenInFreeSlot::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	const FEcoAgentHandle First = Store.Add({}, 0.0);
	const FEcoAgentHandle Gone = Store.Add({}, 0.0);
	Store.Add({}, 0.0);
	Store.Remove(Gone);

	int32 Visits = 0;
	Store.ForEach([&](FEcoAgentState& State)
	{
		++Visits;
		if (&State == Store.Find(First))
		{
			// Born while the first creature updates; the free slot after it must not be reused this tick.
			Store.Add({}, 0.0);
		}
	});

	TestEqual(TEXT("Only the two creatures alive when the tick began are updated"), Visits, 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_AddedAndRemovedInOneLoopNeverLives, EcoSimTests::FTestBase, "EcoSim.Agents.Store.AddedAndRemovedInOneLoopNeverLives", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_AddedAndRemovedInOneLoopNeverLives::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	Store.Add({}, 0.0);

	FEcoAgentHandle Egg;
	bool bRemoveSucceeded = false;
	bool bSecondRemoveFailed = false;
	Store.ForEach([&](FEcoAgentState&)
	{
		// An egg is laid and eaten in the same tick.
		Egg = Store.Add({}, 0.0);
		bRemoveSucceeded = Store.Remove(Egg);
		bSecondRemoveFailed = !Store.Remove(Egg);
	});

	TestTrue(TEXT("Removing a creature added in the same loop succeeds"), bRemoveSucceeded);
	TestTrue(TEXT("Removing it twice fails"), bSecondRemoveFailed);
	TestEqual(TEXT("It never joins the store"), Store.Num(), 1);
	TestNull(TEXT("Its handle finds nothing"), Store.Find(Egg));
	const FEcoAgentHandle Next = Store.Add({}, 1.0);
	TestEqual(TEXT("Its slot is free for the next creature"), Next.Index, Egg.Index);
	TestNull(TEXT("The egg's old handle does not find the new occupant"), Store.Find(Egg));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_WrongGenerationCancelsNothing, EcoSimTests::FTestBase, "EcoSim.Agents.Store.WrongGenerationCancelsNothing", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_WrongGenerationCancelsNothing::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	Store.Add({}, 0.0);

	FEcoAgentHandle Egg;
	bool bStrangerRemoved = true;
	Store.ForEach([&](FEcoAgentState&)
	{
		// A handle the store never gave out, with the egg's slot but another generation,
		// as one from another world's store could be.
		Egg = Store.Add({}, 0.0);
		bStrangerRemoved = Store.Remove({ Egg.Index, Egg.Generation + 1 });
	});

	TestFalse(TEXT("A handle whose generation does not match the egg's removes nothing"), bStrangerRemoved);
	TestNotNull(TEXT("So the egg is created when the loop ends"), Store.Find(Egg));
	TestEqual(TEXT("And counted"), Store.Num(), 2);
	return true;
}

namespace
{
	/** Records the objects reported to it, as the garbage collector marks them reachable. */
	class FRecordingReferenceCollector : public FReferenceCollector
	{
	public:
		virtual bool IsIgnoringArchetypeRef() const override
		{
			return false;
		}

		virtual bool IsIgnoringTransient() const override
		{
			return false;
		}

		virtual void HandleObjectReference(UObject*& Object, const UObject* ReferencingObject, const FProperty* ReferencingProperty) override
		{
			Reported.Add(Object);
		}

		/** Every object reported so far. */
		TSet<UObject*> Reported;
	};

	/** A creature kind whose one need reads its urgency from Curve. */
	FEcoAgentDefinitions MakeDefinitionsUsing(UCurveFloat* const Curve)
	{
		FEcoAgentDefinitions Definitions;
		Definitions.Needs.AddDefaulted_GetRef().UrgencyCurve.ExternalCurve = Curve;
		return Definitions;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_ReportsObjectsOfCreaturesChangingDuringLoop, EcoSimTests::FTestBase, "EcoSim.Agents.Store.ReportsObjectsOfCreaturesChangingDuringLoop", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_ReportsObjectsOfCreaturesChangingDuringLoop::RunTest(const FString& Parameters)
{
	UCurveFloat* const DyingCurve = NewObject<UCurveFloat>(GetTransientPackage());
	UCurveFloat* const NewbornCurve = NewObject<UCurveFloat>(GetTransientPackage());
	FEcoAgentStore Store;
	const FEcoAgentHandle Mother = Store.Add(MakeDefinitionsUsing(DyingCurve), 0.0);

	FRecordingReferenceCollector DuringLoop;
	Store.ForEach([&](FEcoAgentState&)
	{
		// The mother dies giving birth, and an action forces a garbage collection before the loop ends.
		Store.Remove(Mother);
		Store.Add(MakeDefinitionsUsing(NewbornCurve), 0.0);
		Store.AddReferencedObjects(DuringLoop);
	});

	FRecordingReferenceCollector AfterLoop;
	Store.AddReferencedObjects(AfterLoop);

	TestTrue(TEXT("During the loop, a removed creature's objects are still reported, as its action may still run"), DuringLoop.Reported.Contains(DyingCurve));
	TestTrue(TEXT("And so are those of a creature added in the loop, not yet created"), DuringLoop.Reported.Contains(NewbornCurve));
	TestTrue(TEXT("After the loop, only the newborn's are"), AfterLoop.Reported.Contains(NewbornCurve) && !AfterLoop.Reported.Contains(DyingCurve));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_CreatureKeepsItsComponents, EcoSimTests::FTestBase, "EcoSim.Agents.Store.CreatureKeepsItsComponents", EcoSimTests::TestFlags)

bool FEcoAgentStoreTest_CreatureKeepsItsComponents::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> RabbitLegs(NewObject<UEcoFakeLocomotion>());
	const TStrongObjectPtr<UEcoFakeLocomotion> FoxLegs(NewObject<UEcoFakeLocomotion>());
	const TStrongObjectPtr<UAbilitySystemComponent> RabbitAbilities(NewObject<UAbilitySystemComponent>());
	const TStrongObjectPtr<UAbilitySystemComponent> FoxAbilities(NewObject<UAbilitySystemComponent>());
	FEcoAgentStore Store;
	const FEcoAgentHandle Rabbit = Store.Add({}, 0.0, RabbitLegs.Get(), RabbitAbilities.Get());
	const FEcoAgentHandle Plant = Store.Add({}, 0.0);
	FEcoAgentHandle Fox;
	Store.HoldChanges([&Store, &Fox, &FoxLegs, &FoxAbilities] { Fox = Store.Add({}, 0.0, FoxLegs.Get(), FoxAbilities.Get()); });

	TestTrue(TEXT("A creature added with a locomotion keeps it"), Store.Find(Rabbit)->Locomotion.Get() == RabbitLegs.Get());
	TestTrue(TEXT("And its Ability System Component"), Store.Find(Rabbit)->Abilities.Get() == RabbitAbilities.Get());
	TestNull(TEXT("One added without has none"), Store.Find(Plant)->Locomotion.Get());
	TestNull(TEXT("Of either"), Store.Find(Plant)->Abilities.Get());
	if (TestNotNull(TEXT("A creature whose add waited exists once the hold ends"), Store.Find(Fox)))
	{
		TestTrue(TEXT("And keeps its locomotion too, as one added during the subsystem's tick must"), Store.Find(Fox)->Locomotion.Get() == FoxLegs.Get());
		TestTrue(TEXT("And its Ability System Component"), Store.Find(Fox)->Abilities.Get() == FoxAbilities.Get());
	}
	return true;
}

#endif
