// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_Wait.h"
#include "EcoAction.h"
#include "EcoAgentPlanning.h"
#include "EcoAgentState.h"
#include "EcoAgentStore.h"
#include "EcoSimTests.h"
#include "GameplayTagsManager.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_AtWater, "Fact.Test.Planning.AtWater");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Asleep, "Fact.Test.Planning.Asleep");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Hydrated, "Fact.Test.Planning.Hydrated");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Thirsty, "Fact.Test.Planning.Thirsty");

	/** Drink: needs AtWater and not Asleep, makes Hydrated true and Thirsty false. */
	TInstancedStruct<FEcoAction> MakeDrink()
	{
		FEcoAction Drink;
		Drink.Label = TEXT("Drink");
		Drink.PreconditionsTrue.AddTag(TAG_PlanningTest_AtWater);
		Drink.PreconditionsFalse.AddTag(TAG_PlanningTest_Asleep);
		Drink.EffectsTrue.AddTag(TAG_PlanningTest_Hydrated);
		Drink.EffectsFalse.AddTag(TAG_PlanningTest_Thirsty);
		Drink.Cost = 2.f;
		return TInstancedStruct<FEcoAction>::Make(Drink);
	}

	/** A goal that wants Hydrated. */
	FEcoGoalDefinition MakeStayHydrated()
	{
		FEcoGoalDefinition Goal;
		Goal.RequiredFacts.AddTag(TAG_PlanningTest_Hydrated);
		return Goal;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_BuildTurnsTagsIntoFacts, "EcoSim.Agents.Planning.BuildTurnsTagsIntoFacts", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_BuildTurnsTagsIntoFacts::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(MakeDrink());
	Rabbit.Goals.Add(MakeStayHydrated());

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	const FEcoFactRegistry& Registry = Planning.Registry;
	const FEcoFactId AtWater = Registry.Find(TAG_PlanningTest_AtWater);
	const FEcoFactId Asleep = Registry.Find(TAG_PlanningTest_Asleep);
	const FEcoFactId Hydrated = Registry.Find(TAG_PlanningTest_Hydrated);
	const FEcoFactId Thirsty = Registry.Find(TAG_PlanningTest_Thirsty);

	TestEqual(TEXT("Every tag mentioned becomes one fact, even when an action and a goal share it"), Registry.Num(), 4);
	if (!TestEqual(TEXT("One planner action per action"), Planning.Actions.Num(), 1) || !TestEqual(TEXT("One planner goal per goal"), Planning.Goals.Num(), 1))
	{
		return true;
	}
	const FEcoPlanAction& Drink = Planning.Actions[0];
	TestEqual(TEXT("Facts needed true carry over"), Drink.PreconditionsTrue, TArray<FEcoFactId>{ AtWater });
	TestEqual(TEXT("Facts needed false carry over"), Drink.PreconditionsFalse, TArray<FEcoFactId>{ Asleep });
	TestEqual(TEXT("Facts made true carry over"), Drink.EffectsTrue, TArray<FEcoFactId>{ Hydrated });
	TestEqual(TEXT("Facts made false carry over"), Drink.EffectsFalse, TArray<FEcoFactId>{ Thirsty });
	TestEqual(TEXT("The cost carries over"), Drink.Cost, 2.f);
	TestEqual(TEXT("The label names the action in the debugger"), Drink.DebugName, FName(TEXT("Drink")));
	TestEqual(TEXT("The goal wants the same fact the action makes true"), Planning.Goals[0].RequiredTrue, TArray<FEcoFactId>{ Hydrated });
	TestEqual(TEXT("The creature believes nothing yet: every fact starts false"), Planning.Facts.GetBits(), static_cast<uint64>(0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_UnlabelledActionIsNamedByItsType, "EcoSim.Agents.Planning.UnlabelledActionIsNamedByItsType", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_UnlabelledActionIsNamedByItsType::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_Wait>());

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	if (!TestEqual(TEXT("One planner action"), Planning.Actions.Num(), 1))
	{
		return true;
	}
	TestEqual(TEXT("An action with no label is shown by its type"), Planning.Actions[0].DebugName, FName(TEXT("EcoAction_Wait")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_EmptyActionSlotKeepsIndices, "EcoSim.Agents.Planning.EmptyActionSlotKeepsIndices", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_EmptyActionSlotKeepsIndices::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.AddDefaulted();
	Rabbit.Actions.Add(MakeDrink());

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	if (!TestEqual(TEXT("An empty slot still takes its place, so planner indices match the actions"), Planning.Actions.Num(), 2))
	{
		return true;
	}
	TestTrue(TEXT("The empty slot makes nothing true, so the planner never chooses it"), Planning.Actions[0].EffectsTrue.IsEmpty() && Planning.Actions[0].EffectsFalse.IsEmpty());
	TestEqual(TEXT("The action after it is Drink"), Planning.Actions[1].DebugName, FName(TEXT("Drink")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_FactPastTheLimitStaysUnknown, "EcoSim.Agents.Planning.FactPastTheLimitStaysUnknown", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_FactPastTheLimitStaysUnknown::RunTest(const FString& Parameters)
{
	UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	FEcoAction Greedy;
	for (int32 Index = 0; Index <= FEcoFactRegistry::MaxFacts; ++Index)
	{
		Greedy.PreconditionsTrue.AddTag(Manager.AddNativeGameplayTag(FName(*FString::Printf(TEXT("Fact.Test.Planning.Bulk.%02d"), Index))));
	}
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(Greedy));

	// Handles only the overflow ensure, so any other still fails the test. It fires once per session, so its count is not checked.
	const FEnsureScope Overflow([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("kept as an unknown fact")) != nullptr; });
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestEqual(TEXT("The registry holds as many facts as fit"), Planning.Registry.Num(), FEcoFactRegistry::MaxFacts);
	if (TestEqual(TEXT("One planner action"), Planning.Actions.Num(), 1))
	{
		const TArray<FEcoFactId>& Needed = Planning.Actions[0].PreconditionsTrue;
		if (TestEqual(TEXT("The fact that did not fit stays in the action"), Needed.Num(), FEcoFactRegistry::MaxFacts + 1))
		{
			TestEqual(TEXT("As an unknown fact, which the planner can never make true, so the action is unusable rather than easier"), Needed.Last(), static_cast<FEcoFactId>(INDEX_NONE));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_AddedCreatureIsReadyToPlan, "EcoSim.Agents.Planning.AddedCreatureIsReadyToPlan", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_AddedCreatureIsReadyToPlan::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(MakeDrink());
	Rabbit.Goals.Add(MakeStayHydrated());

	FEcoAgentStore Store;
	const FEcoAgentState* const State = Store.Find(Store.Add(Rabbit, 0.0));

	if (!TestNotNull(TEXT("The creature was added"), State))
	{
		return true;
	}
	TestEqual(TEXT("Adding a creature builds its planner actions"), State->Planning.Actions.Num(), 1);
	TestEqual(TEXT("And its planner goals"), State->Planning.Goals.Num(), 1);
	return true;
}

#endif
