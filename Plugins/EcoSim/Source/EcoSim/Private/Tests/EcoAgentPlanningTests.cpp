// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_MoveToTarget.h"
#include "Actions/EcoAction_Wait.h"
#include "EcoAction.h"
#include "EcoAgentPlanning.h"
#include "EcoAgentState.h"
#include "EcoAgentStore.h"
#include "EcoPlanSearch.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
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

	AddExpectedMessagePlain(TEXT("an action or goal uses Fact.Test.Planning.Location as a fact"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	const FEcoFactId AtBurrow = Planning.Registry.Find(TAG_PlanningTest_AtBurrow);
	TestNotEqual(TEXT("An action mentions the parent tag, so it is a fact"), Planning.Registry.Find(TAG_PlanningTest_Location), static_cast<FEcoFactId>(INDEX_NONE));
	TestEqual(TEXT("But it is not a member of its own group: going to the food still only leaves the burrow"), Planning.Actions[0].EffectsFalse, TArray<FEcoFactId>{ AtBurrow });
	TestTrue(TEXT("And making the parent true leaves no location"), Planning.Actions[2].EffectsFalse.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_GoalUsingAGroupsParentTagIsReported, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.GoalUsingAGroupsParentTagIsReported", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_GoalUsingAGroupsParentTagIsReported::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(MakeGoTo(TAG_PlanningTest_AtFood));
	FEcoGoalDefinition BeSomewhere;
	BeSomewhere.RequiredFacts.AddTag(TAG_PlanningTest_Location);
	Rabbit.Goals = { BeSomewhere, BeSomewhere };
	Rabbit.ExclusiveFactGroups.AddTag(TAG_PlanningTest_Location);

	// Once for the tag, however many goals and actions use it.
	AddExpectedMessagePlain(TEXT("an action or goal uses Fact.Test.Planning.Location as a fact"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	// Why it is reported: the goal stays out of reach.
	FEcoPlanRequest Request;
	Request.Current = Planning.Facts;
	Request.Goal = Planning.Goals[0];
	Request.Actions = Planning.Actions;
	TestTrue(TEXT("Going to one of the group's facts does not make its parent tag true"), EcoPlanner::Plan(Request).Status == EEcoPlanSearchStatus::NoPlan);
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

	// Reported when the agent is added, naming the action, rather than only by the planner's ensure during a search.
	AddExpectedMessagePlain(TEXT("action Graze costs 0.00, so the planner never uses it"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_FactNeededBothWaysIsReported, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.FactNeededBothWaysIsReported", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_FactNeededBothWaysIsReported::RunTest(const FString& Parameters)
{
	TInstancedStruct<FEcoAction> Drink = MakeDrink();
	Drink.GetMutable().PreconditionsFalse.AddTag(TAG_PlanningTest_AtWater);
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(Drink);
	Rabbit.Goals.Add(MakeStayHydrated());
	Rabbit.StartingFacts.AddTag(TAG_PlanningTest_AtWater);

	AddExpectedMessagePlain(TEXT("action Drink needs Fact.Test.Planning.AtWater to be both true and false, so the planner never uses it"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	FEcoPlanRequest Request;
	Request.Current = Planning.Facts;
	Request.Goal = Planning.Goals[0];
	Request.Actions = Planning.Actions;
	TestTrue(TEXT("As the warning says, the planner finds no use for it, even at the water"), EcoPlanner::Plan(Request).Status == EEcoPlanSearchStatus::NoPlan);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_FactMadeBothWaysIsReported, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.FactMadeBothWaysIsReported", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_FactMadeBothWaysIsReported::RunTest(const FString& Parameters)
{
	// Thirsty is only made false, so the warning leaves it out.
	TInstancedStruct<FEcoAction> Drink = MakeDrink();
	Drink.GetMutable().EffectsFalse.AddTag(TAG_PlanningTest_Hydrated);
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(Drink);

	AddExpectedMessagePlain(TEXT("action Drink makes Fact.Test.Planning.Hydrated both true and false; true wins"), ELogVerbosity::Warning);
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

	// Each goal driven by a need the agent lacks is reported, by its tag or, with none, by its place in the list. A
	// report on the other two would be an unexpected warning, which this project's tests do not yet fail on.
	AddExpectedMessagePlain(TEXT("goal Goal.Test.Planning.Drink is driven by Need.Test.Planning.Thirst, a need the creature does not have, so it is never urgent; fix the Need tag to match one of the creature's needs, or add the need. Clearing Need makes it a fallback goal, scored by its weight alone."), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("goal 3 in the list is driven by Need.Test.Planning.Thirst"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_WarnsAboutGoalsThatChangeTooEasily, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.WarnsAboutGoalsThatChangeTooEasily", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_WarnsAboutGoalsThatChangeTooEasily::RunTest(const FString& Parameters)
{
	FEcoGoalDefinition AtTheLimits;
	AtTheLimits.TargetInertia = 1.f;
	AtTheLimits.CheaperPlanMargin = 0.1f;
	FEcoGoalDefinition TooLow;
	TooLow.TargetInertia = 0.9f;
	TooLow.CheaperPlanMargin = 0.f;
	FEcoAgentDefinitions Definitions;
	Definitions.Goals = { AtTheLimits, TooLow };

	AddExpectedMessagePlain(TEXT("goal 1 in the list has a Target Inertia of 0.9, below 1"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("goal 1 in the list has a Cheaper Plan Margin of 0, which does not grow with each change"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Definitions);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Water, "Target.Test.Planning.Water");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_PlanningTest_Burrow, "Target.Test.Planning.Burrow");

	/** A walk to a target of Kind, which also makes Made true if that is set. */
	TInstancedStruct<FEcoAction> MakeWalk(const FGameplayTag Kind, const FGameplayTag Made = FGameplayTag())
	{
		FEcoAction_MoveToTarget Walk;
		Walk.TargetKinds = FGameplayTagContainer(Kind);
		Walk.EffectsTrue.AddTag(Made);
		return TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(Walk);
	}

	/** An action that needs Needed true and makes Made true. */
	FEcoAction MakeStep(const FGameplayTag Needed, const FGameplayTag Made)
	{
		FEcoAction Step;
		Step.PreconditionsTrue.AddTag(Needed);
		Step.EffectsTrue.AddTag(Made);
		return Step;
	}

	/** An action done at a target of Kind that makes Made true. */
	FEcoAction MakeUse(const FName Label, const FGameplayTag Kind, const FGameplayTag Made)
	{
		FEcoAction Use;
		Use.Label = Label;
		Use.TargetKinds = FGameplayTagContainer(Kind);
		Use.EffectsTrue.AddTag(Made);
		return Use;
	}

	/** The untagged fact that says the agent is at the target chosen for the set at TargetKinds, or INDEX_NONE. */
	FEcoFactId FindAtTargetFact(const FEcoAgentPlanning& Planning, const int32 TargetKinds)
	{
		const FEcoArrivalFact* const Found = Planning.ArrivalFacts.FindByPredicate([&](const FEcoArrivalFact& Arrival)
		{
			return Arrival.TargetKinds == TargetKinds && !Planning.Registry.GetTag(Arrival.Fact).IsValid();
		});
		return Found ? Found->Fact : INDEX_NONE;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_AnActionIsDoneAtItsTarget, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.AnActionIsDoneAtItsTarget", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_AnActionIsDoneAtItsTarget::RunTest(const FString& Parameters)
{
	// Nothing here names a place: the Target Kinds alone say that both uses are done where the walk goes.
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(MakeUse(TEXT("Drink"), TAG_PlanningTest_Water, TAG_PlanningTest_Hydrated)));
	Rabbit.Actions.Add(MakeWalk(TAG_PlanningTest_Water));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(MakeUse(TEXT("Bathe"), TAG_PlanningTest_Water, TAG_PlanningTest_Asleep)));
	Rabbit.Goals.Add(MakeStayHydrated());
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	const FEcoFactId AtWater = FindAtTargetFact(Planning, 0);
	if (!TestTrue(TEXT("The set gets a fact"), AtWater != INDEX_NONE))
	{
		return true;
	}

	TestEqual(TEXT("One, though two actions are done there"), Planning.ArrivalFacts.Num(), 1);
	TestTrue(TEXT("Both need it"), Planning.Actions[0].PreconditionsTrue == TArray<FEcoFactId>{ AtWater } && Planning.Actions[2].PreconditionsTrue == TArray<FEcoFactId>{ AtWater });
	TestTrue(TEXT("The walk makes it true and needs nothing"), Planning.Actions[1].EffectsTrue == TArray<FEcoFactId>{ AtWater } && Planning.Actions[1].PreconditionsTrue.IsEmpty());

	FEcoPlanRequest Request;
	Request.Current = Planning.Facts;
	Request.Goal = Planning.Goals[0];
	Request.Actions = Planning.Actions;
	TestTrue(TEXT("Away from the water, the walk comes first"), EcoPlanner::Plan(Request).ActionIndices == FEcoPlanActionIndices{ 1, 0 });
	Request.Current.Set(AtWater, true);
	TestTrue(TEXT("At the water, the walk is left out"), EcoPlanner::Plan(Request).ActionIndices == FEcoPlanActionIndices{ 0 });
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_AWalkLeavesTheOtherPlaces, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.AWalkLeavesTheOtherPlaces", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_AWalkLeavesTheOtherPlaces::RunTest(const FString& Parameters)
{
	// Nothing is done at the burrow, and no exclusive group is set: going there must still count as leaving the water.
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(MakeWalk(TAG_PlanningTest_Water));
	Rabbit.Actions.Add(MakeWalk(TAG_PlanningTest_Burrow, TAG_PlanningTest_Asleep));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(MakeUse(TEXT("Drink"), TAG_PlanningTest_Water, TAG_PlanningTest_Hydrated)));
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	const FEcoFactId AtWater = FindAtTargetFact(Planning, Planning.ActionTargetKinds[0]);
	TestTrue(TEXT("The water has a fact"), AtWater != INDEX_NONE);
	TestTrue(TEXT("The walk to the burrow makes it false"), Planning.Actions[1].EffectsFalse == TArray<FEcoFactId>{ AtWater });
	TestTrue(TEXT("The walk to the water does not"), Planning.Actions[0].EffectsFalse.IsEmpty());
	TestTrue(TEXT("Nor does drinking"), Planning.Actions[2].EffectsFalse.IsEmpty());
	TestTrue(TEXT("The burrow gets no fact, as nothing needs it"), FindAtTargetFact(Planning, Planning.ActionTargetKinds[1]) == INDEX_NONE);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_AnActionFromAfarNeedsNoWalk, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.AnActionFromAfarNeedsNoWalk", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_AnActionFromAfarNeedsNoWalk::RunTest(const FString& Parameters)
{
	FEcoTestAction Call;
	Call.Label = TEXT("Call");
	Call.TargetKinds = FGameplayTagContainer(TAG_PlanningTest_Water);
	Call.bWorksFromAfar = true;
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Call));
	FEcoAgentPlanning Planning;

	// A warning the test does not expect fails it, so this build must log none.
	Planning.Build(Rabbit);
	TestTrue(TEXT("It needs nothing, and its kinds get no fact"), Planning.Actions[0].PreconditionsTrue.IsEmpty() && Planning.ArrivalFacts.IsEmpty());

	Call.bWorksFromAfar = false;
	Rabbit.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Call), MakeWalk(TAG_PlanningTest_Burrow, TAG_PlanningTest_Asleep) };
	AddExpectedMessagePlain(TEXT("action Call is done at its target, but no action goes to Target.Test.Planning.Water"), ELogVerbosity::Warning);
	Planning.Build(Rabbit);
	TestEqual(TEXT("Done at its target, it needs to be there, though only walks to other kinds exist"), Planning.Actions[0].PreconditionsTrue.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_AWalkToWhereNothingIsDoneIsReported, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.AWalkToWhereNothingIsDoneIsReported", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_AWalkToWhereNothingIsDoneIsReported::RunTest(const FString& Parameters)
{
	// Drinking names no Target Kinds, so nothing says that it is done where its walk goes. The burrow is in use.
	FEcoAction Drink;
	Drink.EffectsTrue.AddTag(TAG_PlanningTest_Hydrated);
	FEcoAgentDefinitions Rabbit;
	const TInstancedStruct<FEcoAction> Nap = TInstancedStruct<FEcoAction>::Make(MakeUse(TEXT("Nap"), TAG_PlanningTest_Burrow, TAG_PlanningTest_Asleep));
	Rabbit.Actions = { TInstancedStruct<FEcoAction>::Make(Drink), MakeWalk(TAG_PlanningTest_Water), Nap, MakeWalk(TAG_PlanningTest_Burrow) };
	AddExpectedMessagePlain(TEXT("goes to Target.Test.Planning.Water, but no action is done there"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	// A walk with an effect of its own has a use; a warning the test does not expect fails it.
	FEcoAction_MoveToTarget Leave;
	Leave.TargetKinds = FGameplayTagContainer(TAG_PlanningTest_Water);
	Leave.EffectsFalse.AddTag(TAG_PlanningTest_Thirsty);
	Rabbit.Actions = { MakeWalk(TAG_PlanningTest_Water, TAG_PlanningTest_Asleep), TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(Leave) };
	Planning.Build(Rabbit);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_NoRoomForTheTargetFactMakesTheActionUnusable, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.NoRoomForTheTargetFactMakesTheActionUnusable", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_NoRoomForTheTargetFactMakesTheActionUnusable::RunTest(const FString& Parameters)
{
	UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	FEcoAction Greedy;
	for (int32 Index = 0; Index < FEcoFactRegistry::MaxFacts; ++Index)
	{
		Greedy.PreconditionsTrue.AddTag(Manager.AddNativeGameplayTag(FName(*FString::Printf(TEXT("Fact.Test.Planning.Bulk.%02d"), Index))));
	}

	// Drink makes a fact Greedy already uses, so the tags fill the registry exactly.
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(Greedy));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(MakeUse(TEXT("Drink"), TAG_PlanningTest_Water, Greedy.PreconditionsTrue.First())));
	Rabbit.Actions.Add(MakeWalk(TAG_PlanningTest_Water));
	AddExpectedMessagePlain(TEXT("no room for the fact of being at Target.Test.Planning.Water"), ELogVerbosity::Warning);
	// Handles only that ensure, so any other still fails the test.
	const FEnsureScope Overflow([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("no room for the fact of being at")) != nullptr; });
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	TestTrue(TEXT("Drinking needs an unknown fact, so it is never planned, rather than planned from afar"), Planning.Actions[1].PreconditionsTrue == TArray<FEcoFactId>{ INDEX_NONE });
	TestTrue(TEXT("Nothing follows a fact that does not exist"), Planning.ArrivalFacts.IsEmpty());
	TestTrue(TEXT("And the walk does not make it"), Planning.Actions[2].EffectsTrue.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_GoalMeansFollowTheChain, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.GoalMeansFollowTheChain", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_GoalMeansFollowTheChain::RunTest(const FString& Parameters)
{
	// The last step comes first in the list and the first step second, so one pass over the actions,
	// from either end, is not enough. Two steps use one target, as a walk and what is done there do.
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(MakeStep(TAG_PlanningTest_Thirsty, TAG_PlanningTest_Hydrated)));
	Rabbit.Actions.Add(MakeWalk(TAG_PlanningTest_Water));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(MakeUse(TEXT("Smell"), TAG_PlanningTest_Water, TAG_PlanningTest_Thirsty)));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(MakeUse(TEXT("Nap"), TAG_PlanningTest_Burrow, TAG_PlanningTest_Asleep)));
	Rabbit.Actions.Add(MakeWalk(TAG_PlanningTest_Burrow));
	FEcoGoalDefinition Sleep;
	Sleep.RequiredFacts.AddTag(TAG_PlanningTest_Asleep);
	FEcoGoalDefinition Fallback;
	Rabbit.Goals = { MakeStayHydrated(), Sleep, Fallback };

	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	const int32 Water = Planning.ActionTargetKinds[1];
	const int32 Burrow = Planning.ActionTargetKinds[4];
	if (!TestEqual(TEXT("One entry per goal"), Planning.GoalMeans.Num(), 3))
	{
		return false;
	}

	TestTrue(TEXT("Every step of the way to the goal, and no other"), Planning.GoalMeans[0].Actions == TArray<bool>{ true, true, true, false, false });
	TestTrue(TEXT("With the only kinds they use, once although two steps use them"), Planning.GoalMeans[0].TargetKinds == TArray<int32>{ Water });
	TestTrue(TEXT("Another goal has its own steps"), Planning.GoalMeans[1].Actions == TArray<bool>{ false, false, false, true, true });
	TestTrue(TEXT("And its own kinds"), Planning.GoalMeans[1].TargetKinds == TArray<int32>{ Burrow });
	FEcoWorldState WaterFacts;
	WaterFacts.Set(FindAtTargetFact(Planning, Water), true);
	WaterFacts.Set(Planning.Registry.Find(TAG_PlanningTest_Thirsty), true);
	WaterFacts.Set(Planning.Registry.Find(TAG_PlanningTest_Hydrated), true);
	TestTrue(TEXT("The facts of the first goal are what it and its steps need"), Planning.GoalMeans[0].Facts == WaterFacts);
	TestTrue(TEXT("A goal that requires nothing uses nothing"), !Planning.GoalMeans[2].Actions.Contains(true) && Planning.GoalMeans[2].TargetKinds.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentPlanningTest_GoalMeansCountFactsNeededFalse, EcoSimTests::FTestBase, "EcoSim.Agents.Planning.GoalMeansCountFactsNeededFalse", EcoSimTests::TestFlags)

bool FEcoAgentPlanningTest_GoalMeansCountFactsNeededFalse::RunTest(const FString& Parameters)
{
	// Resting needs three facts false. Only the action that makes the burrow's true makes the food's false,
	// as both are in one exclusive group; the one for the water's does the opposite of what is needed.
	FEcoAction Rest;
	Rest.PreconditionsFalse.AddTag(TAG_PlanningTest_Thirsty);
	Rest.PreconditionsFalse.AddTag(TAG_PlanningTest_AtFood);
	Rest.PreconditionsFalse.AddTag(TAG_PlanningTest_AtWater);
	Rest.EffectsTrue.AddTag(TAG_PlanningTest_Asleep);
	FEcoAction Sip;
	Sip.EffectsFalse.AddTag(TAG_PlanningTest_Thirsty);
	FEcoAction FreeSip = Sip;
	FreeSip.Label = TEXT("FreeSip");
	FreeSip.Cost = 0.f;
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(Rest));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(Sip));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(FreeSip));
	for (const FGameplayTag& Made : { TAG_PlanningTest_AtBurrow.GetTag(), TAG_PlanningTest_AtWater.GetTag() })
	{
		FEcoAction Action;
		Action.EffectsTrue.AddTag(Made);
		Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make(Action));
	}

	Rabbit.ExclusiveFactGroups.AddTag(TAG_PlanningTest_Location);
	FEcoGoalDefinition Sleep;
	Sleep.RequiredFacts.AddTag(TAG_PlanningTest_Asleep);
	Rabbit.Goals = { Sleep };

	AddExpectedMessagePlain(TEXT("action FreeSip costs 0.00, so the planner never uses it"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	const FEcoGoalMeans& Means = Planning.GoalMeans[0];
	TestTrue(TEXT("An action that makes a fact false helps one that needs it false"), Means.Actions[1]);
	TestFalse(TEXT("One the planner cannot use does not"), Means.Actions[2]);
	TestTrue(TEXT("Nor is one left out that does it through an exclusive group"), Means.Actions[3]);
	TestFalse(TEXT("One that makes a fact true does not help an action that needs it false"), Means.Actions[4]);
	TestTrue(TEXT("A fact needed false is one of the goal's facts"), Means.Facts.Get(Planning.Registry.Find(TAG_PlanningTest_Thirsty)));
	return true;
}

#endif
