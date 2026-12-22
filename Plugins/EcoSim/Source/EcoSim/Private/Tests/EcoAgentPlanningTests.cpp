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
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Location, "Fact.Test.Planning.Location");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_AtBurrow, "Fact.Test.Planning.Location.Burrow");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_AtFood, "Fact.Test.Planning.Location.Food");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Water, "Target.Test.Planning.Water");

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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_BuildTurnsTagsIntoFacts, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.BuildTurnsTagsIntoFacts", EcoSimTests::TestFlags)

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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_UnlabelledActionIsNamedByItsType, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.UnlabelledActionIsNamedByItsType", EcoSimTests::TestFlags)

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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_EmptyActionSlotKeepsIndices, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.EmptyActionSlotKeepsIndices", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_EmptyActionSlotKeepsIndices::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.AddDefaulted();
	Rabbit.Actions.Add(MakeDrink());

	// The warning names the entry by its place in the list, as the empty entry has no label.
	AddExpectedMessagePlain(TEXT("action 0 in the list is empty"), ELogVerbosity::Warning);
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_FactPastTheLimitStaysUnknown, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.FactPastTheLimitStaysUnknown", EcoSimTests::TestFlags)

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

	// The warning, unlike the ensure, comes every time, so it is the one checked.
	AddExpectedMessagePlain(TEXT("fact Fact.Test.Planning.Bulk.64 kept as an unknown fact"), ELogVerbosity::Warning);
	// Handles only the overflow ensure, so any other still fails the test.
	// It fires once per session, so its count is not checked.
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_FactPastTheLimitReportedOnce, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.FactPastTheLimitReportedOnce", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_FactPastTheLimitReportedOnce::RunTest(const FString& Parameters)
{
	UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	FEcoAction Greedy;
	for (int32 Index = 0; Index < FEcoFactRegistry::MaxFacts; ++Index)
	{
		Greedy.PreconditionsTrue.AddTag(Manager.AddNativeGameplayTag(FName(*FString::Printf(TEXT("Fact.Test.Planning.Bulk.%02d"), Index))));
	}

	// The fact that does not fit is named in three lists: the action's preconditions and effects, and a goal.
	const FGameplayTag Overflowing = Manager.AddNativeGameplayTag(FName(*FString::Printf(TEXT("Fact.Test.Planning.Bulk.%02d"), FEcoFactRegistry::MaxFacts)));
	Greedy.PreconditionsTrue.AddTag(Overflowing);
	Greedy.EffectsTrue.AddTag(Overflowing);
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(Greedy));
	Rabbit.Goals.AddDefaulted_GetRef().RequiredFacts.AddTag(Overflowing);

	// Expected exactly once: a count of 1 fails the test if the warning comes more often.
	AddExpectedMessagePlain(TEXT("fact Fact.Test.Planning.Bulk.64 kept as an unknown fact"), ELogVerbosity::Warning);
	const FEnsureScope Overflow([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("kept as an unknown fact")) != nullptr; });
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	if (TestEqual(TEXT("One planner action and one goal"), Planning.Actions.Num() + Planning.Goals.Num(), 2))
	{
		TestEqual(TEXT("Reported once, yet unknown in the preconditions"), Planning.Actions[0].PreconditionsTrue.Last(), static_cast<FEcoFactId>(INDEX_NONE));
		TestEqual(TEXT("In the effects"), Planning.Actions[0].EffectsTrue.Last(), static_cast<FEcoFactId>(INDEX_NONE));
		TestEqual(TEXT("And in the goal"), Planning.Goals[0].RequiredTrue.Last(), static_cast<FEcoFactId>(INDEX_NONE));
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_AddedCreatureIsReadyToPlan, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.AddedCreatureIsReadyToPlan", EcoSimTests::TestFlags)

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


namespace
{
	/** An action that makes Location true, as moving somewhere does. */
	TInstancedStruct<FEcoAction> MakeGoTo(const FGameplayTag& Location)
	{
		FEcoAction GoTo;
		GoTo.EffectsTrue.AddTag(Location);
		return TInstancedStruct<FEcoAction>::Make(GoTo);
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_ExclusiveGroupMakesOthersFalse, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.ExclusiveGroupMakesOthersFalse", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_ExclusiveGroupMakesOthersFalse::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(MakeGoTo(TAG_PlanningTest_AtFood));
	Rabbit.Actions.Add(MakeGoTo(TAG_PlanningTest_AtBurrow));
	Rabbit.ExclusiveFactGroups.AddTag(TAG_PlanningTest_Location);

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	const FEcoFactId AtFood = Planning.Registry.Find(TAG_PlanningTest_AtFood);
	const FEcoFactId AtBurrow = Planning.Registry.Find(TAG_PlanningTest_AtBurrow);
	TestEqual(TEXT("Going to the food leaves the burrow: the other members of its group become false effects"), Planning.Actions[0].EffectsFalse, TArray<FEcoFactId>{ AtBurrow });
	TestEqual(TEXT("And going to the burrow leaves the food"), Planning.Actions[1].EffectsFalse, TArray<FEcoFactId>{ AtFood });
	TestEqual(TEXT("A group's parent tag is not a fact itself"), Planning.Registry.Find(TAG_PlanningTest_Location), static_cast<FEcoFactId>(INDEX_NONE));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_ParentTagStaysOutOfItsGroup, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.ParentTagStaysOutOfItsGroup", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_ParentTagStaysOutOfItsGroup::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(MakeGoTo(TAG_PlanningTest_AtFood));
	Rabbit.Actions.Add(MakeGoTo(TAG_PlanningTest_AtBurrow));
	Rabbit.Actions.Add(MakeGoTo(TAG_PlanningTest_Location));
	Rabbit.ExclusiveFactGroups.AddTag(TAG_PlanningTest_Location);

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	const FEcoFactId AtBurrow = Planning.Registry.Find(TAG_PlanningTest_AtBurrow);
	TestNotEqual(TEXT("An action mentions the parent tag, so it is a fact"), Planning.Registry.Find(TAG_PlanningTest_Location), static_cast<FEcoFactId>(INDEX_NONE));
	TestEqual(TEXT("But it is not a member of its own group: going to the food still only leaves the burrow"), Planning.Actions[0].EffectsFalse, TArray<FEcoFactId>{ AtBurrow });
	TestTrue(TEXT("And making the parent true leaves no location"), Planning.Actions[2].EffectsFalse.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_ExclusiveGroupSeesLaterFacts, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.ExclusiveGroupSeesLaterFacts", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_ExclusiveGroupSeesLaterFacts::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(MakeGoTo(TAG_PlanningTest_AtFood));
	FEcoGoalDefinition Rest;
	Rest.RequiredFacts.AddTag(TAG_PlanningTest_AtBurrow);
	Rabbit.Goals.Add(Rest);
	Rabbit.ExclusiveFactGroups.AddTag(TAG_PlanningTest_Location);

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestEqual(TEXT("A group member first mentioned by a goal, after the actions, still becomes a false effect"), Planning.Actions[0].EffectsFalse, TArray<FEcoFactId>{ Planning.Registry.Find(TAG_PlanningTest_AtBurrow) });
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_ExclusiveGroupAddsNoDuplicate, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.ExclusiveGroupAddsNoDuplicate", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_ExclusiveGroupAddsNoDuplicate::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	TInstancedStruct<FEcoAction> GoToFood = MakeGoTo(TAG_PlanningTest_AtFood);
	GoToFood.GetMutable().EffectsFalse.AddTag(TAG_PlanningTest_AtBurrow);
	Rabbit.Actions.Add(GoToFood);
	Rabbit.ExclusiveFactGroups.AddTag(TAG_PlanningTest_Location);

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestEqual(TEXT("A false effect the designer already listed is not added twice"), Planning.Actions[0].EffectsFalse.Num(), 1);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Unused, "Fact.Test.Planning.Unused");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Thirst, "Need.Test.Planning.Thirst");

	/** Thirst at StartingValue whose satisfied fact, Hydrated, turns false at 0.5. */
	FEcoNeedDefinition MakeThirst(const float StartingValue)
	{
		FEcoNeedDefinition Thirst;
		Thirst.Tag = TAG_PlanningTest_Thirst;
		Thirst.StartingValue = StartingValue;
		Thirst.SatisfiedFact = TAG_PlanningTest_Hydrated;
		Thirst.SatisfiedThreshold = 0.5f;
		return Thirst;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_StartingFactsStartTrue, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.StartingFactsStartTrue", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_StartingFactsStartTrue::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(MakeDrink());
	Rabbit.StartingFacts.AddTag(TAG_PlanningTest_AtWater);

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestTrue(TEXT("A starting fact is believed from the start"), Planning.Facts.Get(Planning.Registry.Find(TAG_PlanningTest_AtWater)));
	TestFalse(TEXT("Facts not listed still start false"), Planning.Facts.Get(Planning.Registry.Find(TAG_PlanningTest_Asleep)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_UnmentionedStartingFactIsIgnored, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.UnmentionedStartingFactIsIgnored", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_UnmentionedStartingFactIsIgnored::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(MakeDrink());
	Rabbit.StartingFacts.AddTag(TAG_PlanningTest_Unused);

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestEqual(TEXT("A starting fact no action or goal mentions does not use up the fact budget"), Planning.Registry.Find(TAG_PlanningTest_Unused), static_cast<FEcoFactId>(INDEX_NONE));
	TestEqual(TEXT("And makes nothing true"), Planning.Facts.GetBits(), static_cast<uint64>(0));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_SatisfiedFactStartsTrueBelowThreshold, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.SatisfiedFactStartsTrueBelowThreshold", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_SatisfiedFactStartsTrueBelowThreshold::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Needs.Add(MakeThirst(0.2f));
	Rabbit.Goals.Add(MakeStayHydrated());

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestTrue(TEXT("A need that starts below its threshold starts with its satisfied fact true"), Planning.Facts.Get(Planning.Registry.Find(TAG_PlanningTest_Hydrated)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_SatisfiedFactStartsFalseAtThreshold, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.SatisfiedFactStartsFalseAtThreshold", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_SatisfiedFactStartsFalseAtThreshold::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Needs.Add(MakeThirst(0.5f));
	Rabbit.Goals.Add(MakeStayHydrated());

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestFalse(TEXT("A need that starts at its threshold starts with its satisfied fact false"), Planning.Facts.Get(Planning.Registry.Find(TAG_PlanningTest_Hydrated)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_StartingFactsInOneGroupAreReported, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.StartingFactsInOneGroupAreReported", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_StartingFactsInOneGroupAreReported::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(MakeGoTo(TAG_PlanningTest_AtFood));
	Rabbit.Actions.Add(MakeGoTo(TAG_PlanningTest_AtBurrow));
	Rabbit.ExclusiveFactGroups.AddTag(TAG_PlanningTest_Location);
	Rabbit.StartingFacts.AddTag(TAG_PlanningTest_AtFood);
	Rabbit.StartingFacts.AddTag(TAG_PlanningTest_AtBurrow);

	// Each of the two facts is reported, every run.
	// The ensure fires once per session, so it is only swallowed, not counted.
	AddExpectedMessagePlain(TEXT("start true in one exclusive group"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	const FEnsureScope Conflict([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("start true in one exclusive group")) != nullptr; });
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	return true;
}

namespace
{
	/**
	 * A rabbit whose thirst starts at 0.4 and grows 0.1 a second,
	 * so it reaches Hydrated's threshold of 0.5 after 1 second.
	 */
	FEcoAgentState MakeThirstyRabbit()
	{
		FEcoAgentState Rabbit;
		FEcoNeedDefinition Thirst = MakeThirst(0.4f);
		Thirst.SecondsToDesperate = 10.f;
		Rabbit.Definitions.Needs.Add(Thirst);
		Rabbit.Definitions.Goals.Add(MakeStayHydrated());
		Rabbit.Needs.Add({ Thirst.Tag, Thirst.MakeState(0.0) });
		Rabbit.Planning.Build(Rabbit.Definitions);
		return Rabbit;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_SatisfiedFactTurnsFalseAtThreshold, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.SatisfiedFactTurnsFalseAtThreshold", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_SatisfiedFactTurnsFalseAtThreshold::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeThirstyRabbit();
	const FEcoFactId Hydrated = Rabbit.Planning.Registry.Find(TAG_PlanningTest_Hydrated);

	TestFalse(TEXT("Below the threshold nothing changes"), Rabbit.UpdateSatisfiedFacts(0.9));
	TestTrue(TEXT("So Hydrated is still true"), Rabbit.Planning.Facts.Get(Hydrated));
	TestTrue(TEXT("Once thirst reaches the threshold, the change is reported"), Rabbit.UpdateSatisfiedFacts(1.1));
	TestFalse(TEXT("And Hydrated is false"), Rabbit.Planning.Facts.Get(Hydrated));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_SatisfiedFactChangeIsReportedOnce, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.SatisfiedFactChangeIsReportedOnce", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_SatisfiedFactChangeIsReportedOnce::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeThirstyRabbit();
	Rabbit.UpdateSatisfiedFacts(1.1);

	TestFalse(TEXT("A fact already false is not reported again, so the creature does not re-score every frame"), Rabbit.UpdateSatisfiedFacts(2.0));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_SatisfiedFactStaysFalseWhenNeedDrops, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.SatisfiedFactStaysFalseWhenNeedDrops", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_SatisfiedFactStaysFalseWhenNeedDrops::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeThirstyRabbit();
	Rabbit.UpdateSatisfiedFacts(1.1);
	Rabbit.FindNeed(TAG_PlanningTest_Thirst)->Reduce(1.f, 1.5);
	Rabbit.UpdateSatisfiedFacts(2.0);

	TestFalse(TEXT("Only an action's effect makes Hydrated true again, never the need dropping back"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_PlanningTest_Hydrated)));
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Hunger, "Need.Test.Planning.Hunger");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Fatigue, "Need.Test.Planning.Fatigue");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_NeedSatisfiedFactsAreCachedAtBuild, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.NeedSatisfiedFactsAreCachedAtBuild", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_NeedSatisfiedFactsAreCachedAtBuild::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Needs.Add(MakeThirst(0.2f));
	FEcoNeedDefinition& Hunger = Rabbit.Needs.AddDefaulted_GetRef();
	Hunger.Tag = TAG_PlanningTest_Hunger;
	FEcoNeedDefinition& Fatigue = Rabbit.Needs.AddDefaulted_GetRef();
	Fatigue.Tag = TAG_PlanningTest_Fatigue;
	Fatigue.SatisfiedFact = TAG_PlanningTest_Unused;
	Rabbit.Goals.Add(MakeStayHydrated());

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	if (!TestEqual(TEXT("One satisfied fact per need"), Planning.NeedSatisfiedFacts.Num(), 3))
	{
		return false;
	}

	TestEqual(TEXT("A need's satisfied fact is the fact the registry gave it"), Planning.NeedSatisfiedFacts[0], Planning.Registry.Find(TAG_PlanningTest_Hydrated));
	TestEqual(TEXT("A need without a satisfied fact has none"), Planning.NeedSatisfiedFacts[1], static_cast<FEcoFactId>(INDEX_NONE));
	TestEqual(TEXT("A satisfied fact no action or goal mentions is unknown"), Planning.NeedSatisfiedFacts[2], static_cast<FEcoFactId>(INDEX_NONE));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_MismatchedNeedsAreReported, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.MismatchedNeedsAreReported", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_MismatchedNeedsAreReported::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeThirstyRabbit();
	const FEcoAgentNeed ExtraNeed = Rabbit.Needs[0];
	Rabbit.Needs.Add(ExtraNeed);

	// The warning comes every time, so it is counted; the ensure fires once per session, so it is only swallowed.
	AddExpectedMessagePlain(TEXT("needs (2), need definitions (1) and satisfied facts (1) do not line up"), ELogVerbosity::Warning);
	const FEnsureScope Mismatch([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("do not line up")) != nullptr; });

	TestFalse(TEXT("Needs that do not match their definitions change nothing"), Rabbit.UpdateSatisfiedFacts(1.1));
	TestTrue(TEXT("So Hydrated is still true"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_PlanningTest_Hydrated)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_ActionCostingNothingIsReported, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.ActionCostingNothingIsReported", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_ActionCostingNothingIsReported::RunTest(const FString& Parameters)
{
	FEcoAction Graze;
	Graze.Label = TEXT("Graze");
	Graze.Cost = 0.f;
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(Graze));

	// Reported when the creature is added, naming the action, rather than only by the planner's ensure during a search.
	AddExpectedMessagePlain(TEXT("action Graze costs 0.00, so the planner never uses it"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_GoalDrink, "Goal.Test.Planning.Drink");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_GoalWithMissingNeedIsReported, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.GoalWithMissingNeedIsReported", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_GoalWithMissingNeedIsReported::RunTest(const FString& Parameters)
{
	// A rabbit with hunger only: Drink names thirst, Eat names hunger,
	// the fallback names no need, and a goal with no tag names thirst.
	FEcoAgentDefinitions Rabbit;
	Rabbit.Needs.AddDefaulted_GetRef().Tag = TAG_PlanningTest_Hunger;
	FEcoGoalDefinition& Drink = Rabbit.Goals.Add_GetRef(MakeStayHydrated());
	Drink.Tag = TAG_PlanningTest_GoalDrink;
	Drink.Need = TAG_PlanningTest_Thirst;
	Rabbit.Goals.Add_GetRef(MakeStayHydrated()).Need = TAG_PlanningTest_Hunger;
	Rabbit.Goals.Add(MakeStayHydrated());
	Rabbit.Goals.Add_GetRef(MakeStayHydrated()).Need = TAG_PlanningTest_Thirst;

	// Each goal driven by a need the creature lacks is reported, by its tag or, with none, by its place in the list. A
	// report on the other two would be an unexpected warning, which this project's tests do not yet fail on.
	AddExpectedMessagePlain(TEXT("goal Goal.Test.Planning.Drink is driven by Need.Test.Planning.Thirst, a need the creature does not have, so it is never urgent; fix the Need tag to match one of the creature's needs, or add the need. Clearing Need makes it a fallback goal, scored by its weight alone."), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("goal 3 in the list is driven by Need.Test.Planning.Thirst"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_DistanceAddsToTheCostPerMetre, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.DistanceAddsToTheCostPerMetre", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_DistanceAddsToTheCostPerMetre::RunTest(const FString& Parameters)
{
	FEcoAction GoToWater;
	GoToWater.Label = TEXT("GoToWater");
	GoToWater.TargetKinds = FGameplayTagContainer(TAG_PlanningTest_Water);
	GoToWater.CostPerDistance = 0.1f;
	FEcoAction DrinkThere = GoToWater;
	DrinkThere.Label = TEXT("DrinkThere");
	DrinkThere.Cost = 2.f;
	DrinkThere.CostPerDistance = 0.f;
	// The empty slot takes index 0, so a cost read from the wrong action shows.
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions = { TInstancedStruct<FEcoAction>(), TInstancedStruct<FEcoAction>::Make(GoToWater), TInstancedStruct<FEcoAction>::Make(DrinkThere) };

	AddExpectedMessagePlain(TEXT("action 0 in the list is empty"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestTrue(TEXT("An action with target kinds has a rate, so distances count"), Planning.bHasDistanceCosts);
	TestEqual(TEXT("630 cm at 0.1 per metre add 0.63 to the walk's cost of 1"), Planning.GetActionCost(1, 630.0), 1.63f);
	TestEqual(TEXT("At its target the walk costs its Cost alone"), Planning.GetActionCost(1, 0.0), 1.f);
	TestEqual(TEXT("The drink works on the same target but has no rate, so its cost is the same at any distance"), Planning.GetActionCost(2, 630.0), 2.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_NoRateMeansNoDistanceCosts, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.NoRateMeansNoDistanceCosts", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_NoRateMeansNoDistanceCosts::RunTest(const FString& Parameters)
{
	FEcoAction DrinkThere;
	DrinkThere.TargetKinds = FGameplayTagContainer(TAG_PlanningTest_Water);
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(DrinkThere));

	// No warning: an action done at its target needs no rate, and an unexpected warning fails the test.
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);
	TestFalse(TEXT("Target kinds alone make no distance count"), Planning.bHasDistanceCosts);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_DistanceNeverMakesAnActionUsable, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.DistanceNeverMakesAnActionUsable", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_DistanceNeverMakesAnActionUsable::RunTest(const FString& Parameters)
{
	FEcoAction Free;
	Free.Label = TEXT("Free");
	Free.Cost = 0.f;
	Free.TargetKinds = FGameplayTagContainer(TAG_PlanningTest_Water);
	Free.CostPerDistance = 1.f;
	FEcoAction Negative = Free;
	Negative.Label = TEXT("Negative");
	Negative.Cost = -1.f;
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions = { TInstancedStruct<FEcoAction>::Make(Free), TInstancedStruct<FEcoAction>::Make(Negative) };

	AddExpectedMessagePlain(TEXT("action Free costs 0.00, so the planner never uses it"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("action Negative costs -1.00, so the planner never uses it"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestEqual(TEXT("A cost of 0 stays 0, however far the target"), Planning.GetActionCost(0, 1000.0), 0.f);
	TestEqual(TEXT("A cost below 0 stays as it is, where the distance would have brought it above 0"), Planning.GetActionCost(1, 1000.0), -1.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_NegativeCostPerDistanceIsReported, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.NegativeCostPerDistanceIsReported", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_NegativeCostPerDistanceIsReported::RunTest(const FString& Parameters)
{
	FEcoAction GoToWater;
	GoToWater.Label = TEXT("GoToWater");
	GoToWater.TargetKinds = FGameplayTagContainer(TAG_PlanningTest_Water);
	GoToWater.CostPerDistance = -0.5f;
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(GoToWater));

	AddExpectedMessagePlain(TEXT("action GoToWater has a Cost Per Distance of -0.50, below 0, so it counts as 0"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestEqual(TEXT("A farther target never makes an action cheaper"), Planning.GetActionCost(0, 1000.0), 1.f);
	TestFalse(TEXT("And no distance counts"), Planning.bHasDistanceCosts);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_CostPerDistanceWithoutKindsIsReported, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.CostPerDistanceWithoutKindsIsReported", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_CostPerDistanceWithoutKindsIsReported::RunTest(const FString& Parameters)
{
	FEcoAction Wander;
	Wander.Label = TEXT("Wander");
	Wander.CostPerDistance = 0.5f;
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(Wander));

	AddExpectedMessagePlain(TEXT("action Wander has a Cost Per Distance but no Target Kinds, so it has no distance to measure"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);
	TestFalse(TEXT("With no target there is no distance to count"), Planning.bHasDistanceCosts);
	return true;
}

#endif
