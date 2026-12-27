// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoFakeLocomotion.h"
#include "EcoGoalSelection.h"
#include "EcoNeedState.h"
#include "EcoPlanExecution.h"
#include "EcoPlanTypes.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "GameplayTagsManager.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Tests/EnsureScope.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Hydrated, "Fact.Test.Execution.Hydrated");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Never, "Fact.Test.Execution.Never");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Thirsty, "Fact.Test.Execution.Thirsty");

	/** A test action that finishes after TicksToFinish ticks and records its calls in Calls. With bFails, it fails. */
	TInstancedStruct<FEcoAction> MakeTestAction(FEcoTestActionCalls& Calls, const int32 TicksToFinish, const bool bFails = false)
	{
		FEcoTestAction Action;
		Action.TicksToFinish = TicksToFinish;
		Action.bFails = bFails;
		Action.Calls = &Calls;
		// The type must be named: with a non-const argument, Make(Action) would slice it to FEcoAction.
		return TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action);
	}

	/** An agent with Actions and one goal, whose plan runs every action in order. */
	FEcoAgentState MakeCreatureFollowingPlan(TArray<TInstancedStruct<FEcoAction>> Actions)
	{
		FEcoAgentState Rabbit;
		Rabbit.Definitions.Actions = MoveTemp(Actions);
		Rabbit.Definitions.Goals.AddDefaulted();
		Rabbit.Planning.Build(Rabbit.Definitions);
		Rabbit.NextEvaluationTime = 100.0;

		FEcoPlanActionIndices Plan;
		for (int32 Index = 0; Index < Rabbit.Definitions.Actions.Num(); ++Index)
		{
			Plan.Add(Index);
		}

		Rabbit.RunningPlan = { .Goal = 0, .Cursor = FEcoPlanCursor(Plan) };
		return Rabbit;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_RunsActionsInOrder, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.RunsActionsInOrder", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_RunsActionsInOrder::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls First;
	FEcoTestActionCalls Second;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(First, 1), MakeTestAction(Second, 1) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
	TestEqual(TEXT("The first frame starts the first action"), First.Starts, 1);
	TestEqual(TEXT("A started action is not ticked in the frame it starts"), First.Ticks, 0);
	TestEqual(TEXT("The second action waits its turn"), Second.Starts, 0);

	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);
	TestEqual(TEXT("The first action finishes on its tick and ends once"), First.Ends, 1);
	TestTrue(TEXT("It ended as a success"), First.LastEnd == EEcoActionEnd::Succeeded);
	TestEqual(TEXT("The next action starts in the same frame"), Second.Starts, 1);
	TestEqual(TEXT("The cursor is on the second step"), Rabbit.RunningPlan.Cursor.GetStep(), 1);

	EcoPlanExecution::Tick(Rabbit, 3.0, 0.1f, nullptr, nullptr);
	TestEqual(TEXT("The second action ends once"), Second.Ends, 1);
	TestTrue(TEXT("The plan completes"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed);
	TestEqual(TEXT("A completed plan asks for a goal re-score now"), Rabbit.NextEvaluationTime, 3.0);

	Rabbit.NextEvaluationTime = 10.0;
	EcoPlanExecution::Tick(Rabbit, 4.0, 0.1f, nullptr, nullptr);
	TestEqual(TEXT("Nothing runs after the plan completes"), First.Starts + First.Ticks + Second.Starts + Second.Ticks, 1 + 1 + 1 + 1);
	TestEqual(TEXT("And the re-score is asked for once, not on every later frame"), Rabbit.NextEvaluationTime, 10.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_InstantActionsChainInOneFrame, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.InstantActionsChainInOneFrame", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_InstantActionsChainInOneFrame::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls First;
	FEcoTestActionCalls Second;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(First, 0), MakeTestAction(Second, 0) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);

	TestTrue(TEXT("Actions that finish as they start all run in one frame"), First.Ends == 1 && Second.Ends == 1);
	TestTrue(TEXT("So the plan completes in that frame"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_SuccessAppliesEffects, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.SuccessAppliesEffects", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_SuccessAppliesEffects::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	TInstancedStruct<FEcoAction> Drink = MakeTestAction(Calls, 1);
	Drink.GetMutable().EffectsTrue.AddTag(TAG_ExecutionTest_Hydrated);
	Drink.GetMutable().EffectsFalse.AddTag(TAG_ExecutionTest_Thirsty);
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ Drink });

	const FEcoFactId Hydrated = Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated);
	const FEcoFactId Thirsty = Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Thirsty);
	Rabbit.Planning.Facts.Set(Thirsty, true);

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
	TestTrue(TEXT("Starting an action changes no fact: only success does"), Rabbit.Planning.Facts.Get(Thirsty) && !Rabbit.Planning.Facts.Get(Hydrated));

	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);
	TestTrue(TEXT("Success makes its true effects true"), Rabbit.Planning.Facts.Get(Hydrated));
	TestFalse(TEXT("And its false effects false"), Rabbit.Planning.Facts.Get(Thirsty));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_FactInBothEffectsEndsTrue, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.FactInBothEffectsEndsTrue", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_FactInBothEffectsEndsTrue::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	TInstancedStruct<FEcoAction> Refill = MakeTestAction(Calls, 0);
	Refill.GetMutable().EffectsTrue.AddTag(TAG_ExecutionTest_Hydrated);
	Refill.GetMutable().EffectsFalse.AddTag(TAG_ExecutionTest_Hydrated);

	AddExpectedMessagePlain(TEXT("makes Fact.Test.Execution.Hydrated both true and false"), ELogVerbosity::Warning);
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ Refill });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);

	TestTrue(TEXT("A fact in both effects ends up true, as the planner assumes"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_FailureDiscouragesGoal, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.FailureDiscouragesGoal", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_FailureDiscouragesGoal::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Failing;
	FEcoTestActionCalls Never;
	TInstancedStruct<FEcoAction> Drink = MakeTestAction(Failing, 1, true);
	Drink.GetMutable().EffectsTrue.AddTag(TAG_ExecutionTest_Hydrated);
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(Never, 1), Drink });
	// The plan starts with the second action of the list, so an action's place in the plan is never its index.
	Rabbit.RunningPlan.Cursor = FEcoPlanCursor(FEcoPlanActionIndices{ 1, 0 });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);

	TestEqual(TEXT("The failed action ends once"), Failing.Ends, 1);
	TestTrue(TEXT("It ended as a failure"), Failing.LastEnd == EEcoActionEnd::Failed);
	TestTrue(TEXT("The plan fails"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
	TestEqual(TEXT("The failure's reason is kept for the debugger"), Rabbit.GoalMemory.LastPlanFailure.Reason, FName(TEXT("TestFailure")));
	TestTrue(TEXT("With the goal and action that failed, and when"), Rabbit.GoalMemory.LastPlanFailure.Goal == 0 && Rabbit.GoalMemory.LastPlanFailure.Action == 1 && Rabbit.GoalMemory.LastPlanFailure.Time == 2.0);
	TestTrue(TEXT("The action is remembered as one that failed"), Rabbit.FailedActions.Num() == 1 && Rabbit.FailedActions[0].Action == 1);
	TestFalse(TEXT("A failed action applies no effects"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	TestEqual(TEXT("The goal it served is discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 2.0, Rabbit.Definitions.GoalSelection), Rabbit.Definitions.GoalSelection.FailureDiscouragement);
	TestEqual(TEXT("And the creature re-scores its goals now"), Rabbit.NextEvaluationTime, 2.0);

	EcoPlanExecution::Tick(Rabbit, 3.0, 0.1f, nullptr, nullptr);
	TestEqual(TEXT("The rest of a failed plan never runs"), Never.Starts, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_InstanceDataOnlyWhileRunning, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.InstanceDataOnlyWhileRunning", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_InstanceDataOnlyWhileRunning::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(Calls, 2) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
	TestTrue(TEXT("A started action gets the instance data it declares"), Rabbit.RunningPlan.InstanceData.GetScriptStruct() == FEcoTestActionInstanceData::StaticStruct());

	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 3.0, 0.1f, nullptr, nullptr);
	TestEqual(TEXT("Its instance data survives between ticks: it finished after its second tick"), Calls.Ticks, 2);
	TestTrue(TEXT("End still sees the instance data, to release what the action claimed"), Calls.bHadInstanceDataAtEnd);
	TestFalse(TEXT("After End the instance data is gone"), Rabbit.RunningPlan.InstanceData.IsValid());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_MissingActionFailsPlan, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.MissingActionFailsPlan", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_MissingActionFailsPlan::RunTest(const FString& Parameters)
{
	// The warnings are logged every time, so they are counted.
	// The ensure fires once per session, so it is only silenced.
	AddExpectedMessagePlain(TEXT("a plan reached action slot 0, which is empty or missing"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("a plan reached action slot 3, which is empty or missing"), ELogVerbosity::Warning);
	const FEnsureScope MissingSlot([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("which is empty or missing")) != nullptr; });

	{
		// Building the agent also warns about the empty entry.
		AddExpectedMessagePlain(TEXT("action 0 in the list is empty"), ELogVerbosity::Warning);
		FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ TInstancedStruct<FEcoAction>() });
		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
		TestTrue(TEXT("A plan that reaches an empty action slot fails"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
		TestEqual(TEXT("The slot is remembered, so its goal's other ways come first"), Rabbit.FailedActions.Num(), 1);
		TestEqual(TEXT("With a reason the debugger can show"), Rabbit.GoalMemory.LastPlanFailure.Reason, FName(TEXT("MissingAction")));
	}

	{
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(Calls, 1) });
		Rabbit.RunningPlan.Cursor = FEcoPlanCursor(FEcoPlanActionIndices{ 3 });
		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
		TestTrue(TEXT("A plan that names an action the agent does not have fails instead of reading past the array"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
		TestEqual(TEXT("With the same reason"), Rabbit.GoalMemory.LastPlanFailure.Reason, FName(TEXT("MissingAction")));
		TestEqual(TEXT("And the agent's one action never runs"), Calls.Starts, 0);
	}

	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Hunger, "Need.Test.Execution.Hunger");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Thirst, "Need.Test.Execution.Thirst");

	/**
	 * An agent whose thirst stays at Thirst and whose plan is one Drink, which succeeds on its first tick
	 * and makes Hydrated true. Hydrated is the satisfied fact of thirst, with a threshold of 0.5, and starts false.
	 * Thirst is its second need. The first one is on the other side of the threshold,
	 * so the test notices if the wrong one is read.
	 */
	FEcoAgentState MakeCreatureDrinking(FEcoTestActionCalls& Calls, const float Thirst)
	{
		TInstancedStruct<FEcoAction> Drink = MakeTestAction(Calls, 1);
		Drink.GetMutable().Label = TEXT("Drink");
		Drink.GetMutable().EffectsTrue.AddTag(TAG_ExecutionTest_Hydrated);
		FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ Drink });

		FEcoNeedDefinition& HungerNeed = Rabbit.Definitions.Needs.AddDefaulted_GetRef();
		HungerNeed.Tag = TAG_ExecutionTest_Hunger;
		HungerNeed.StartingValue = Thirst < 0.5f ? 0.9f : 0.1f;
		Rabbit.Needs.Add({ HungerNeed.Tag, HungerNeed.MakeState(0.0) });

		FEcoNeedDefinition& ThirstNeed = Rabbit.Definitions.Needs.AddDefaulted_GetRef();
		ThirstNeed.Tag = TAG_ExecutionTest_Thirst;
		ThirstNeed.StartingValue = Thirst;
		ThirstNeed.SatisfiedFact = TAG_ExecutionTest_Hydrated;
		ThirstNeed.SatisfiedThreshold = 0.5f;
		Rabbit.Needs.Add({ ThirstNeed.Tag, FEcoNeedState(Thirst, 0.f, 0.0) });

		// Built again so that it knows the need's satisfied fact. The running plan is kept.
		Rabbit.Planning.Build(Rabbit.Definitions);
		Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated), false);
		return Rabbit;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ActionMustBringNeedBelowThreshold, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ActionMustBringNeedBelowThreshold", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ActionMustBringNeedBelowThreshold::RunTest(const FString& Parameters)
{
	{
		FEcoTestActionCalls Calls;
		// A need exactly at the threshold still counts as high.
		FEcoAgentState Rabbit = MakeCreatureDrinking(Calls, 0.5f);
		AddExpectedMessagePlain(TEXT("so it counts as failed"), ELogVerbosity::Warning);

		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
		EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);

		TestTrue(TEXT("A Drink that leaves thirst at its threshold ends as a failure"), Calls.LastEnd == EEcoActionEnd::Failed);
		TestTrue(TEXT("And is remembered as one"), Rabbit.FailedActions.Num() == 1 && Rabbit.FailedActions[0].Reason == TEXT("NeedNotRelieved"));
		TestTrue(TEXT("The plan fails"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
		TestEqual(TEXT("With a reason the debugger can show"), Rabbit.GoalMemory.LastPlanFailure.Reason, FName(TEXT("NeedNotRelieved")));
		TestFalse(TEXT("Hydrated stays false, so the next update has nothing to undo"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
		TestEqual(TEXT("The goal is discouraged, so the agent does not plan Drink again at once"), Rabbit.GoalMemory.GetDiscouragement(0, 2.0, Rabbit.Definitions.GoalSelection), Rabbit.Definitions.GoalSelection.FailureDiscouragement);
	}

	{
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakeCreatureDrinking(Calls, 0.2f);

		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
		EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);

		TestTrue(TEXT("A Drink that finishes with thirst below its threshold succeeds"), Calls.LastEnd == EEcoActionEnd::Succeeded);
		TestTrue(TEXT("The plan completes"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed);
		TestTrue(TEXT("And Hydrated is true"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	}

	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Fed, "Fact.Test.Execution.Fed");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_KnowsFood, "Fact.Test.Execution.KnowsFood");

	/** A goal that requires Fact, with this Weight. It has no need, so its urgency is 1. */
	FEcoGoalDefinition MakeGoal(const FGameplayTag Fact, const float Weight)
	{
		FEcoGoalDefinition Goal;
		Goal.RequiredFacts.AddTag(Fact);
		Goal.Weight = Weight;
		return Goal;
	}

	/** A test action that makes Fact true after TicksToFinish ticks. With bFails, it fails instead. */
	TInstancedStruct<FEcoAction> MakeActionMaking(FEcoTestActionCalls& Calls, const FGameplayTag Fact, const int32 TicksToFinish, const bool bFails = false)
	{
		TInstancedStruct<FEcoAction> Action = MakeTestAction(Calls, TicksToFinish, bFails);
		Action.GetMutable().EffectsTrue.AddTag(Fact);
		return Action;
	}

	/** An agent with Goals and Actions, whose goals are scored and ranked at time 0. */
	FEcoAgentState MakeCreatureChoosingGoal(TArray<FEcoGoalDefinition> Goals, TArray<TInstancedStruct<FEcoAction>> Actions, const FGameplayTagContainer& StartingFacts = FGameplayTagContainer())
	{
		FEcoAgentState Rabbit;
		Rabbit.Definitions.Actions = MoveTemp(Actions);
		Rabbit.Definitions.Goals = MoveTemp(Goals);
		Rabbit.Definitions.StartingFacts = StartingFacts;
		Rabbit.Planning.Build(Rabbit.Definitions);
		EcoGoals::UpdateIfDue(Rabbit, 0.0);
		return Rabbit;
	}

	/** How planning for Goal ended at the agent's last re-score; unset if it was not planned. */
	TOptional<EEcoPlanSearchStatus> GetPlanStatus(const FEcoAgentState& State, const int32 Goal)
	{
		const FEcoGoalScore* const Score = State.LastEvaluation.Ranked.FindByPredicate([Goal](const FEcoGoalScore& Entry) { return Entry.Goal == Goal; });
		return Score ? Score->PlanStatus : TOptional<EEcoPlanSearchStatus>();
	}

	/** Why Goal was not searched at the agent's last re-score; None if it was searched or not reached. */
	EEcoGoalSkip GetSkip(const FEcoAgentState& State, const int32 Goal)
	{
		const FEcoGoalScore* const Score = State.LastEvaluation.Ranked.FindByPredicate([Goal](const FEcoGoalScore& Entry) { return Entry.Goal == Goal; });
		return Score ? Score->Skip : EEcoGoalSkip::None;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_GoalWithoutPlanFallsThrough, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.GoalWithoutPlanFallsThrough", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_GoalWithoutPlanFallsThrough::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 2.f), MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Calls, TAG_ExecutionTest_Hydrated, 1) });
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);

	TestEqual(TEXT("Nothing makes Fed true, so the creature follows a plan for the next-ranked goal"), Rabbit.RunningPlan.Goal, 1);
	TestTrue(TEXT("That plan is running"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Running);
	TestEqual(TEXT("And that goal is the one the creature pursues, so it gets the inertia bonus"), Rabbit.GoalMemory.CurrentGoal, 1);
	TestEqual(TEXT("Having no plan is not a failure: the goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 0.0, Rabbit.Definitions.GoalSelection), 1.f);
	TestTrue(TEXT("Searched now, not skipped"), GetSkip(Rabbit, 0) == EEcoGoalSkip::None);
	TestTrue(TEXT("The debugger can tell it had no plan"), GetPlanStatus(Rabbit, 0) == TOptional(EEcoPlanSearchStatus::NoPlan));
	TestTrue(TEXT("And that the next goal had one"), GetPlanStatus(Rabbit, 1) == TOptional(EEcoPlanSearchStatus::Found));
	return true;
}

namespace
{
	/** An action that makes Fact true and costs Cost. */
	TInstancedStruct<FEcoAction> MakeActionCosting(FEcoTestActionCalls& Calls, const FGameplayTag Fact, const float Cost)
	{
		TInstancedStruct<FEcoAction> Action = MakeActionMaking(Calls, Fact, 1);
		Action.GetMutable().Cost = Cost;
		return Action;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ANearTieGoesToTheCheaperPlan, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ANearTieGoesToTheCheaperPlan", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ANearTieGoesToTheCheaperPlan::RunTest(const FString& Parameters)
{
	// Follows the first plan of an agent whose goal 0 scores 1 and whose goal 1 scores SecondScore.
	FEcoTestActionCalls Calls;
	FEcoPlanScratch Scratch;
	const auto Choose = [&Calls, &Scratch](const float SecondScore, const float FirstCost, const float SecondCost, const float Margin)
	{
		FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f), MakeGoal(TAG_ExecutionTest_Hydrated, SecondScore) },
			{ MakeActionCosting(Calls, TAG_ExecutionTest_Fed, FirstCost), MakeActionCosting(Calls, TAG_ExecutionTest_Hydrated, SecondCost) });
		Rabbit.Definitions.GoalSelection.NearTieMargin = Margin;

		// Goals without a need are all equally urgent, so this shows whose urgency the plan holds.
		Rabbit.LastEvaluation.Ranked[1].Urgency = 0.5f;
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
		return Rabbit;
	};
	const float Default = FEcoGoalSelectionSettings().NearTieMargin;

	FEcoAgentState Rabbit = Choose(0.95f, 5.f, 1.f, Default);
	TestTrue(TEXT("Scoring almost the same, the goal with the cheaper plan is followed"), Rabbit.RunningPlan.Goal == 1 && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1);
	TestEqual(TEXT("It is the one the agent pursues"), Rabbit.GoalMemory.CurrentGoal, 1);
	TestEqual(TEXT("Its own urgency is held"), Rabbit.RunningPlan.HeldUrgency, 0.5f);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);
	TestEqual(TEXT("And its inertia keeps it at the next re-score"), Rabbit.RunningPlan.Goal, 1);
	const auto HasTiedGoal = [](const FEcoAgentState& State, const int32 Goal, const float Cost, const EEcoTieLoss Loss)
	{
		const TArray<FEcoTiedGoal>& Tied = State.RunningPlan.TiedGoals;
		return Tied.Num() == 1 && Tied[0].Goal == Goal && Tied[0].Cost == Cost && Tied[0].Loss == Loss;
	};
	TestTrue(TEXT("While it goes on, the debugger can tell which goal it tied with, what that one's plan cost and why it lost"), HasTiedGoal(Rabbit, 0, 5.f, EEcoTieLoss::CostsMore));
	Rabbit.LastEvaluation.Ranked = { { .Goal = 0, .Score = 5.f } };
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 2.0, nullptr, nullptr);
	TestTrue(TEXT("A new plan that tied with none does not keep the old one's"), Rabbit.RunningPlan.Goal == 0 && Rabbit.RunningPlan.TiedGoals.IsEmpty());

	FEcoAgentState BestWins = Choose(0.95f, 1.f, 5.f, Default);
	TestEqual(TEXT("The best goal is followed when its plan is the cheaper one"), BestWins.RunningPlan.Goal, 0);
	TestTrue(TEXT("The debugger can tell that this was a tie too"), HasTiedGoal(BestWins, 1, 5.f, EEcoTieLoss::CostsMore));
	EcoPlanExecution::Abort(BestWins, 0.0, nullptr);
	TestTrue(TEXT("Until the plan is dropped"), BestWins.RunningPlan.TiedGoals.IsEmpty());
	const FEcoAgentState SameCost = Choose(0.95f, 1.f, 1.f, Default);
	TestTrue(TEXT("And when both cost the same, as the other ranks lower"), SameCost.RunningPlan.Goal == 0 && HasTiedGoal(SameCost, 1, 1.f, EEcoTieLoss::RanksLower));

	const FEcoAgentState Behind = Choose(0.85f, 5.f, 1.f, Default);
	TestEqual(TEXT("A goal clearly ahead is followed whatever it costs"), Behind.RunningPlan.Goal, 0);
	TestFalse(TEXT("And the other is not even planned"), GetPlanStatus(Behind, 1).IsSet());
	TestEqual(TEXT("A wider margin ties them"), Choose(0.85f, 5.f, 1.f, 0.18f).RunningPlan.Goal, 1);
	TestEqual(TEXT("A margin of 0 compares nothing, even between equal scores"), Choose(1.f, 5.f, 1.f, 0.f).RunningPlan.Goal, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_TiesAreMeasuredFromTheBestGoalWithAPlan, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.TiesAreMeasuredFromTheBestGoalWithAPlan", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_TiesAreMeasuredFromTheBestGoalWithAPlan::RunTest(const FString& Parameters)
{
	// Nothing makes Never or Thirsty true. The last goal scores within a tenth of the second, but not of the first.
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal(
		{ MakeGoal(TAG_ExecutionTest_Never, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 0.92f), MakeGoal(TAG_ExecutionTest_Thirsty, 0.9f), MakeGoal(TAG_ExecutionTest_Hydrated, 0.85f) },
		{ MakeActionCosting(Calls, TAG_ExecutionTest_Fed, 5.f), MakeActionCosting(Calls, TAG_ExecutionTest_Hydrated, 1.f) });
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);

	TestTrue(TEXT("Neither the best goal nor a tied one has to have a plan"), GetPlanStatus(Rabbit, 0) == TOptional(EEcoPlanSearchStatus::NoPlan) && GetPlanStatus(Rabbit, 2) == TOptional(EEcoPlanSearchStatus::NoPlan));
	TestEqual(TEXT("The goal tied with the best one that has a plan is followed"), Rabbit.RunningPlan.Goal, 3);

	// Each goal scores within a tenth of the one before it, and has a cheaper plan.
	FEcoAgentState InARow = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Never, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 0.92f), MakeGoal(TAG_ExecutionTest_Hydrated, 0.84f) },
		{ MakeActionCosting(Calls, TAG_ExecutionTest_Never, 5.f), MakeActionCosting(Calls, TAG_ExecutionTest_Fed, 4.f), MakeActionCosting(Calls, TAG_ExecutionTest_Hydrated, 1.f) });
	FEcoAgentState AllTied = InARow;
	EcoPlanExecution::UpdatePlan(InARow, Scratch, 0.0, nullptr, nullptr);
	TestEqual(TEXT("A goal that ties only with a tied one is not"), InARow.RunningPlan.Goal, 1);

	AllTied.Definitions.GoalSelection.NearTieMargin = 0.18f;
	EcoPlanExecution::UpdatePlan(AllTied, Scratch, 0.0, nullptr, nullptr);
	const TArray<FEcoTiedGoal>& Tied = AllTied.RunningPlan.TiedGoals;
	TestTrue(TEXT("Of three tied goals, the debugger can tell both that lost, the best first"),
		AllTied.RunningPlan.Goal == 2 && Tied.Num() == 2 && Tied[0].Goal == 0 && Tied[0].Cost == 5.f && Tied[1].Goal == 1 && Tied[1].Cost == 4.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AnAgentLeavingItsPlanComparesTheGoalsAboveIt, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AnAgentLeavingItsPlanComparesTheGoalsAboveIt", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AnAgentLeavingItsPlanComparesTheGoalsAboveIt::RunTest(const FString& Parameters)
{
	// The agent rests until two other goals become urgent, at 2 and 1.9. They tie, and the second's plan is cheaper.
	FEcoTestActionCalls Calls;
	FEcoPlanScratch Scratch;
	const auto Interrupt = [&Calls, &Scratch](const float RestWeight, const bool bRestIsMet)
	{
		FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 2.f), MakeGoal(TAG_ExecutionTest_Hydrated, 1.9f), MakeGoal(TAG_ExecutionTest_Never, RestWeight) },
			{ MakeActionCosting(Calls, TAG_ExecutionTest_Fed, 5.f), MakeActionCosting(Calls, TAG_ExecutionTest_Hydrated, 1.f), MakeActionMaking(Calls, TAG_ExecutionTest_Never, 10) },
			FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{ TAG_ExecutionTest_Fed, TAG_ExecutionTest_Hydrated }));
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
		EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);

		const FEcoFactRegistry& Registry = Rabbit.Planning.Registry;
		Rabbit.Planning.Facts.Set(Registry.Find(TAG_ExecutionTest_Fed), false);
		Rabbit.Planning.Facts.Set(Registry.Find(TAG_ExecutionTest_Hydrated), false);
		Rabbit.Planning.Facts.Set(Registry.Find(TAG_ExecutionTest_Never), bRestIsMet);
		EcoGoals::UpdateIfDue(Rabbit, 1.0);
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);
		return Rabbit;
	};

	TestEqual(TEXT("Leaving its plan for a better goal, the agent takes the cheaper of the tied ones"), Interrupt(0.2f, false).RunningPlan.Goal, 1);

	// With its inertia, the running plan's goal scores 1.95, which is between the two.
	const FEcoAgentState Between = Interrupt(1.56f, false);
	TestEqual(TEXT("A goal below the running plan's does not take its place, though it ties with the best"), Between.RunningPlan.Goal, 0);
	TestFalse(TEXT("And is not even planned"), GetPlanStatus(Between, 1).IsSet());
	TestEqual(TEXT("Once the plan's goal is met, it holds back no other"), Interrupt(1.56f, true).RunningPlan.Goal, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_NoGoalWhenNoScoringGoalHasAPlan, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.NoGoalWhenNoScoringGoalHasAPlan", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_NoGoalWhenNoScoringGoalHasAPlan::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f), MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Calls, TAG_ExecutionTest_Hydrated, 1) }, FGameplayTagContainer(TAG_ExecutionTest_Hydrated));
	// Its last plan, which made Hydrated true, has finished.
	Rabbit.RunningPlan.Goal = 1;
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);

	TestEqual(TEXT("The only goal scoring above 0 has no plan, so the creature pursues no goal"), Rabbit.GoalMemory.CurrentGoal, INDEX_NONE);
	TestEqual(TEXT("It follows no plan"), Rabbit.RunningPlan.Goal, INDEX_NONE);
	TestTrue(TEXT("And runs nothing"), Rabbit.RunningPlan.Cursor.GetProgress() != EEcoPlanProgress::Running);
	TestEqual(TEXT("Having no plan is not a failure: the goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 0.0, Rabbit.Definitions.GoalSelection), 1.f);
	TestTrue(TEXT("The debugger can tell it had no plan"), GetPlanStatus(Rabbit, 0) == TOptional(EEcoPlanSearchStatus::NoPlan));
	TestEqual(TEXT("Both goals were scored"), Rabbit.LastEvaluation.Ranked.Num(), 2);
	TestFalse(TEXT("The met goal below it scores 0, so it is never planned"), GetPlanStatus(Rabbit, 1).IsSet());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_EmptyPlanCountsAsMet, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.EmptyPlanCountsAsMet", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_EmptyPlanCountsAsMet::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	FEcoGoalDefinition Fallback;
	Fallback.Weight = 0.2f;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ Fallback }, { MakeActionMaking(Calls, TAG_ExecutionTest_Hydrated, 1) });
	const double NextEvaluationTime = Rabbit.NextEvaluationTime;
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);

	TestEqual(TEXT("A fallback with nothing to do is still the creature's goal"), Rabbit.GoalMemory.CurrentGoal, 0);
	TestEqual(TEXT("Its plan serves that goal"), Rabbit.RunningPlan.Goal, 0);
	TestTrue(TEXT("The plan is empty, so it has already completed"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed);
	TestEqual(TEXT("No action runs"), Calls.Starts, 0);
	TestEqual(TEXT("It is not a failure: the goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 0.0, Rabbit.Definitions.GoalSelection), 1.f);
	TestEqual(TEXT("And no re-score is asked for, so the creature waits for its timer instead of re-planning every frame"), Rabbit.NextEvaluationTime, NextEvaluationTime);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_RunningPlanKeptWhileItsGoalLeads, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.RunningPlanKeptWhileItsGoalLeads", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_RunningPlanKeptWhileItsGoalLeads::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);

	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);

	TestTrue(TEXT("The goal still leads, so its running Drink is neither ended nor restarted"), Drink.Starts == 1 && Drink.Ends == 0);
	TestTrue(TEXT("The plan keeps running"), Rabbit.RunningPlan.Goal == 0 && Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Running);
	TestFalse(TEXT("And the goal is not planned again"), GetPlanStatus(Rabbit, 0).IsSet());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_BetterGoalAbortsRunningAction, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.BetterGoalAbortsRunningAction", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_BetterGoalAbortsRunningAction::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 2.f) },
		{ MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10), MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 10) }, FGameplayTagContainer(TAG_ExecutionTest_Fed));
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Fed), false);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);

	TestEqual(TEXT("Fed turned false, so the better-ranked Eat goal has a plan and the running Drink ends once"), Drink.Ends, 1);
	TestTrue(TEXT("As aborted"), Drink.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("While its instance data still existed"), Drink.bHadInstanceDataAtEnd);
	TestFalse(TEXT("Then the data is dropped"), Rabbit.RunningPlan.InstanceData.IsValid());
	TestEqual(TEXT("The creature follows the Eat goal's plan"), Rabbit.RunningPlan.Goal, 1);
	TestFalse(TEXT("Whose first action has not started yet"), Rabbit.RunningPlan.bActionStarted);
	TestEqual(TEXT("An abort is not a failure: the Drink goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 1.0, Rabbit.Definitions.GoalSelection), 1.f);

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
	TestEqual(TEXT("The next tick starts Eat"), Eat.Starts, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_GoalWithoutPlanDoesNotInterrupt, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.GoalWithoutPlanDoesNotInterrupt", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_GoalWithoutPlanDoesNotInterrupt::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 20.f) }, { MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);

	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);

	TestTrue(TEXT("The Fed goal ranks first"), Rabbit.LastEvaluation.Ranked[0].Goal == 1);
	TestTrue(TEXT("Its facts have not changed, so it still has no plan"), GetPlanStatus(Rabbit, 1) == TOptional(EEcoPlanSearchStatus::NoPlan));
	TestTrue(TEXT("Remembered, not searched again: the debugger can tell"), GetSkip(Rabbit, 1) == EEcoGoalSkip::NothingChanged);
	TestTrue(TEXT("So the running Drink is neither ended nor restarted"), Drink.Starts == 1 && Drink.Ends == 0);
	TestEqual(TEXT("And the Drink goal stays the one pursued"), Rabbit.GoalMemory.CurrentGoal, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_GoalWithoutPlanInterruptsOnceItsFactsChange, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.GoalWithoutPlanInterruptsOnceItsFactsChange", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_GoalWithoutPlanInterruptsOnceItsFactsChange::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	TInstancedStruct<FEcoAction> EatAction = MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 10);
	EatAction.GetMutable().PreconditionsTrue.AddTag(TAG_ExecutionTest_KnowsFood);
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 2.f) },
		{ MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10), MoveTemp(EatAction) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);
	TestEqual(TEXT("The rabbit knows no food, so the Fed goal has no plan and it drinks"), Rabbit.RunningPlan.Goal, 0);

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_KnowsFood), true);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);

	TestTrue(TEXT("It sees food while drinking, so the Fed goal is searched again and has a plan"), GetPlanStatus(Rabbit, 1) == TOptional(EEcoPlanSearchStatus::Found));
	TestTrue(TEXT("Which interrupts the Drink at once"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestEqual(TEXT("The creature follows the Fed goal's plan"), Rabbit.RunningPlan.Goal, 1);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Plant, "Target.Test.Execution.Plant");

	/** Like MakeActionMaking, for an action that needs a target of Kind and finishes after one tick. */
	TInstancedStruct<FEcoAction> MakeTargetedActionMaking(FEcoTestActionCalls& Calls, const FGameplayTag Fact, const FGameplayTag Kind)
	{
		TInstancedStruct<FEcoAction> Action = MakeActionMaking(Calls, Fact, 1);
		Action.GetMutable().TargetKinds = FGameplayTagContainer(Kind);
		return Action;
	}
}

