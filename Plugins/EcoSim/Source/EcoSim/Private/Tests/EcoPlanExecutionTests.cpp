// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoGoalSelection.h"
#include "EcoPlanExecution.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Hydrated, "Fact.Test.Execution.Hydrated");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Thirsty, "Fact.Test.Execution.Thirsty");

	/** A test action that finishes after TicksToFinish ticks, failing if told to, counting its calls in Calls. */
	TInstancedStruct<FEcoAction> MakeTestAction(FEcoTestActionCalls& Calls, const int32 TicksToFinish, const bool bFails = false)
	{
		FEcoTestAction Action;
		Action.TicksToFinish = TicksToFinish;
		Action.bFails = bFails;
		Action.Calls = &Calls;
		// The type must be named: with a non-const argument, Make(Action) picks the forwarding overload and slices it to FEcoAction.
		return TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action);
	}

	/** A creature with Actions and one goal, following a plan that runs every action in order. */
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_RunsActionsInOrder, "EcoSim.Actions.Execution.RunsActionsInOrder", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_RunsActionsInOrder::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls First;
	FEcoTestActionCalls Second;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(First, 1), MakeTestAction(Second, 1) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f);
	TestEqual(TEXT("The first frame starts the first action"), First.Starts, 1);
	TestEqual(TEXT("A started action is not ticked in the frame it starts"), First.Ticks, 0);
	TestEqual(TEXT("The second action waits its turn"), Second.Starts, 0);

	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f);
	TestEqual(TEXT("The first action finishes on its tick and ends once"), First.Ends, 1);
	TestTrue(TEXT("It ended as a success"), First.LastEnd == EEcoActionEnd::Succeeded);
	TestEqual(TEXT("The next action starts in the same frame"), Second.Starts, 1);
	TestEqual(TEXT("The cursor is on the second step"), Rabbit.RunningPlan.Cursor.GetStep(), 1);

	EcoPlanExecution::Tick(Rabbit, 3.0, 0.1f);
	TestEqual(TEXT("The second action ends once"), Second.Ends, 1);
	TestTrue(TEXT("The plan completes"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed);
	TestEqual(TEXT("A completed plan asks for a goal re-score now"), Rabbit.NextEvaluationTime, 3.0);

	Rabbit.NextEvaluationTime = 10.0;
	EcoPlanExecution::Tick(Rabbit, 4.0, 0.1f);
	TestEqual(TEXT("Nothing runs after the plan completes"), First.Starts + First.Ticks + Second.Starts + Second.Ticks, 1 + 1 + 1 + 1);
	TestEqual(TEXT("And the re-score is asked for once, not on every later frame"), Rabbit.NextEvaluationTime, 10.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_InstantActionsChainInOneFrame, "EcoSim.Actions.Execution.InstantActionsChainInOneFrame", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_InstantActionsChainInOneFrame::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls First;
	FEcoTestActionCalls Second;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(First, 0), MakeTestAction(Second, 0) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f);

	TestTrue(TEXT("Actions that finish as they start all run in one frame"), First.Ends == 1 && Second.Ends == 1);
	TestTrue(TEXT("So the plan completes in that frame"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_SuccessAppliesEffects, "EcoSim.Actions.Execution.SuccessAppliesEffects", EcoSimTests::TestFlags)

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

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f);
	TestTrue(TEXT("Starting an action changes no fact: only success does"), Rabbit.Planning.Facts.Get(Thirsty) && !Rabbit.Planning.Facts.Get(Hydrated));

	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f);
	TestTrue(TEXT("Success makes its true effects true"), Rabbit.Planning.Facts.Get(Hydrated));
	TestFalse(TEXT("And its false effects false"), Rabbit.Planning.Facts.Get(Thirsty));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_FactInBothEffectsEndsTrue, "EcoSim.Actions.Execution.FactInBothEffectsEndsTrue", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_FactInBothEffectsEndsTrue::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	TInstancedStruct<FEcoAction> Refill = MakeTestAction(Calls, 0);
	Refill.GetMutable().EffectsTrue.AddTag(TAG_ExecutionTest_Hydrated);
	Refill.GetMutable().EffectsFalse.AddTag(TAG_ExecutionTest_Hydrated);
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ Refill });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f);

	TestTrue(TEXT("A fact in both effects ends up true, as the planner assumes"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_FailureDiscouragesGoal, "EcoSim.Actions.Execution.FailureDiscouragesGoal", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_FailureDiscouragesGoal::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Failing;
	FEcoTestActionCalls Never;
	TInstancedStruct<FEcoAction> Drink = MakeTestAction(Failing, 1, true);
	Drink.GetMutable().EffectsTrue.AddTag(TAG_ExecutionTest_Hydrated);
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ Drink, MakeTestAction(Never, 1) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f);

	TestEqual(TEXT("The failed action ends once"), Failing.Ends, 1);
	TestTrue(TEXT("It ended as a failure"), Failing.LastEnd == EEcoActionEnd::Failed);
	TestTrue(TEXT("The plan fails"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
	TestEqual(TEXT("The failure's reason is kept for the debugger"), Rabbit.RunningPlan.FailureReason, FName(TEXT("TestFailure")));
	TestFalse(TEXT("A failed action applies no effects"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	TestEqual(TEXT("The goal it served is discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 2.0, Rabbit.Definitions.GoalSelection), Rabbit.Definitions.GoalSelection.FailureDiscouragement);
	TestEqual(TEXT("And the creature re-scores its goals now"), Rabbit.NextEvaluationTime, 2.0);

	EcoPlanExecution::Tick(Rabbit, 3.0, 0.1f);
	TestEqual(TEXT("The rest of a failed plan never runs"), Never.Starts, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_InstanceDataOnlyWhileRunning, "EcoSim.Actions.Execution.InstanceDataOnlyWhileRunning", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_InstanceDataOnlyWhileRunning::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(Calls, 2) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f);
	TestTrue(TEXT("A started action gets the instance data it declares"), Rabbit.RunningPlan.InstanceData.GetScriptStruct() == FEcoTestActionInstanceData::StaticStruct());

	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f);
	EcoPlanExecution::Tick(Rabbit, 3.0, 0.1f);
	TestEqual(TEXT("Its instance data survives between ticks: it finished after its second tick"), Calls.Ticks, 2);
	TestTrue(TEXT("End still sees the instance data, to release what the action claimed"), Calls.bHadInstanceDataAtEnd);
	TestFalse(TEXT("After End the instance data is gone"), Rabbit.RunningPlan.InstanceData.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_NoPlanRunsNothing, "EcoSim.Actions.Execution.NoPlanRunsNothing", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_NoPlanRunsNothing::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit;
	Rabbit.NextEvaluationTime = 100.0;

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f);

	TestEqual(TEXT("A creature with no plan does not ask for a re-score"), Rabbit.NextEvaluationTime, 100.0);
	TestFalse(TEXT("And runs no action"), Rabbit.RunningPlan.bActionStarted);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_EmptyActionSlotFailsPlan, "EcoSim.Actions.Execution.EmptyActionSlotFailsPlan", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_EmptyActionSlotFailsPlan::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ TInstancedStruct<FEcoAction>() });

	// Handles only the empty-slot ensure, so any other still fails the test. It fires once per session, so its count is not checked.
	const FEnsureScope EmptySlot([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("empty action slot")) != nullptr; });
	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f);

	TestTrue(TEXT("A plan that reaches an empty action slot fails"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
	TestEqual(TEXT("With a reason the debugger can show"), Rabbit.RunningPlan.FailureReason, FName(TEXT("MissingAction")));
	return true;
}

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ExecutionTest_Thirst, "Need.Test.Execution.Thirst");

	/**
	 * A creature whose thirst sits near Thirst, with Hydrated as its satisfied fact (threshold 0.5) and false, following
	 * a plan of one Drink that succeeds on its first tick and makes Hydrated true.
	 */
	FEcoAgentState MakeCreatureDrinking(FEcoTestActionCalls& Calls, const float Thirst)
	{
		TInstancedStruct<FEcoAction> Drink = MakeTestAction(Calls, 1);
		Drink.GetMutable().Label = TEXT("Drink");
		Drink.GetMutable().EffectsTrue.AddTag(TAG_ExecutionTest_Hydrated);
		FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ Drink });

		FEcoNeedDefinition& ThirstNeed = Rabbit.Definitions.Needs.AddDefaulted_GetRef();
		ThirstNeed.Tag = TAG_ExecutionTest_Thirst;
		ThirstNeed.StartingValue = Thirst;
		ThirstNeed.SatisfiedFact = TAG_ExecutionTest_Hydrated;
		ThirstNeed.SatisfiedThreshold = 0.5f;
		Rabbit.Needs.Add({ ThirstNeed.Tag, ThirstNeed.MakeState(0.0) });

		// Rebuilt so the need's satisfied fact is known; the running plan is kept.
		Rabbit.Planning.Build(Rabbit.Definitions);
		Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated), false);
		return Rabbit;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ActionLeavingNeedHighFails, "EcoSim.Actions.Execution.ActionLeavingNeedHighFails", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ActionLeavingNeedHighFails::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureDrinking(Calls, 0.8f);
	AddExpectedMessagePlain(TEXT("so it counts as failed"), ELogVerbosity::Warning);

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f);

	TestTrue(TEXT("A Drink that leaves thirst above its threshold ends as a failure"), Calls.LastEnd == EEcoActionEnd::Failed);
	TestTrue(TEXT("The plan fails"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
	TestEqual(TEXT("With a reason the debugger can show"), Rabbit.RunningPlan.FailureReason, FName(TEXT("NeedNotRelieved")));
	TestFalse(TEXT("Hydrated stays false, so the next update has nothing to undo"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	TestEqual(TEXT("The goal is discouraged, so the creature does not plan Drink again at once"), Rabbit.GoalMemory.GetDiscouragement(0, 2.0, Rabbit.Definitions.GoalSelection), Rabbit.Definitions.GoalSelection.FailureDiscouragement);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_ActionRelievingNeedSucceeds, "EcoSim.Actions.Execution.ActionRelievingNeedSucceeds", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_ActionRelievingNeedSucceeds::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureDrinking(Calls, 0.2f);

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f);

	TestTrue(TEXT("A Drink that brings thirst below its threshold succeeds"), Calls.LastEnd == EEcoActionEnd::Succeeded);
	TestTrue(TEXT("The plan completes"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed);
	TestTrue(TEXT("And Hydrated is true"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	return true;
}

#endif
