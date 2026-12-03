// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentStore.h"
#include "EcoNeedDefinition.h"
#include "EcoSimTests.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentStoreTest_Thirst, "Need.Test.AgentStore.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentStoreTest_Hunger, "Need.Test.AgentStore.Hunger");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentStoreTest_Fatigue, "Need.Test.AgentStore.Fatigue");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_AddCreatesNeeds, "EcoSim.Agents.Store.AddCreatesNeeds", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_RemovedHandleFindsNothing, "EcoSim.Agents.Store.RemovedHandleFindsNothing", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_ReusedSlotRejectsOldHandle, "EcoSim.Agents.Store.ReusedSlotRejectsOldHandle", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_InvalidHandlesFindNothing, "EcoSim.Agents.Store.InvalidHandlesFindNothing", EcoSimTests::TestFlags)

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


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentStoreTest_ForEachVisitsLiveCreatures, "EcoSim.Agents.Store.ForEachVisitsLiveCreatures", EcoSimTests::TestFlags)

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

#endif