namespace
{
	/** Handles that stand for targets in tests that set the selections by hand, without a target list. */
	const FEcoTargetHandle TestPond{ .Index = 0, .Generation = 1 };
	const FEcoTargetHandle TestClover{ .Index = 1, .Generation = 1 };
	const FEcoTargetHandle TestNearerClover{ .Index = 2, .Generation = 1 };
	const FEcoTargetHandle TestOtherPond{ .Index = 3, .Generation = 1 };
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ActionWithoutTargetIsLeftOut, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ActionWithoutTargetIsLeftOut", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ActionWithoutTargetIsLeftOut::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls EatClover;
	FEcoTestActionCalls Forage;
	TInstancedStruct<FEcoAction> ForageAction = MakeActionMaking(Forage, TAG_ExecutionTest_Fed, 1);
	ForageAction.GetMutable().Cost = 5.f;
	const auto MakeRabbit = [&]()
	{
		return MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f) }, { MakeTargetedActionMaking(EatClover, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Plant), ForageAction });
	};
	constexpr FEcoActionIndex EatCloverIndex = 0;
	constexpr FEcoActionIndex ForageIndex = 1;
	FEcoPlanScratch Scratch;

	FEcoAgentState NothingSelected = MakeRabbit();
	EcoPlanExecution::UpdatePlan(NothingSelected, Scratch, 0.0, nullptr, nullptr);
	TestEqual(TEXT("Before any selection, the action that needs a plant is left out, so the costlier forage is planned"), NothingSelected.RunningPlan.Cursor.GetCurrentAction(), ForageIndex);

	for (const EEcoTargetSelectionOutcome Outcome : { EEcoTargetSelectionOutcome::NoLocomotion, EEcoTargetSelectionOutcome::NoLocation, EEcoTargetSelectionOutcome::NoneOfKind,
		EEcoTargetSelectionOutcome::NoneInRange, EEcoTargetSelectionOutcome::NoneReachable, EEcoTargetSelectionOutcome::CannotTell })
	{
		FEcoAgentState NoneChosen = MakeRabbit();
		NoneChosen.TargetSelections = { { .Outcome = Outcome } };
		EcoPlanExecution::UpdatePlan(NoneChosen, Scratch, 0.0, nullptr, nullptr);
		TestEqual(FString::Printf(TEXT("Every outcome but Chosen leaves its action out (outcome %d)"), static_cast<int32>(Outcome)), NoneChosen.RunningPlan.Cursor.GetCurrentAction(), ForageIndex);
	}

	FEcoAgentState PlantChosen = MakeRabbit();
	PlantChosen.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestClover } };
	EcoPlanExecution::UpdatePlan(PlantChosen, Scratch, 0.0, nullptr, nullptr);
	TestEqual(TEXT("Once a plant is chosen, the cheaper action that needs it is planned"), PlantChosen.RunningPlan.Cursor.GetCurrentAction(), EatCloverIndex);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_TheChosenPlanKeepsItsOwnSearch, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.TheChosenPlanKeepsItsOwnSearch", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_TheChosenPlanKeepsItsOwnSearch::RunTest(const FString& Parameters)
{
	// The best goal is planned without its failed plant. The goal that ties with it is searched next, and costs more.
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f), MakeGoal(TAG_ExecutionTest_Hydrated, 0.95f) },
		{ MakeTargetedActionMaking(Calls, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Plant), MakeActionCosting(Calls, TAG_ExecutionTest_Fed, 2.f), MakeActionCosting(Calls, TAG_ExecutionTest_Hydrated, 5.f) });
	Rabbit.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestClover } };
	Rabbit.RecordFailedTarget(TestClover, 0, TEXT("TestFailure"), 0.0);
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);

	const FEcoRunningPlan& Plan = Rabbit.RunningPlan;
	TestTrue(TEXT("Both goals are planned, and the best one's plan costs less"), GetPlanStatus(Rabbit, 1) == TOptional(EEcoPlanSearchStatus::Found) && Plan.Goal == 0 && Plan.Cursor.GetCurrentAction() == 1);
	TestTrue(TEXT("The debugger can still say that the failed plant was left out of it"), Plan.LeftOutActions == TArray<bool>{ true, false, false } && Plan.FailedTargetActions == TArray<bool>{ true, false, false });
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Water, "Target.Test.Execution.Water");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_EachActionReadsItsOwnKind, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.EachActionReadsItsOwnKind", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_EachActionReadsItsOwnKind::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls EatClover;
	FEcoTestActionCalls Forage;
	TInstancedStruct<FEcoAction> ForageAction = MakeActionMaking(Forage, TAG_ExecutionTest_Fed, 1);
	ForageAction.GetMutable().Cost = 5.f;
	// The water action is first, so the water is set 0 and the plant is set 1.
	const auto MakeRabbit = [&]()
	{
		return MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f) }, { MakeTargetedActionMaking(Drink, TAG_ExecutionTest_Hydrated, TAG_ExecutionTest_Water),
			MakeTargetedActionMaking(EatClover, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Plant), ForageAction });
	};
	constexpr FEcoActionIndex EatCloverIndex = 1;
	constexpr FEcoActionIndex ForageIndex = 2;
	FEcoPlanScratch Scratch;

	FEcoAgentState OnlyWater = MakeRabbit();
	OnlyWater.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestPond }, { .Outcome = EEcoTargetSelectionOutcome::NoneInRange } };
	EcoPlanExecution::UpdatePlan(OnlyWater, Scratch, 0.0, nullptr, nullptr);
	TestEqual(TEXT("A chosen pond does not count for the plant action"), OnlyWater.RunningPlan.Cursor.GetCurrentAction(), ForageIndex);

	FEcoAgentState OnlyPlant = MakeRabbit();
	OnlyPlant.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::NoneInRange }, { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestClover } };
	EcoPlanExecution::UpdatePlan(OnlyPlant, Scratch, 0.0, nullptr, nullptr);
	TestEqual(TEXT("A chosen plant counts for the plant action, whatever the water reads"), OnlyPlant.RunningPlan.Cursor.GetCurrentAction(), EatCloverIndex);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_PlanKeepsTheTargetsItWasMadeWith, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.PlanKeepsTheTargetsItWasMadeWith", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_PlanKeepsTheTargetsItWasMadeWith::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls EatClover;
	// The water is set 0, which the plan for Fed does not use. The plant is set 1.
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f) },
		{ MakeTargetedActionMaking(Drink, TAG_ExecutionTest_Hydrated, TAG_ExecutionTest_Water), MakeTargetedActionMaking(EatClover, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Plant) });
	Rabbit.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestPond }, { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestClover } };
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	if (!TestEqual(TEXT("The plan holds one target per set"), Rabbit.RunningPlan.TargetHandles.Num(), 2))
	{
		return false;
	}

	TestFalse(TEXT("The water's set is not used by the plan, so it holds no target"), Rabbit.RunningPlan.TargetHandles[0].IsSet());
	TestTrue(TEXT("The plan holds the clover chosen when it was made"), Rabbit.RunningPlan.TargetHandles[1] == TestClover);

	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);
	Rabbit.TargetSelections[1].TargetHandle = TestNearerClover;
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);
	TestTrue(TEXT("A later selection does not move the running plan's target"), Rabbit.RunningPlan.TargetHandles[1] == TestClover);

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Fed), true);
	EcoGoals::UpdateIfDue(Rabbit, 2.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 2.0, nullptr, nullptr);
	TestEqual(TEXT("Fed became true another way, so the plan is dropped with its targets"), Rabbit.RunningPlan.TargetHandles.Num(), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ActionReadsItsOwnTarget, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ActionReadsItsOwnTarget", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ActionReadsItsOwnTarget::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Sniff;
	FEcoTestActionCalls EatClover;
	FEcoTargetHandle SniffRead = TestPond;
	FEcoTargetHandle EatRead;

	TInstancedStruct<FEcoAction> SniffAction = MakeActionMaking(Sniff, TAG_ExecutionTest_KnowsFood, 0);
	SniffAction.GetMutable<FEcoTestAction>().OnStart = [&SniffRead](FEcoActionContext& Context) { SniffRead = Context.TargetHandle; };
	TInstancedStruct<FEcoAction> EatAction = MakeTargetedActionMaking(EatClover, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Plant);
	EatAction.GetMutable().PreconditionsTrue.AddTag(TAG_ExecutionTest_KnowsFood);
	EatAction.GetMutable<FEcoTestAction>().OnStart = [&EatRead](FEcoActionContext& Context) { EatRead = Context.TargetHandle; };
	// Eat is first in the list, so the plan's steps run the actions in the other order: [1, 0].
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f) }, { EatAction, SniffAction });
	Rabbit.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestClover } };
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);

	TestTrue(TEXT("Both actions started in one frame"), Sniff.Starts == 1 && EatClover.Starts == 1);
	TestFalse(TEXT("An action with no target kinds reads no target"), SniffRead.IsSet());
	TestTrue(TEXT("An action reads the target of its own set"), EatRead == TestClover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AbortedActionEndsWithItsOwnTarget, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AbortedActionEndsWithItsOwnTarget", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AbortedActionEndsWithItsOwnTarget::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls EatClover;
	FEcoTargetHandle DrinkEndRead;

	TInstancedStruct<FEcoAction> DrinkAction = MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10);
	DrinkAction.GetMutable().TargetKinds = FGameplayTagContainer(TAG_ExecutionTest_Water);
	DrinkAction.GetMutable<FEcoTestAction>().OnEnd = [&DrinkEndRead](FEcoActionContext& Context) { DrinkEndRead = Context.TargetHandle; };
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 2.f) },
		{ DrinkAction, MakeTargetedActionMaking(EatClover, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Plant) }, FGameplayTagContainer(TAG_ExecutionTest_Fed));
	Rabbit.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestPond }, { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestClover } };
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);

	// A later selection finds another pond, but the running Drink keeps the one its plan was made with.
	Rabbit.TargetSelections[0].TargetHandle = TestOtherPond;
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Fed), false);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);

	TestTrue(TEXT("The Fed goal's plan aborts the running Drink"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("Its End still reads the pond of the plan it belonged to"), DrinkEndRead == TestPond);
	TestTrue(TEXT("Then the new plan holds the clover, and not the old plan's pond"), Rabbit.RunningPlan.TargetHandles.Num() == 2 && !Rabbit.RunningPlan.TargetHandles[0].IsSet() && Rabbit.RunningPlan.TargetHandles[1] == TestClover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_GoalWithoutPlanInterruptsOnceItsTargetIsChosen, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.GoalWithoutPlanInterruptsOnceItsTargetIsChosen", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_GoalWithoutPlanInterruptsOnceItsTargetIsChosen::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls EatClover;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 2.f) },
		{ MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10), MakeTargetedActionMaking(EatClover, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Plant) });
	Rabbit.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::NoneOfKind } };
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);
	TestEqual(TEXT("No plant is chosen, so the Fed goal has no plan and the rabbit drinks"), Rabbit.RunningPlan.Goal, 0);

	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);
	TestTrue(TEXT("With nothing changed, the Fed goal is not searched again"), GetSkip(Rabbit, 1) == EEcoGoalSkip::NothingChanged);

	// Its facts are the same. Only the selection changed.
	Rabbit.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestClover } };
	EcoGoals::UpdateIfDue(Rabbit, 2.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 2.0, nullptr, nullptr);

	TestTrue(TEXT("A plant is chosen while it drinks, so the Fed goal is searched again and has a plan"), GetPlanStatus(Rabbit, 1) == TOptional(EEcoPlanSearchStatus::Found));
	TestTrue(TEXT("Which interrupts the Drink at once"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestEqual(TEXT("The creature follows the Fed goal's plan"), Rabbit.RunningPlan.Goal, 1);
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Bush, "Target.Test.Execution.Bush");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_AtClover, "Fact.Test.Execution.AtClover");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_AtBush, "Fact.Test.Execution.AtBush");

	/** Makes Action cost 1 more for every 1000 cm to its target. */
	void AddTravelCost(TInstancedStruct<FEcoAction>& Action)
	{
		Action.GetMutable<FEcoTestAction>().ExtraCost = [](const FEcoActionCostContext& Context) { return static_cast<float>(Context.TargetDistance * 0.001); };
	}

	/** A selection that chose Target, at Distance in centimetres. */
	FEcoTargetSelection MakeChosen(const FEcoTargetHandle Target, const double Distance)
	{
		return { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = Target, .Distance = Distance };
	}

	/** True for the ensure that an extra cost below 0 raises. Tests silence it and check the warning instead. */
	bool IsNegativeExtraCostEnsure(const FEnsureHandlerArgs& Args)
	{
		return FCString::Strstr(Args.Message, TEXT("an extra cost cannot be below 0")) != nullptr;
	}

	/** The action indices of the two walks in MakeCreatureWithTwoFoods. */
	constexpr FEcoActionIndex GoToCloverIndex = 1;
	constexpr FEcoActionIndex GoToBushIndex = 3;

	/**
	 * A hungry agent with two ways to eat: a walk to the clover or to the bush, and then a meal there.
	 * It plans at once, with its targets at these distances in centimetres.
	 * Each walk costs 1, plus its travel cost if bTravelCosts. The clover's meal costs 1 and the bush's costs 2.
	 * The clover is set 0 and the bush is set 1. In the list, each meal comes before its walk.
	 */
	FEcoAgentState MakeCreatureWithTwoFoods(FEcoTestActionCalls& Calls, const bool bTravelCosts, const double CloverDistance, const double BushDistance)
	{
		TInstancedStruct<FEcoAction> EatClover = MakeTargetedActionMaking(Calls, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Plant);
		EatClover.GetMutable().PreconditionsTrue.AddTag(TAG_ExecutionTest_AtClover);
		TInstancedStruct<FEcoAction> GoToClover = MakeTargetedActionMaking(Calls, TAG_ExecutionTest_AtClover, TAG_ExecutionTest_Plant);
		TInstancedStruct<FEcoAction> EatBerries = MakeTargetedActionMaking(Calls, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Bush);
		EatBerries.GetMutable().PreconditionsTrue.AddTag(TAG_ExecutionTest_AtBush);
		EatBerries.GetMutable().Cost = 2.f;
		TInstancedStruct<FEcoAction> GoToBush = MakeTargetedActionMaking(Calls, TAG_ExecutionTest_AtBush, TAG_ExecutionTest_Bush);
		if (bTravelCosts)
		{
			AddTravelCost(GoToClover);
			AddTravelCost(GoToBush);
		}

		FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f) }, { EatClover, GoToClover, EatBerries, GoToBush });
		Rabbit.TargetSelections = { MakeChosen(TestClover, CloverDistance), MakeChosen(TestPond, BushDistance) };
		FEcoPlanScratch Scratch;
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
		return Rabbit;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ExtraCostChoosesBetweenPlansForOneGoal, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ExtraCostChoosesBetweenPlansForOneGoal", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ExtraCostChoosesBetweenPlansForOneGoal::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;

	// The clover costs 1 + 1.5 + 1 = 3.5 and the bush 1 + 1 + 2 = 4.
	const FEcoAgentState CloverNearEnough = MakeCreatureWithTwoFoods(Calls, true, 1500.0, 1000.0);
	TestEqual(TEXT("The clover is farther, but its longer walk costs less than the bush's dearer meal"), CloverNearEnough.RunningPlan.Cursor.GetCurrentAction(), GoToCloverIndex);

	// The clover costs 1 + 2.5 + 1 = 4.5 and the bush still 4.
	const FEcoAgentState CloverFar = MakeCreatureWithTwoFoods(Calls, true, 2500.0, 1000.0);
	TestEqual(TEXT("Farther still, the walk costs more than the dearer meal, so it walks to the bush"), CloverFar.RunningPlan.Cursor.GetCurrentAction(), GoToBushIndex);

	const FEcoAgentState NoTravelCosts = MakeCreatureWithTwoFoods(Calls, false, 100000.0, 0.0);
	TestEqual(TEXT("When no action adds to its cost the cheaper meal wins, however far"), NoTravelCosts.RunningPlan.Cursor.GetCurrentAction(), GoToCloverIndex);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_PlanKeepsWhatEveryActionCost, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.PlanKeepsWhatEveryActionCost", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_PlanKeepsWhatEveryActionCost::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	// In the order of the list: the clover's meal, 1, and its walk, 1 + 1.5; the bush's meal, 2, and its walk, 1 + 1.
	FEcoAgentState Rabbit = MakeCreatureWithTwoFoods(Calls, true, 1500.0, 1000.0);
	const TArray<float> Expected = { 1.f, 2.5f, 2.f, 2.f };
	TestTrue(TEXT("The plan holds what each action cost in the search, those it does not use included"), Rabbit.RunningPlan.ActionCosts == Expected);
	TestTrue(TEXT("And that none was left out"), Rabbit.RunningPlan.LeftOutActions == TArray<bool>({ false, false, false, false }));

	// The clover is now nearer. The bush is no longer chosen, so its two actions have no target.
	Rabbit.TargetSelections[0].Distance = 200.0;
	Rabbit.TargetSelections[1] = FEcoTargetSelection();
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);
	TestTrue(TEXT("A later re-score that keeps the plan keeps them, though the walk would cost less now"), Rabbit.RunningPlan.ActionCosts == Expected);
	TestTrue(TEXT("And which had a target then, not which have one now"), Rabbit.RunningPlan.LeftOutActions == TArray<bool>({ false, false, false, false }));

	// The first frame starts the walk. The second ends it and starts the meal. The third ends the meal and the plan.
	for (int32 Frame = 0; Frame < 3; ++Frame)
	{
		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
	}

	Rabbit.Planning.Facts = FEcoWorldState();
	EcoGoals::UpdateIfDue(Rabbit, 2.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 2.0, nullptr, nullptr);
	const TArray<float> Nearer = { 1.f, 1.2f, 2.f, 1.f };
	TestTrue(TEXT("Hungry again, its next plan holds its own costs, and none of the finished plan's"), Rabbit.RunningPlan.ActionCosts == Nearer);
	TestTrue(TEXT("And which actions had no target"), Rabbit.RunningPlan.LeftOutActions == TArray<bool>({ false, false, true, true }));

	EcoPlanExecution::Abort(Rabbit, 3.0, nullptr);
	TestEqual(TEXT("They go with the plan"), Rabbit.RunningPlan.ActionCosts.Num() + Rabbit.RunningPlan.LeftOutActions.Num(), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ExtraCostReadsTheSituation, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ExtraCostReadsTheSituation", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ExtraCostReadsTheSituation::RunTest(const FString& Parameters)
{
	struct FAsked
	{
		const FEcoAgentState* State = nullptr;
		FEcoTargetHandle TargetHandle;
		double TargetDistance = 0.0;
		double Now = 0.0;
	};
	TArray<FAsked> GoToCloverAsked;
	TArray<FAsked> ForageAsked;
	const auto Record = [](TArray<FAsked>& Asked)
	{
		return [&Asked](const FEcoActionCostContext& Context)
		{
			Asked.Add({ &Context.State, Context.TargetHandle, Context.TargetDistance, Context.Now });
			return 0.f;
		};
	};

	FEcoTestActionCalls Calls;
	TInstancedStruct<FEcoAction> Drink = MakeTargetedActionMaking(Calls, TAG_ExecutionTest_AtBush, TAG_ExecutionTest_Water);
	TInstancedStruct<FEcoAction> GoToClover = MakeTargetedActionMaking(Calls, TAG_ExecutionTest_AtClover, TAG_ExecutionTest_Plant);
	GoToClover.GetMutable<FEcoTestAction>().ExtraCost = Record(GoToCloverAsked);
	TInstancedStruct<FEcoAction> Forage = MakeActionMaking(Calls, TAG_ExecutionTest_KnowsFood, 1);
	Forage.GetMutable<FEcoTestAction>().ExtraCost = Record(ForageAsked);
	const auto MakeNeverPossible = [&Calls](const FGameplayTag Fact)
	{
		TInstancedStruct<FEcoAction> Action = MakeActionMaking(Calls, Fact, 1);
		for (const FGameplayTag Needed : { TAG_ExecutionTest_AtClover.GetTag(), TAG_ExecutionTest_KnowsFood.GetTag(), TAG_ExecutionTest_Never.GetTag() })
		{
			Action.GetMutable().PreconditionsTrue.AddTag(Needed);
		}

		return Action;
	};

	// Both goals can use GoToClover and Forage, and neither has a plan,
	// so both are searched. The water is set 0 and the plant is set 1.
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 2.f), MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) },
		{ Drink, GoToClover, Forage, MakeNeverPossible(TAG_ExecutionTest_Fed), MakeNeverPossible(TAG_ExecutionTest_Hydrated) });
	Rabbit.TargetSelections = { MakeChosen(TestPond, 300.0), MakeChosen(TestClover, 700.0) };
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 7.0, nullptr, nullptr);

	if (TestEqual(TEXT("Asked once for the re-score, not once per goal searched"), GoToCloverAsked.Num(), 1))
	{
		TestTrue(TEXT("It reads the creature planning"), GoToCloverAsked[0].State == &Rabbit);
		TestTrue(TEXT("The target chosen for its own set"), GoToCloverAsked[0].TargetHandle == TestClover);
		TestEqual(TEXT("That target's distance in centimetres"), GoToCloverAsked[0].TargetDistance, 700.0);
		TestEqual(TEXT("And the time"), GoToCloverAsked[0].Now, 7.0);
	}

	if (TestEqual(TEXT("An action with no target kinds is asked too, as its cost can change for other reasons"), ForageAsked.Num(), 1))
	{
		TestFalse(TEXT("It reads no target"), ForageAsked[0].TargetHandle.IsSet());
		TestEqual(TEXT("And no distance"), ForageAsked[0].TargetDistance, 0.0);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ExtraCostCanFindItsTarget, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ExtraCostCanFindItsTarget", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ExtraCostCanFindItsTarget::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	const FEcoTargetHandle Clover = Simulation->AddTarget({ .Kind = TAG_ExecutionTest_Plant.GetTag(), .Location = FVector(0.0, 0.0, 700.0) });
	FEcoTestActionCalls Calls;
	double HeightRead = 0.0;
	TInstancedStruct<FEcoAction> EatClover = MakeTargetedActionMaking(Calls, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Plant);
	EatClover.GetMutable<FEcoTestAction>().ExtraCost = [&HeightRead](const FEcoActionCostContext& Context)
	{
		const FEcoTarget* const Found = Context.Simulation ? Context.Simulation->FindTarget(Context.TargetHandle) : nullptr;
		HeightRead = Found ? Found->Location.Z : 0.0;
		return 0.f;
	};
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f) }, { EatClover });
	Rabbit.TargetSelections = { MakeChosen(Clover, 700.0) };
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, Simulation, nullptr);
	TestEqual(TEXT("The cost can depend on the target itself, here on how high it is"), HeightRead, 700.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_LeftOutActionIsNotAskedItsExtraCost, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.LeftOutActionIsNotAskedItsExtraCost", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_LeftOutActionIsNotAskedItsExtraCost::RunTest(const FString& Parameters)
{
	int32 TimesAsked = 0;
	FEcoTestActionCalls Calls;
	TInstancedStruct<FEcoAction> GoToClover = MakeTargetedActionMaking(Calls, TAG_ExecutionTest_Fed, TAG_ExecutionTest_Plant);
	GoToClover.GetMutable<FEcoTestAction>().ExtraCost = [&TimesAsked](const FEcoActionCostContext& Context)
	{
		++TimesAsked;
		return 0.f;
	};
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f) }, { GoToClover });
	FEcoPlanScratch Scratch;

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	TestEqual(TEXT("Before any selection the action has no target, so it is not asked"), TimesAsked, 0);

	Rabbit.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::NoneInRange } };
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);
	TestEqual(TEXT("Nor when the selection chose none"), TimesAsked, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_NegativeExtraCostCountsAsZero, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.NegativeExtraCostCountsAsZero", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_NegativeExtraCostCountsAsZero::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	TInstancedStruct<FEcoAction> Feast = MakeActionMaking(Calls, TAG_ExecutionTest_Fed, 1);
	Feast.GetMutable().Label = TEXT("Feast");
	Feast.GetMutable().Cost = 2.f;
	Feast.GetMutable<FEcoTestAction>().ExtraCost = [](const FEcoActionCostContext& Context) { return -1.5f; };
	const auto PlanAgainstForageCosting = [&](const float ForageCost)
	{
		TInstancedStruct<FEcoAction> Forage = MakeActionMaking(Calls, TAG_ExecutionTest_Fed, 1);
		Forage.GetMutable().Cost = ForageCost;
		FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f) }, { Feast, Forage });
		FEcoPlanScratch Scratch;
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
		return Rabbit.RunningPlan.Cursor.GetCurrentAction();
	};

	AddExpectedMessagePlain(TEXT("action Feast returned an extra cost of -1.5, which counts as 0; an extra cost cannot be below 0"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	const FEnsureScope Guard(&IsNegativeExtraCostEnsure);
	TestEqual(TEXT("The feast costs its 2, not 0.5, so foraging at 1 is planned"), PlanAgainstForageCosting(1.f), 1);
	TestEqual(TEXT("And no more than 2, so it beats foraging at 2.5"), PlanAgainstForageCosting(2.5f), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ExtraCostNeverMakesAnActionUsable, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ExtraCostNeverMakesAnActionUsable", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ExtraCostNeverMakesAnActionUsable::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	TInstancedStruct<FEcoAction> Free = MakeActionMaking(Calls, TAG_ExecutionTest_Fed, 1);
	Free.GetMutable().Label = TEXT("Free");
	Free.GetMutable().Cost = 0.f;
	Free.GetMutable<FEcoTestAction>().ExtraCost = [](const FEcoActionCostContext& Context) { return 3.f; };
	TInstancedStruct<FEcoAction> Negative = Free;
	Negative.GetMutable().Label = TEXT("Negative");
	Negative.GetMutable().Cost = -1.f;
	TInstancedStruct<FEcoAction> Forage = MakeActionMaking(Calls, TAG_ExecutionTest_Fed, 1);
	Forage.GetMutable().Cost = 5.f;

	// Logged when the agent is built and at each search. The planner says that the cost is the action's own.
	AddExpectedMessagePlain(TEXT("action Free costs 0.00, so the planner never uses it"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("action Free costs 0 (its own cost), so this search never uses it"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("action Negative costs -1.00, so the planner never uses it"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("action Negative costs -1 (its own cost), so this search never uses it"), ELogVerbosity::Warning);
	const FEnsureScope CostGuard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("a cost must be above 0")) != nullptr; });
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 1.f) }, { Free, Negative, Forage });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	TestEqual(TEXT("A Cost of 0 or below stays unusable though the action adds 3 to it"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 2);
	return true;
}

