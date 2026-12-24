// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoGoalDefinition.h"
#include "EcoGoalSelection.h"
#include "EcoNeedDefinition.h"
#include "EcoSimTests.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GoalSelectionTest_Thirst, "Need.Test.GoalSelection.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GoalSelectionTest_Hunger, "Need.Test.GoalSelection.Hunger");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_RanksByUrgencyTimesWeight, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.RanksByUrgencyTimesWeight", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_RanksByUrgencyTimesWeight::RunTest(const FString& Parameters)
{
	TArray<FEcoNeedDefinition> Needs;
	Needs.AddDefaulted(2);
	Needs[0].Tag = TAG_GoalSelectionTest_Thirst.GetTag();
	Needs[0].StartingValue = 0.5f;
	Needs[1].Tag = TAG_GoalSelectionTest_Hunger.GetTag();
	Needs[1].StartingValue = 0.3f;

	FEcoAgentState Rabbit;
	Rabbit.Needs.Add({ Needs[0].Tag, Needs[0].MakeState(0.0) });
	Rabbit.Needs.Add({ Needs[1].Tag, Needs[1].MakeState(0.0) });

	TArray<FEcoGoalDefinition> Goals;
	Goals.AddDefaulted(3);
	Goals[0].Weight = 0.1f;
	Goals[1].Need = TAG_GoalSelectionTest_Thirst.GetTag();
	Goals[2].Need = TAG_GoalSelectionTest_Hunger.GetTag();
	Goals[2].Weight = 2.f;

	FEcoGoalEvaluation Evaluation;
	EcoGoals::Evaluate(Goals, Needs, Rabbit, FEcoGoalMemory(), FEcoGoalSelectionSettings(), 0.0, Evaluation);

	if (!TestEqual(TEXT("Every goal is scored"), Evaluation.Ranked.Num(), 3))
	{
		return true;
	}

	TestEqual(TEXT("Hunger wins: 0.3 urgency at weight 2 beats thirst's 0.5 at weight 1"), Evaluation.Ranked[0].Goal, 2);
	TestNearlyEqual(TEXT("Its score is urgency times weight"), Evaluation.Ranked[0].Score, 0.6f);
	TestNearlyEqual(TEXT("Its urgency is kept for the debugger"), Evaluation.Ranked[0].Urgency, 0.3f);
	TestEqual(TEXT("Thirst comes second"), Evaluation.Ranked[1].Goal, 1);
	TestEqual(TEXT("The fallback goal comes last, at its weight"), Evaluation.Ranked[2].Goal, 0);
	TestNearlyEqual(TEXT("The fallback goal scores its weight"), Evaluation.Ranked[2].Score, 0.1f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_InertiaKeepsCurrentGoal, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.InertiaKeepsCurrentGoal", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_InertiaKeepsCurrentGoal::RunTest(const FString& Parameters)
{
	TArray<FEcoNeedDefinition> Needs;
	Needs.AddDefaulted(2);
	Needs[0].Tag = TAG_GoalSelectionTest_Thirst.GetTag();
	Needs[0].StartingValue = 0.5f;
	Needs[1].Tag = TAG_GoalSelectionTest_Hunger.GetTag();
	Needs[1].StartingValue = 0.55f;

	FEcoAgentState Rabbit;
	Rabbit.Needs.Add({ Needs[0].Tag, Needs[0].MakeState(0.0) });
	Rabbit.Needs.Add({ Needs[1].Tag, Needs[1].MakeState(0.0) });

	TArray<FEcoGoalDefinition> Goals;
	Goals.AddDefaulted(2);
	Goals[0].Need = TAG_GoalSelectionTest_Thirst.GetTag();
	Goals[1].Need = TAG_GoalSelectionTest_Hunger.GetTag();

	FEcoGoalMemory Drinking;
	Drinking.CurrentGoal = 0;
	FEcoGoalSelectionSettings Settings;
	Settings.CurrentGoalInertia = 1.25f;

	FEcoGoalEvaluation Slightly;
	EcoGoals::Evaluate(Goals, Needs, Rabbit, Drinking, Settings, 0.0, Slightly);
	TestEqual(TEXT("A rival only slightly ahead (0.55 against 0.5 x 1.25) does not take over"), Slightly.Ranked[0].Goal, 0);
	TestNearlyEqual(TEXT("The current goal's inertia is kept for the debugger"), Slightly.Ranked[0].Inertia, 1.25f);
	TestNearlyEqual(TEXT("Other goals have no inertia"), Slightly.Ranked[1].Inertia, 1.f);

	Goals[1].Weight = 1.5f;
	FEcoGoalEvaluation Clearly;
	EcoGoals::Evaluate(Goals, Needs, Rabbit, Drinking, Settings, 0.0, Clearly);
	TestEqual(TEXT("A rival clearly ahead (0.825 against 0.625) takes over"), Clearly.Ranked[0].Goal, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_DiscouragementFadesBack, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.DiscouragementFadesBack", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_DiscouragementFadesBack::RunTest(const FString& Parameters)
{
	TArray<FEcoGoalDefinition> Goals;
	Goals.AddDefaulted(1);
	Goals[0].Weight = 2.f;

	FEcoGoalMemory Memory;
	Memory.RecordFailure(0, 100.0);
	FEcoGoalSelectionSettings Settings;
	Settings.FailureDiscouragement = 0.1f;
	Settings.DiscouragementSeconds = 30.f;

	const FEcoAgentState Rabbit;
	FEcoGoalEvaluation JustFailed;
	EcoGoals::Evaluate(Goals, {}, Rabbit, Memory, Settings, 100.0, JustFailed);
	FEcoGoalEvaluation Halfway;
	EcoGoals::Evaluate(Goals, {}, Rabbit, Memory, Settings, 115.0, Halfway);
	FEcoGoalEvaluation Recovered;
	EcoGoals::Evaluate(Goals, {}, Rabbit, Memory, Settings, 200.0, Recovered);

	TestNearlyEqual(TEXT("Right after failing, the goal is discouraged to 0.1"), JustFailed.Ranked[0].Discouragement, 0.1f);
	TestNearlyEqual(TEXT("Its score is scaled by the discouragement"), JustFailed.Ranked[0].Score, 0.2f);
	TestNearlyEqual(TEXT("Halfway through the 30 s it is back to 0.55"), Halfway.Ranked[0].Discouragement, 0.55f);
	TestNearlyEqual(TEXT("After 30 s it is no longer discouraged"), Recovered.Ranked[0].Discouragement, 1.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_LatestFailureCounts, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.LatestFailureCounts", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_LatestFailureCounts::RunTest(const FString& Parameters)
{
	TArray<FEcoGoalDefinition> Goals;
	Goals.AddDefaulted(2);

	FEcoGoalMemory Memory;
	Memory.RecordFailure(1, 0.0);
	Memory.RecordFailure(1, 20.0);
	FEcoGoalSelectionSettings Settings;
	Settings.FailureDiscouragement = 0.f;
	Settings.DiscouragementSeconds = 40.f;

	const FEcoAgentState Rabbit;
	FEcoGoalEvaluation Evaluation;
	EcoGoals::Evaluate(Goals, {}, Rabbit, Memory, Settings, 30.0, Evaluation);

	TestEqual(TEXT("The goal that never failed ranks first"), Evaluation.Ranked[0].Goal, 0);
	TestNearlyEqual(TEXT("A goal that never failed, listed before one that did, is not discouraged at all"), Evaluation.Ranked[0].Discouragement, 1.f);
	TestNearlyEqual(TEXT("A second failure restarts the fade: 10 of 40 s after the latest one gives 0.25"), Evaluation.Ranked[1].Discouragement, 0.25f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_TiesGoToFirstListed, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.TiesGoToFirstListed", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_TiesGoToFirstListed::RunTest(const FString& Parameters)
{
	TArray<FEcoGoalDefinition> Goals;
	Goals.AddDefaulted(3);
	// The tied goals come first: Unreal's sort uses selection sort for small arrays, which would swap them.
	Goals[0].Weight = 0.8f;
	Goals[1].Weight = 0.8f;
	Goals[2].Weight = 0.5f;

	const FEcoAgentState Rabbit;
	FEcoGoalEvaluation Evaluation;
	EcoGoals::Evaluate(Goals, {}, Rabbit, FEcoGoalMemory(), FEcoGoalSelectionSettings(), 0.0, Evaluation);

	TestEqual(TEXT("Of two goals with equal scores, the one listed first wins"), Evaluation.Ranked[0].Goal, 0);
	TestEqual(TEXT("The other follows"), Evaluation.Ranked[1].Goal, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_ChooseSkipsGoalsScoringZero, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.ChooseSkipsGoalsScoringZero", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_ChooseSkipsGoalsScoringZero::RunTest(const FString& Parameters)
{
	FEcoGoalEvaluation Evaluation;
	Evaluation.Ranked.AddDefaulted(2);
	Evaluation.Ranked[0].Goal = 3;
	Evaluation.Ranked[0].Score = 0.4f;
	Evaluation.Ranked[1].Goal = 1;

	FEcoGoalEvaluation NothingUrgent;
	NothingUrgent.Ranked.AddDefaulted(1);
	NothingUrgent.Ranked[0].Goal = 0;

	TestEqual(TEXT("The best-ranked goal is chosen"), EcoGoals::ChooseGoal(Evaluation), 3);
	TestEqual(TEXT("A goal scoring 0 is never chosen, even when it ranks first"), EcoGoals::ChooseGoal(NothingUrgent), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("No goals, no choice"), EcoGoals::ChooseGoal(FEcoGoalEvaluation()), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_UpdateOnlyWhenDue, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.UpdateOnlyWhenDue", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_UpdateOnlyWhenDue::RunTest(const FString& Parameters)
{
	TArray<FEcoGoalDefinition> Goals;
	Goals.AddDefaulted(2);
	Goals[0].Weight = 0.2f;
	Goals[1].Weight = 0.7f;

	FEcoAgentState Rabbit;
	Rabbit.Definitions.Goals = Goals;
	Rabbit.Definitions.GoalSelection.EvaluationSeconds = 0.5f;
	Rabbit.NextEvaluationTime = 10.0;

	TestFalse(TEXT("Before its time, the creature does not re-score"), EcoGoals::UpdateIfDue(Rabbit, 9.9));
	TestEqual(TEXT("So it has no goal yet"), Rabbit.GoalMemory.CurrentGoal, static_cast<int32>(INDEX_NONE));

	TestTrue(TEXT("At its time, the creature re-scores"), EcoGoals::UpdateIfDue(Rabbit, 10.2));
	TestEqual(TEXT("It keeps the evaluation for the debugger"), Rabbit.LastEvaluation.Ranked.Num(), 2);
	TestEqual(TEXT("It pursues the best goal"), Rabbit.GoalMemory.CurrentGoal, 1);
	TestNearlyEqual(TEXT("Its next re-score is one interval later"), Rabbit.NextEvaluationTime, 10.7);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_FirstEvaluationsAreSpread, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.FirstEvaluationsAreSpread", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_FirstEvaluationsAreSpread::RunTest(const FString& Parameters)
{
	constexpr float Interval = 0.5f;
	TArray<double> Delays;
	for (int32 Slot = 0; Slot < 8; ++Slot)
	{
		Delays.Add(EcoGoals::GetFirstEvaluationDelay(Slot, Interval));
	}

	TestTrue(TEXT("Every delay is within one interval"), !Delays.ContainsByPredicate([](const double Delay) { return Delay < 0.0 || Delay >= Interval; }));
	Delays.Sort();
	bool bAllDistinct = true;
	for (int32 Index = 1; Index < Delays.Num(); ++Index)
	{
		bAllDistinct = bAllDistinct && Delays[Index] - Delays[Index - 1] > Interval / 20.0;
	}

	TestTrue(TEXT("Eight creatures added in a row re-score at clearly different moments"), bAllDistinct);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_EvaluationReusesItsMemory, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.EvaluationReusesItsMemory", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_EvaluationReusesItsMemory::RunTest(const FString& Parameters)
{
	TArray<FEcoGoalDefinition> Goals;
	Goals.AddDefaulted(3);
	Goals[2].Weight = 0.5f;

	const FEcoAgentState Rabbit;
	FEcoGoalEvaluation Evaluation;
	EcoGoals::Evaluate(Goals, {}, Rabbit, FEcoGoalMemory(), FEcoGoalSelectionSettings(), 0.0, Evaluation);
	const FEcoGoalScore* const FirstBuffer = Evaluation.Ranked.GetData();

	Goals.RemoveAt(1);
	EcoGoals::Evaluate(Goals, {}, Rabbit, FEcoGoalMemory(), FEcoGoalSelectionSettings(), 1.0, Evaluation);

	TestEqual(TEXT("The second evaluation replaces the first: two goals, not five"), Evaluation.Ranked.Num(), 2);
	TestTrue(TEXT("It refills the same memory instead of allocating new"), Evaluation.Ranked.GetData() == FirstBuffer);
	TestTrue(TEXT("It keeps room for the three goals it held before, so growing back allocates nothing"), Evaluation.Ranked.Max() >= 3);
	TestEqual(TEXT("The goal now at index 1 (weight 0.5) ranks second"), Evaluation.Ranked[1].Goal, 1);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GoalSelectionTest_Hydrated, "Fact.Test.GoalSelection.Hydrated");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GoalSelectionTest_Fed, "Fact.Test.GoalSelection.Fed");

	/** A rabbit with Goals and StartingFacts whose planning is built, and thirst at 0.8 when Goals use it. */
	FEcoAgentState MakePlanningRabbit(const TArray<FEcoGoalDefinition>& Goals, const FGameplayTagContainer& StartingFacts)
	{
		FEcoAgentState Rabbit;
		FEcoNeedDefinition& Thirst = Rabbit.Definitions.Needs.AddDefaulted_GetRef();
		Thirst.Tag = TAG_GoalSelectionTest_Thirst.GetTag();
		Thirst.StartingValue = 0.8f;
		Rabbit.Needs.Add({ Thirst.Tag, Thirst.MakeState(0.0) });
		Rabbit.Definitions.Goals = Goals;
		Rabbit.Definitions.StartingFacts = StartingFacts;
		Rabbit.Planning.Build(Rabbit.Definitions);
		return Rabbit;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_MetGoalScoresZero, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.MetGoalScoresZero", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_MetGoalScoresZero::RunTest(const FString& Parameters)
{
	TArray<FEcoGoalDefinition> Goals;
	FEcoGoalDefinition& Drink = Goals.AddDefaulted_GetRef();
	Drink.Need = TAG_GoalSelectionTest_Thirst.GetTag();
	Drink.RequiredFacts.AddTag(TAG_GoalSelectionTest_Hydrated);
	Drink.Weight = 10.f;
	const FEcoAgentState Rabbit = MakePlanningRabbit(Goals, FGameplayTagContainer(TAG_GoalSelectionTest_Hydrated));

	FEcoGoalEvaluation Evaluation;
	EcoGoals::Evaluate(Rabbit.Definitions.Goals, Rabbit.Definitions.Needs, Rabbit, FEcoGoalMemory(), FEcoGoalSelectionSettings(), 0.0, Evaluation);

	TestTrue(TEXT("Every fact the goal requires holds, so it is met"), Evaluation.Ranked[0].bIsMet);
	TestEqual(TEXT("A met goal scores 0, however urgent its need"), Evaluation.Ranked[0].Score, 0.f);
	TestNearlyEqual(TEXT("Its urgency is still kept for the debugger"), Evaluation.Ranked[0].Urgency, 0.8f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_GoalMissingAFactIsNotMet, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.GoalMissingAFactIsNotMet", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_GoalMissingAFactIsNotMet::RunTest(const FString& Parameters)
{
	TArray<FEcoGoalDefinition> Goals;
	FEcoGoalDefinition& Picnic = Goals.AddDefaulted_GetRef();
	Picnic.Need = TAG_GoalSelectionTest_Thirst.GetTag();
	Picnic.RequiredFacts.AddTag(TAG_GoalSelectionTest_Hydrated);
	Picnic.RequiredFacts.AddTag(TAG_GoalSelectionTest_Fed);
	Picnic.Weight = 10.f;
	const FEcoAgentState Rabbit = MakePlanningRabbit(Goals, FGameplayTagContainer(TAG_GoalSelectionTest_Hydrated));

	FEcoGoalEvaluation Evaluation;
	EcoGoals::Evaluate(Rabbit.Definitions.Goals, Rabbit.Definitions.Needs, Rabbit, FEcoGoalMemory(), FEcoGoalSelectionSettings(), 0.0, Evaluation);

	TestFalse(TEXT("One of its two facts is still false, so the goal is not met"), Evaluation.Ranked[0].bIsMet);
	TestNearlyEqual(TEXT("It scores urgency times weight as usual"), Evaluation.Ranked[0].Score, 8.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_RunningPlanHoldsItsGoalsUrgency, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.RunningPlanHoldsItsGoalsUrgency", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_RunningPlanHoldsItsGoalsUrgency::RunTest(const FString& Parameters)
{
	TArray<FEcoGoalDefinition> Goals;
	Goals.AddDefaulted(2);
	Goals[0].Need = TAG_GoalSelectionTest_Thirst.GetTag();
	Goals[1].Need = TAG_GoalSelectionTest_Thirst.GetTag();
	Goals[1].Weight = 0.5f;
	FEcoAgentState Rabbit = MakePlanningRabbit(Goals, FGameplayTagContainer());
	Rabbit.RunningPlan = { .Goal = 0, .HeldUrgency = 0.9f, .Cursor = FEcoPlanCursor(FEcoPlanActionIndices{ 0 }) };
	const FEcoGoalSelectionSettings Settings;

	FEcoGoalEvaluation Relieved;
	EcoGoals::Evaluate(Rabbit.Definitions.Goals, Rabbit.Definitions.Needs, Rabbit, FEcoGoalMemory(), Settings, 0.0, Relieved);
	TestTrue(TEXT("Thirst at 0.8 is below the 0.9 the running plan holds, so its goal is scored with 0.9"), Relieved.Ranked[0].Goal == 0 && Relieved.Ranked[0].Score == 0.9f);
	TestTrue(TEXT("And the debugger can tell the urgency is held"), Relieved.Ranked[0].bIsUrgencyHeld);
	TestTrue(TEXT("Another goal driven by the same need is scored by the need"), Relieved.Ranked[1].Urgency == 0.8f && !Relieved.Ranked[1].bIsUrgencyHeld);

	Rabbit.RunningPlan.HeldUrgency = 0.5f;
	FEcoGoalEvaluation MoreUrgent;
	EcoGoals::Evaluate(Rabbit.Definitions.Goals, Rabbit.Definitions.Needs, Rabbit, FEcoGoalMemory(), Settings, 0.0, MoreUrgent);
	TestTrue(TEXT("A need that has grown past what the plan holds counts in full"), MoreUrgent.Ranked[0].Urgency == 0.8f && !MoreUrgent.Ranked[0].bIsUrgencyHeld);

	Rabbit.RunningPlan.HeldUrgency = 0.9f;
	Rabbit.RunningPlan.Cursor.Fail();
	FEcoGoalEvaluation Ended;
	EcoGoals::Evaluate(Rabbit.Definitions.Goals, Rabbit.Definitions.Needs, Rabbit, FEcoGoalMemory(), Settings, 0.0, Ended);
	TestTrue(TEXT("A plan that has ended holds nothing"), Ended.Ranked[0].Urgency == 0.8f && !Ended.Ranked[0].bIsUrgencyHeld);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_FallbackWithoutFactsIsNeverMet, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.FallbackWithoutFactsIsNeverMet", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_FallbackWithoutFactsIsNeverMet::RunTest(const FString& Parameters)
{
	TArray<FEcoGoalDefinition> Goals;
	Goals.AddDefaulted_GetRef().Weight = 0.2f;
	const FEcoAgentState Rabbit = MakePlanningRabbit(Goals, FGameplayTagContainer());

	FEcoGoalEvaluation Evaluation;
	EcoGoals::Evaluate(Rabbit.Definitions.Goals, Rabbit.Definitions.Needs, Rabbit, FEcoGoalMemory(), FEcoGoalSelectionSettings(), 0.0, Evaluation);

	TestFalse(TEXT("A goal that requires no facts is never met"), Evaluation.Ranked[0].bIsMet);
	TestNearlyEqual(TEXT("So a fallback keeps its weight as its score"), Evaluation.Ranked[0].Score, 0.2f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_FallbackOnlyCreatureAlwaysHasAGoal, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.FallbackOnlyCreatureAlwaysHasAGoal", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_FallbackOnlyCreatureAlwaysHasAGoal::RunTest(const FString& Parameters)
{
	TArray<FEcoGoalDefinition> Goals;
	Goals.AddDefaulted_GetRef().Weight = 0.2f;
	FEcoAgentState Rabbit = MakePlanningRabbit(Goals, FGameplayTagContainer());

	bool bAlwaysHasGoal = true;
	for (double Now = 0.0; Now < 5.0; Now += 1.0)
	{
		EcoGoals::UpdateIfDue(Rabbit, Now);
		bAlwaysHasGoal = bAlwaysHasGoal && Rabbit.GoalMemory.CurrentGoal == 0;
	}

	TestTrue(TEXT("A creature whose only goal is a fallback pursues it at every re-score"), bAlwaysHasGoal);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoGoalSelectionTest_NoPlanMemoryComparesOnlyWhatTheGoalCanUse, EcoSimTests::FTestBase, "EcoSim.Goals.Selection.NoPlanMemoryComparesOnlyWhatTheGoalCanUse", EcoSimTests::TestFlags)

bool FEcoGoalSelectionTest_NoPlanMemoryComparesOnlyWhatTheGoalCanUse::RunTest(const FString& Parameters)
{
	// The goal can use action 0 and depends on fact 0; action 1 and fact 1 are other goals'.
	FEcoGoalMeans Means;
	Means.Actions = { true, false };
	Means.Facts.Set(0, true);
	const FEcoWorldState NoFacts;
	const TArray<bool> NoneLeftOut = { false, false };
	const TArray<float> Costs = { 1.f, 1.f };
	const auto Remembers = [&](const EEcoPlanSearchStatus Status, const FEcoWorldState& Facts, const TArray<bool>& LeftOutActions, const TArray<float>& NewCosts)
	{
		FEcoGoalMemory Memory;
		Memory.RecordNoPlan(0, NoFacts, NoneLeftOut, Costs, Status);
		return Memory.FindNoPlan(0, Means, Facts, LeftOutActions, NewCosts) == TOptional(Status);
	};

	FEcoWorldState OwnFact;
	OwnFact.Set(0, true);
	FEcoWorldState OtherFact;
	OtherFact.Set(1, true);
	TestTrue(TEXT("With nothing changed, the goal still has no plan"), Remembers(EEcoPlanSearchStatus::NoPlan, NoFacts, NoneLeftOut, Costs));
	TestFalse(TEXT("A fact it depends on may give it one"), Remembers(EEcoPlanSearchStatus::NoPlan, OwnFact, NoneLeftOut, Costs));
	TestTrue(TEXT("Any other fact cannot"), Remembers(EEcoPlanSearchStatus::NoPlan, OtherFact, NoneLeftOut, Costs));
	TestFalse(TEXT("Nor is it remembered once an action it can use gains or loses its target"), Remembers(EEcoPlanSearchStatus::NoPlan, NoFacts, { true, false }, Costs));
	TestTrue(TEXT("Another action's target changes nothing"), Remembers(EEcoPlanSearchStatus::NoPlan, NoFacts, { false, true }, Costs));

	TestTrue(TEXT("No cost gives a plan to a goal that has none"), Remembers(EEcoPlanSearchStatus::NoPlan, NoFacts, NoneLeftOut, { 2.f, 1.f }));
	TestFalse(TEXT("After a search that ran out of nodes, the cost of an action it can use may"), Remembers(EEcoPlanSearchStatus::NodeLimit, NoFacts, NoneLeftOut, { 2.f, 1.f }));
	TestTrue(TEXT("But not the cost of another"), Remembers(EEcoPlanSearchStatus::NodeLimit, NoFacts, NoneLeftOut, { 1.f, 2.f }));
	return true;
}

#endif