namespace
{
	/** The tag of a numbered fact, registered the first time it is needed. */
	FGameplayTag GetNumberedFact(const int32 Number)
	{
		return UGameplayTagsManager::Get().AddNativeGameplayTag(FName(*FString::Printf(TEXT("Fact.Test.Execution.Numbered.%02d"), Number)));
	}

	/** How planning for a goal ended at an agent's first re-score, and whether the next one searched it again. */
	struct FTwoRescores
	{
		TOptional<EEcoPlanSearchStatus> FirstStatus;
		EEcoGoalSkip SecondSkip = EEcoGoalSkip::None;
	};

	/**
	 * Re-scores an agent with Goal and Actions twice: first with its plant 500 cm away,
	 * and then at SecondDistance. Nothing else changes. Every action works on that plant and has a travel cost.
	 */
	FTwoRescores RescoreTwice(const FEcoGoalDefinition& Goal, TArray<TInstancedStruct<FEcoAction>> Actions, const double SecondDistance)
	{
		for (TInstancedStruct<FEcoAction>& Action : Actions)
		{
			Action.GetMutable().TargetKinds = FGameplayTagContainer(TAG_ExecutionTest_Plant);
			AddTravelCost(Action);
		}

		FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ Goal }, MoveTemp(Actions));
		Rabbit.TargetSelections = { MakeChosen(TestClover, 500.0) };
		FEcoPlanScratch Scratch;
		FTwoRescores Result;
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
		Result.FirstStatus = GetPlanStatus(Rabbit, 0);

		Rabbit.TargetSelections = { MakeChosen(TestClover, SecondDistance) };
		EcoGoals::UpdateIfDue(Rabbit, 1.0);
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);
		Result.SecondSkip = GetSkip(Rabbit, 0);
		return Result;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_NodeLimitIsSearchedAgainOnceCostsChange, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.NodeLimitIsSearchedAgainOnceCostsChange", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_NodeLimitIsSearchedAgainOnceCostsChange::RunTest(const FString& Parameters)
{
	// The goal needs ten facts, and nothing makes the last one. The other nine can be made in any order,
	// which gives more states within the depth limit than the node limit allows.
	FEcoTestActionCalls Calls;
	FEcoGoalDefinition Goal = MakeGoal(GetNumberedFact(9), 1.f);
	TArray<TInstancedStruct<FEcoAction>> Actions;
	for (int32 Number = 0; Number < 9; ++Number)
	{
		Goal.RequiredFacts.AddTag(GetNumberedFact(Number));
		Actions.Add(MakeActionMaking(Calls, GetNumberedFact(Number), 1));
	}

	const FTwoRescores StoodStill = RescoreTwice(Goal, Actions, 500.0);
	TestTrue(TEXT("The search runs out of nodes"), StoodStill.FirstStatus == TOptional(EEcoPlanSearchStatus::NodeLimit));
	TestTrue(TEXT("The same costs would end the same way, so it is remembered"), StoodStill.SecondSkip == EEcoGoalSkip::NothingChanged);

	const FTwoRescores Moved = RescoreTwice(Goal, Actions, 400.0);
	TestTrue(TEXT("Other costs might let it find a plan, so it is searched again"), Moved.SecondSkip == EEcoGoalSkip::None);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_OtherEndingsAreRememberedWhateverTheCosts, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.OtherEndingsAreRememberedWhateverTheCosts", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_OtherEndingsAreRememberedWhateverTheCosts::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	const FEcoGoalDefinition Goal = MakeGoal(GetNumberedFact(0), 1.f);

	const FTwoRescores NoPlan = RescoreTwice(Goal, { MakeActionMaking(Calls, GetNumberedFact(1), 1) }, 400.0);
	TestTrue(TEXT("Nothing makes the wanted fact, so there is no plan"), NoPlan.FirstStatus == TOptional(EEcoPlanSearchStatus::NoPlan));
	TestTrue(TEXT("No cost changes that, so it is remembered"), NoPlan.SecondSkip == EEcoGoalSkip::NothingChanged);

	// Each action needs the fact that the next one makes, so the only plan has nine actions, one over the depth limit.
	TArray<TInstancedStruct<FEcoAction>> Chain;
	for (int32 Number = 0; Number < 9; ++Number)
	{
		TInstancedStruct<FEcoAction> Action = MakeActionMaking(Calls, GetNumberedFact(Number), 1);
		if (Number < 8)
		{
			Action.GetMutable().PreconditionsTrue.AddTag(GetNumberedFact(Number + 1));
		}

		Chain.Add(Action);
	}

	const FTwoRescores DepthLimit = RescoreTwice(Goal, Chain, 400.0);
	TestTrue(TEXT("The only plan is too long"), DepthLimit.FirstStatus == TOptional(EEcoPlanSearchStatus::DepthLimit));
	TestTrue(TEXT("No cost makes it shorter, so it is remembered"), DepthLimit.SecondSkip == EEcoGoalSkip::NothingChanged);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_GoalDroppingToZeroAbortsRunningAction,EcoSimTests::FTestBase, "EcoSim.Actions.Execution.GoalDroppingToZeroAbortsRunningAction", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_GoalDroppingToZeroAbortsRunningAction::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 10) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated), true);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);

	TestTrue(TEXT("Hydrated became true another way, so the goal is met and its running Drink is aborted"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestEqual(TEXT("The creature pursues no goal"), Rabbit.GoalMemory.CurrentGoal, INDEX_NONE);
	TestTrue(TEXT("And follows no plan"), Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.RunningPlan.Cursor.GetProgress() != EEcoPlanProgress::Running);
	return true;
}

namespace
{

	/** Adds a need at Value, and a goal of weight 1 that is driven by it and requires its satisfied fact. */
	void AddNeedWithGoal(FEcoAgentState& State, const FGameplayTag Need, const FGameplayTag SatisfiedFact, const float Value)
	{
		FEcoNeedDefinition& Definition = State.Definitions.Needs.AddDefaulted_GetRef();
		Definition.Tag = Need;
		Definition.StartingValue = Value;
		Definition.SatisfiedFact = SatisfiedFact;
		Definition.SatisfiedThreshold = 0.4f;
		State.Needs.Add({ Need, Definition.MakeState(0.0) });
		State.Definitions.Goals.Add_GetRef(MakeGoal(SatisfiedFact, 1.f)).Need = Need;
	}

	/**
	 * An agent whose goal 0 is driven by thirst, at Thirst, with a Drink of three ticks that makes Hydrated true.
	 * Its planning data is not built yet.
	 */
	FEcoAgentState MakeThirstyCreature(FEcoTestActionCalls& Drink, const float Thirst)
	{
		FEcoAgentState Rabbit;
		Rabbit.Definitions.Actions.Add(MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 3));
		AddNeedWithGoal(Rabbit, TAG_ExecutionTest_Thirst, TAG_ExecutionTest_Hydrated, Thirst);
		return Rabbit;
	}

	/** Builds the planning data, chooses the goal at time 0 and runs the first action of the plan for one tick. */
	void StartFirstPlan(FEcoAgentState& State, FEcoPlanScratch& Scratch)
	{
		State.Planning.Build(State.Definitions);
		EcoGoals::UpdateIfDue(State, 0.0);
		EcoPlanExecution::UpdatePlan(State, Scratch, 0.0, nullptr, nullptr);
		EcoPlanExecution::Tick(State, 0.0, 0.1f, nullptr, nullptr);
		EcoPlanExecution::Tick(State, 0.5, 0.1f, nullptr, nullptr);
	}

	/** Re-scores the agent's goals at Now and updates its plan. */
	void Rescore(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now)
	{
		EcoGoals::RequestEvaluation(State, Now);
		EcoGoals::UpdateIfDue(State, Now);
		EcoPlanExecution::UpdatePlan(State, Scratch, Now, nullptr, nullptr);
	}

	/** The entry of Goal in the agent's last evaluation. */
	const FEcoGoalScore& GetScore(const FEcoAgentState& State, const int32 Goal)
	{
		return *State.LastEvaluation.Ranked.FindByPredicate([Goal](const FEcoGoalScore& Score) { return Score.Goal == Goal; });
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ActionRelievingItsNeedEarlyStillFinishes, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ActionRelievingItsNeedEarlyStillFinishes", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ActionRelievingItsNeedEarlyStillFinishes::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeThirstyCreature(Drink, 0.8f);
	FEcoPlanScratch Scratch;
	StartFirstPlan(Rabbit, Scratch);

	// The Drink lowers thirst while it runs, and reaches 0 two ticks before it ends.
	Rabbit.FindNeed(TAG_ExecutionTest_Thirst)->Reduce(1.f, 1.0);
	Rescore(Rabbit, Scratch, 1.0);
	TestTrue(TEXT("Thirst is 0 but the goal is not met yet, so its urgency is held where it was when the plan was made"),
		GetScore(Rabbit, 0).Urgency == 0.8f && GetScore(Rabbit, 0).bIsUrgencyHeld && !GetScore(Rabbit, 0).bIsMet);
	TestEqual(TEXT("So the running Drink is not aborted"), Drink.Ends, 0);

	EcoPlanExecution::Tick(Rabbit, 1.1, 0.1f, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 1.2, 0.1f, nullptr, nullptr);
	TestTrue(TEXT("It finishes and succeeds"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Succeeded);
	TestTrue(TEXT("And Hydrated turns true"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_LessUrgentNeedDoesNotInterruptRelief, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.LessUrgentNeedDoesNotInterruptRelief", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_LessUrgentNeedDoesNotInterruptRelief::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	FEcoAgentState Rabbit = MakeThirstyCreature(Drink, 0.8f);
	AddNeedWithGoal(Rabbit, TAG_ExecutionTest_Hunger, TAG_ExecutionTest_Fed, 0.7f);
	Rabbit.Definitions.Actions.Add(MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 3));
	FEcoPlanScratch Scratch;
	StartFirstPlan(Rabbit, Scratch);

	Rabbit.FindNeed(TAG_ExecutionTest_Thirst)->Reduce(0.5f, 1.0);
	Rescore(Rabbit, Scratch, 1.0);
	TestTrue(TEXT("Hunger was less urgent when the Drink was planned, so it does not interrupt it once thirst falls below it"), Drink.Ends == 0 && Rabbit.RunningPlan.Goal == 0);

	EcoPlanExecution::Tick(Rabbit, 1.1, 0.1f, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 1.2, 0.1f, nullptr, nullptr);
	Rescore(Rabbit, Scratch, 1.2);
	TestTrue(TEXT("The Drink finishes first"), Drink.LastEnd == EEcoActionEnd::Succeeded);
	TestEqual(TEXT("Then the creature turns to hunger"), Rabbit.RunningPlan.Goal, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_HeldUrgencyRisesWithItsNeed, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.HeldUrgencyRisesWithItsNeed", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_HeldUrgencyRisesWithItsNeed::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	FEcoAgentState Rabbit = MakeThirstyCreature(Drink, 0.5f);
	AddNeedWithGoal(Rabbit, TAG_ExecutionTest_Hunger, TAG_ExecutionTest_Fed, 0.4f);
	Rabbit.Definitions.Actions.Add(MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 3));
	FEcoPlanScratch Scratch;
	StartFirstPlan(Rabbit, Scratch);

	// Both needs grow while the plan runs, as on a long walk to the water. Then the Drink lowers thirst.
	Rabbit.FindNeed(TAG_ExecutionTest_Thirst)->Reduce(-0.3f, 1.0);
	Rabbit.FindNeed(TAG_ExecutionTest_Hunger)->Reduce(-0.3f, 1.0);
	Rescore(Rabbit, Scratch, 1.0);
	Rabbit.FindNeed(TAG_ExecutionTest_Thirst)->Reduce(0.7f, 2.0);
	Rescore(Rabbit, Scratch, 2.0);

	TestTrue(TEXT("The urgency held is the highest since the plan was made, not the one it was made with"), GetScore(Rabbit, 0).bIsUrgencyHeld && GetScore(Rabbit, 0).Urgency >= 0.8f);
	TestTrue(TEXT("So hunger, which grew as much but was never more urgent, does not interrupt the Drink"), Drink.Ends == 0 && Rabbit.RunningPlan.Goal == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_MoreUrgentNeedInterruptsRelief, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.MoreUrgentNeedInterruptsRelief", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_MoreUrgentNeedInterruptsRelief::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	FEcoAgentState Rabbit = MakeThirstyCreature(Drink, 0.6f);
	AddNeedWithGoal(Rabbit, TAG_ExecutionTest_Hunger, TAG_ExecutionTest_Fed, 0.5f);
	Rabbit.Definitions.Actions.Add(MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 3));
	FEcoPlanScratch Scratch;
	StartFirstPlan(Rabbit, Scratch);

	Rabbit.FindNeed(TAG_ExecutionTest_Thirst)->Reduce(0.5f, 1.0);
	Rabbit.FindNeed(TAG_ExecutionTest_Hunger)->Reduce(-0.5f, 1.0);
	Rescore(Rabbit, Scratch, 1.0);
	TestTrue(TEXT("Hunger at 1 beats thirst held at 0.6 with its inertia, so it interrupts the Drink"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted && Rabbit.RunningPlan.Goal == 1);

	Rescore(Rabbit, Scratch, 1.5);
	TestTrue(TEXT("Its plan gone, the thirst goal is scored by its need again"), GetScore(Rabbit, 0).Urgency < 0.2f && !GetScore(Rabbit, 0).bIsUrgencyHeld);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_FailedGoalWaitsOneIntervalBeforeRetry, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.FailedGoalWaitsOneIntervalBeforeRetry", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_FailedGoalWaitsOneIntervalBeforeRetry::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 1, true) });
	// Shorter than the default, so a retry that waits for the default time comes too late.
	Rabbit.Definitions.GoalSelection.EvaluationSeconds = 0.2f;
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.1, 0.1f, nullptr, nullptr);

	EcoGoals::UpdateIfDue(Rabbit, 0.1);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.1, nullptr, nullptr);
	TestFalse(TEXT("The goal that just failed is not planned again at the re-score its failure asked for"), GetPlanStatus(Rabbit, 0).IsSet());
	TestTrue(TEXT("The debugger can tell it waits to retry"), GetSkip(Rabbit, 0) == EEcoGoalSkip::WaitingToRetry);
	TestEqual(TEXT("With nothing else to pursue, the creature idles"), Rabbit.GoalMemory.CurrentGoal, INDEX_NONE);

	EcoPlanExecution::Tick(Rabbit, 0.2, 0.1f, nullptr, nullptr);
	TestEqual(TEXT("So the failing action does not start again every frame"), Drink.Starts, 1);

	const double NextEvaluationTime = Rabbit.NextEvaluationTime;
	EcoGoals::UpdateIfDue(Rabbit, NextEvaluationTime);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, NextEvaluationTime, nullptr, nullptr);
	TestTrue(TEXT("At the next regular re-score, one interval later, the goal is planned again"), GetPlanStatus(Rabbit, 0) == TOptional(EEcoPlanSearchStatus::Found));
	TestTrue(TEXT("And the new plan runs"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Running);
	TestEqual(TEXT("The failure stays on record for the debugger after the new plan starts"), Rabbit.GoalMemory.LastPlanFailure.Reason, FName(TEXT("TestFailure")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_TwoFailingGoalsDoNotAlternate, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.TwoFailingGoalsDoNotAlternate", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_TwoFailingGoalsDoNotAlternate::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 20.f), MakeGoal(TAG_ExecutionTest_Fed, 1.f) },
		{ MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 0, true), MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 0, true) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);
	EcoGoals::UpdateIfDue(Rabbit, 0.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	TestEqual(TEXT("Drink fails as it starts; even discouraged, the Hydrated goal still ranks first, but it waits, so the creature turns to the Fed goal"), Rabbit.RunningPlan.Goal, 1);

	EcoPlanExecution::Tick(Rabbit, 0.1, 0.1f, nullptr, nullptr);
	EcoGoals::UpdateIfDue(Rabbit, 0.1);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.1, nullptr, nullptr);
	TestEqual(TEXT("Eat fails too, and the Hydrated goal failed less than an interval ago, so the creature idles"), Rabbit.GoalMemory.CurrentGoal, INDEX_NONE);

	EcoPlanExecution::Tick(Rabbit, 0.2, 0.1f, nullptr, nullptr);
	TestTrue(TEXT("Rather than starting the two failing actions in turn, every frame"), Drink.Starts == 1 && Eat.Starts == 1);
	return true;
}

namespace
{
	/** Aborts the action's own agent from inside the action, as when an action removes its agent. */
	void AbortOwnCreature(FEcoActionContext& Context)
	{
		EcoPlanExecution::Abort(Context.State, Context.Now, nullptr);
	}

	/** A test action that makes Hydrated true and aborts its own agent inside the call that Which names. */
	TInstancedStruct<FEcoAction> MakeDrinkCalling(FEcoTestActionCalls& Calls, const int32 TicksToFinish, TFunction<void(FEcoActionContext&)> FEcoTestAction::* Which)
	{
		TInstancedStruct<FEcoAction> Drink = MakeActionMaking(Calls, TAG_ExecutionTest_Hydrated, TicksToFinish);
		Drink.GetMutable<FEcoTestAction>().*Which = AbortOwnCreature;
		return Drink;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AbortEndsRunningActionOnce, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AbortEndsRunningActionOnce", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AbortEndsRunningActionOnce::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(Drink, 10) });
	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);

	EcoPlanExecution::Abort(Rabbit, 1.5, nullptr);
	TestTrue(TEXT("Outside any action call, an abort ends the running action at once, as aborted"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestFalse(TEXT("Its data is dropped"), Rabbit.RunningPlan.InstanceData.IsValid());
	TestTrue(TEXT("And so is the plan"), Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.RunningPlan.Cursor.GetProgress() != EEcoPlanProgress::Running);

	EcoPlanExecution::Abort(Rabbit, 1.6, nullptr);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);
	TestTrue(TEXT("A second abort ends nothing more, and nothing runs afterwards"), Drink.Ends == 1 && Drink.Starts == 1 && Drink.Ticks == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AbortFromInsideStartWaitsForTheCall, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AbortFromInsideStartWaitsForTheCall", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AbortFromInsideStartWaitsForTheCall::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Next;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeDrinkCalling(Drink, 10, &FEcoTestAction::OnStart), MakeTestAction(Next, 0) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);

	TestTrue(TEXT("Aborted from inside its own Start, the action still ends once, as aborted"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestFalse(TEXT("End ran after Start returned, never inside it"), Drink.bCallInsideCall);
	TestTrue(TEXT("The plan is dropped, so the next action never starts"), Rabbit.RunningPlan.Goal == INDEX_NONE && Next.Starts == 0);
	TestTrue(TEXT("An abort is not a failure: nothing is recorded or discouraged"), Rabbit.GoalMemory.LastPlanFailure.Reason.IsNone() && Rabbit.GoalMemory.GetDiscouragement(0, 1.0, Rabbit.Definitions.GoalSelection) == 1.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AbortIsForgottenOnceCarriedOut, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AbortIsForgottenOnceCarriedOut", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AbortIsForgottenOnceCarriedOut::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeDrinkCalling(Drink, 10, &FEcoTestAction::OnStart) });
	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);

	Rabbit.Definitions.Actions[0].GetMutable<FEcoTestAction>().OnStart = nullptr;
	FEcoPlanActionIndices Plan;
	Plan.Add(0);
	Rabbit.RunningPlan.Goal = 0;
	Rabbit.RunningPlan.Cursor = FEcoPlanCursor(Plan);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);

	TestTrue(TEXT("The next plan's action starts and keeps running, not aborted by the abort already carried out"), Drink.Starts == 2 && Drink.Ends == 1 && Rabbit.RunningPlan.bActionStarted);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AbortFromInsideTickIgnoresItsResult, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AbortFromInsideTickIgnoresItsResult", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AbortFromInsideTickIgnoresItsResult::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Next;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeDrinkCalling(Drink, 1, &FEcoTestAction::OnTick), MakeTestAction(Next, 0) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);

	TestTrue(TEXT("The Drink would succeed on this tick, but it was aborted inside it, so it ends once, as aborted"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestFalse(TEXT("End ran after Tick returned, never inside it"), Drink.bCallInsideCall);
	TestFalse(TEXT("Its success is ignored: Hydrated stays false"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	TestEqual(TEXT("And the next action never starts"), Next.Starts, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AbortFromInsideEndIgnoresItsResult, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AbortFromInsideEndIgnoresItsResult", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AbortFromInsideEndIgnoresItsResult::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Next;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeDrinkCalling(Drink, 1, &FEcoTestAction::OnEnd), MakeTestAction(Next, 0) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);

	TestTrue(TEXT("Aborted from inside End, the action is already ending, so End is not called again"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Succeeded);
	TestFalse(TEXT("Its success is ignored: Hydrated stays false"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	TestTrue(TEXT("The plan is dropped, so the next action never starts"), Rabbit.RunningPlan.Goal == INDEX_NONE && Next.Starts == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AbortFromInsideEndStopsGoalSwitch, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AbortFromInsideEndStopsGoalSwitch", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AbortFromInsideEndStopsGoalSwitch::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoTestActionCalls Eat;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Hydrated, 1.f), MakeGoal(TAG_ExecutionTest_Fed, 2.f) },
		{ MakeDrinkCalling(Drink, 10, &FEcoTestAction::OnEnd), MakeActionMaking(Eat, TAG_ExecutionTest_Fed, 10) }, FGameplayTagContainer(TAG_ExecutionTest_Fed));
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Fed), false);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);

	TestTrue(TEXT("Switching to Eat aborts the Drink, whose End aborts the creature: End still runs once"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestEqual(TEXT("And the switch stops there: the creature follows no plan"), Rabbit.RunningPlan.Goal, INDEX_NONE);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AbortFromInsideEndOfFailedAction, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AbortFromInsideEndOfFailedAction", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AbortFromInsideEndOfFailedAction::RunTest(const FString& Parameters)
{
	for (const bool bNeedNotRelieved : { false, true })
	{
		FEcoTestActionCalls Drink;
		FEcoAgentState Rabbit;
		if (bNeedNotRelieved)
		{
			// The Drink succeeds but leaves thirst above its threshold, so the executor makes it a failure.
			Rabbit = MakeCreatureDrinking(Drink, 0.8f);
			Rabbit.Definitions.Actions[0].GetMutable<FEcoTestAction>().OnEnd = AbortOwnCreature;
			AddExpectedMessagePlain(TEXT("so it counts as failed"), ELogVerbosity::Warning);
		}
		else
		{
			TInstancedStruct<FEcoAction> FailingDrink = MakeDrinkCalling(Drink, 1, &FEcoTestAction::OnEnd);
			FailingDrink.GetMutable<FEcoTestAction>().bFails = true;
			Rabbit = MakeCreatureFollowingPlan({ FailingDrink });
		}

		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
		EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);

		AddInfo(bNeedNotRelieved ? TEXT("A Drink that did not relieve its need") : TEXT("A Drink that failed"));
		TestTrue(TEXT("End learns the action failed, and runs once"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Failed);
		TestTrue(TEXT("Aborted from inside that End, the plan is dropped"), Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.RunningPlan.Cursor.GetProgress() != EEcoPlanProgress::Running);
		TestTrue(TEXT("And the failure no longer counts: none is recorded"), Rabbit.GoalMemory.LastPlanFailure.Reason.IsNone());
		TestEqual(TEXT("And the goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 2.0, Rabbit.Definitions.GoalSelection), 1.f);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_FailureWithoutReasonNamesAction, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.FailureWithoutReasonNamesAction", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_FailureWithoutReasonNamesAction::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	TInstancedStruct<FEcoAction> Drink = MakeTestAction(Calls, 1, true);
	Drink.GetMutable().Label = TEXT("Drink");
	Drink.GetMutable<FEcoTestAction>().FailureReason = NAME_None;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ Drink });

	// The warning is logged every time and names the action.
	// The ensure in FEcoActionResult::Failed fires once per session, so it is only silenced.
	AddExpectedMessagePlain(TEXT("Drink failed without a reason"), ELogVerbosity::Warning);
	const FEnsureScope NoReason([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("an action failed without a reason")) != nullptr; });
	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, nullptr);

	TestTrue(TEXT("The plan still fails"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_HeldBackGoalSaysWhy, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.HeldBackGoalSaysWhy", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_HeldBackGoalSaysWhy::RunTest(const FString& Parameters)
{
	// Fed (weight 20) fails as its Chase starts. Hydrated (weight 1) has a long Drink.
	FEcoTestActionCalls Chase;
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureChoosingGoal({ MakeGoal(TAG_ExecutionTest_Fed, 20.f), MakeGoal(TAG_ExecutionTest_Hydrated, 1.f) }, { MakeActionMaking(Chase, TAG_ExecutionTest_Fed, 0, true), MakeActionMaking(Drink, TAG_ExecutionTest_Hydrated, 100) });
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, nullptr);
	EcoGoals::UpdateIfDue(Rabbit, 0.1);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.1, nullptr, nullptr);
	EcoPlanExecution::Tick(Rabbit, 0.1, 0.1f, nullptr, nullptr);

	// Fed no longer waits to retry but is still discouraged. It outranks the Drink's goal, at about 2.6 against 1.25.
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, nullptr);

	TestTrue(TEXT("Fed ranks first"), Rabbit.LastEvaluation.Ranked[0].Goal == 0);
	TestTrue(TEXT("But is held back from interrupting the Drink, and the debugger can tell"), GetSkip(Rabbit, 0) == EEcoGoalSkip::HeldBackWhileBusy);
	TestFalse(TEXT("So it is not searched"), GetPlanStatus(Rabbit, 0).IsSet());
	TestTrue(TEXT("And the Drink runs on"), Drink.Starts == 1 && Drink.Ends == 0);
	return true;
}

namespace
{
	/**
	 * An agent whose plan has one action, which finishes in Start.
	 * AtStart and AtEnd get the locomotion that Start and End received.
	 */
	FEcoAgentState MakeCreatureNotingLocomotion(FEcoTestActionCalls& Calls, IEcoLocomotion*& AtStart, IEcoLocomotion*& AtEnd)
	{
		TInstancedStruct<FEcoAction> Walk = MakeTestAction(Calls, 0);
		FEcoTestAction& Action = Walk.GetMutable<FEcoTestAction>();
		Action.OnStart = [&AtStart](FEcoActionContext& Context) { AtStart = Context.Locomotion; };
		Action.OnEnd = [&AtEnd](FEcoActionContext& Context) { AtEnd = Context.Locomotion; };
		return MakeCreatureFollowingPlan({ MoveTemp(Walk) });
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ActionReachesAgentLocomotion, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.ActionReachesAgentLocomotion", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ActionReachesAgentLocomotion::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	FEcoTestActionCalls Calls;
	{
		IEcoLocomotion* AtStart = nullptr;
		IEcoLocomotion* AtEnd = nullptr;
		FEcoAgentState Rabbit = MakeCreatureNotingLocomotion(Calls, AtStart, AtEnd);
		Rabbit.Locomotion = Legs.Get();
		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
		TestEqual(TEXT("Start is given the agent's locomotion"), AtStart, static_cast<IEcoLocomotion*>(Legs.Get()));
		TestEqual(TEXT("So is End, to stop the move it started"), AtEnd, static_cast<IEcoLocomotion*>(Legs.Get()));
	}

	// From here on, every pointer starts at the fake, so a null shows that the action was given null.
	{
		IEcoLocomotion* AtStart = Legs.Get();
		IEcoLocomotion* AtEnd = AtStart;
		FEcoAgentState Plant = MakeCreatureNotingLocomotion(Calls, AtStart, AtEnd);
		EcoPlanExecution::Tick(Plant, 1.0, 0.1f, nullptr, nullptr);
		TestNull(TEXT("An agent with no locomotion gives its actions none"), AtStart);
	}

	{
		IEcoLocomotion* AtStart = Legs.Get();
		IEcoLocomotion* AtEnd = AtStart;
		FEcoAgentState Rabbit = MakeCreatureNotingLocomotion(Calls, AtStart, AtEnd);
		Rabbit.Locomotion = Legs.Get();
		Legs->MarkAsGarbage();
		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, nullptr);
		TestNull(TEXT("Nor does one whose locomotion is gone, as when its actor was destroyed"), AtStart);
	}

	return true;
}

#endif
