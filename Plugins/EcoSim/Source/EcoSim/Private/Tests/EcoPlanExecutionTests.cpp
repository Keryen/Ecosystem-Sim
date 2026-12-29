// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoFakeLocomotion.h"
#include "EcoNeedState.h"
#include "EcoPlanExecution.h"
#include "EcoPlanExecutionTestHelpers.h"
#include "EcoPlanTypes.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Tests/EnsureScope.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

UE_DEFINE_GAMEPLAY_TAG(TAG_ExecutionTest_Plant, "Target.Test.Execution.Plant");
UE_DEFINE_GAMEPLAY_TAG(TAG_ExecutionTest_Water, "Target.Test.Execution.Water");
UE_DEFINE_GAMEPLAY_TAG(TAG_ExecutionTest_Hydrated, "Fact.Test.Execution.Hydrated");
UE_DEFINE_GAMEPLAY_TAG(TAG_ExecutionTest_Never, "Fact.Test.Execution.Never");
UE_DEFINE_GAMEPLAY_TAG(TAG_ExecutionTest_Thirsty, "Fact.Test.Execution.Thirsty");
UE_DEFINE_GAMEPLAY_TAG(TAG_ExecutionTest_Fed, "Fact.Test.Execution.Fed");
UE_DEFINE_GAMEPLAY_TAG(TAG_ExecutionTest_KnowsFood, "Fact.Test.Execution.KnowsFood");
UE_DEFINE_GAMEPLAY_TAG(TAG_ExecutionTest_Hunger, "Need.Test.Execution.Hunger");
UE_DEFINE_GAMEPLAY_TAG(TAG_ExecutionTest_Thirst, "Need.Test.Execution.Thirst");

namespace
{
	using EcoSimTests::GetTestTargets;
	using EcoSimTests::MakeActionMaking;
	using EcoSimTests::MakeCreatureChoosingGoal;
	using EcoSimTests::MakeGoal;
	using EcoSimTests::MakeTestAction;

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

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
	TestEqual(TEXT("The first frame starts the first action"), First.Starts, 1);
	TestEqual(TEXT("A started action is not ticked in the frame it starts"), First.Ticks, 0);
	TestEqual(TEXT("The second action waits its turn"), Second.Starts, 0);

	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, GetTestTargets());
	TestEqual(TEXT("The first action finishes on its tick and ends once"), First.Ends, 1);
	TestTrue(TEXT("It ended as a success"), First.LastEnd == EEcoActionEnd::Succeeded);
	TestEqual(TEXT("The next action starts in the same frame"), Second.Starts, 1);
	TestEqual(TEXT("The cursor is on the second step"), Rabbit.RunningPlan.Cursor.GetStep(), 1);

	EcoPlanExecution::Tick(Rabbit, 3.0, 0.1f, nullptr, GetTestTargets());
	TestEqual(TEXT("The second action ends once"), Second.Ends, 1);
	TestTrue(TEXT("The plan completes"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed);
	TestEqual(TEXT("A completed plan asks for a goal re-score now"), Rabbit.NextEvaluationTime, 3.0);

	Rabbit.NextEvaluationTime = 10.0;
	EcoPlanExecution::Tick(Rabbit, 4.0, 0.1f, nullptr, GetTestTargets());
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

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());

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

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
	TestTrue(TEXT("Starting an action changes no fact: only success does"), Rabbit.Planning.Facts.Get(Thirsty) && !Rabbit.Planning.Facts.Get(Hydrated));

	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, GetTestTargets());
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

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());

	TestTrue(TEXT("A fact in both effects ends up true, as the planner assumes"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_FailureEndsThePlan, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.FailureEndsThePlan", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_FailureEndsThePlan::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Failing;
	FEcoTestActionCalls Never;
	TInstancedStruct<FEcoAction> Drink = MakeTestAction(Failing, 1, true);
	Drink.GetMutable().EffectsTrue.AddTag(TAG_ExecutionTest_Hydrated);
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(Never, 1), Drink });
	// The plan starts with the second action of the list, so an action's place in the plan is never its index.
	Rabbit.RunningPlan.Cursor = FEcoPlanCursor(FEcoPlanActionIndices{ 1, 0 });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, GetTestTargets());

	TestEqual(TEXT("The failed action ends once"), Failing.Ends, 1);
	TestTrue(TEXT("It ended as a failure"), Failing.LastEnd == EEcoActionEnd::Failed);
	TestTrue(TEXT("The plan fails"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
	TestEqual(TEXT("The failure's reason is kept for the debugger"), Rabbit.GoalMemory.LastPlanFailure.Reason, FName(TEXT("TestFailure")));
	TestTrue(TEXT("With the goal and action that failed, and when"), Rabbit.GoalMemory.LastPlanFailure.Goal == 0 && Rabbit.GoalMemory.LastPlanFailure.Action == 1 && Rabbit.GoalMemory.LastPlanFailure.Time == 2.0);
	TestTrue(TEXT("The action is remembered as one that failed"), Rabbit.FailedActions.Num() == 1 && Rabbit.FailedActions[0].Action == 1);
	TestFalse(TEXT("A failed action applies no effects"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	TestEqual(TEXT("The creature re-scores its goals now"), Rabbit.NextEvaluationTime, 2.0);

	EcoPlanExecution::Tick(Rabbit, 3.0, 0.1f, nullptr, GetTestTargets());
	TestEqual(TEXT("The rest of a failed plan never runs"), Never.Starts, 0);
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
	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, GetTestTargets());

	TestTrue(TEXT("The plan still fails"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_InstanceDataOnlyWhileRunning, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.InstanceDataOnlyWhileRunning", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_InstanceDataOnlyWhileRunning::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeTestAction(Calls, 2) });

	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
	TestTrue(TEXT("A started action gets the instance data it declares"), Rabbit.RunningPlan.InstanceData.GetScriptStruct() == FEcoTestActionInstanceData::StaticStruct());

	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 3.0, 0.1f, nullptr, GetTestTargets());
	TestEqual(TEXT("Its instance data survives between ticks: it finished after its second tick"), Calls.Ticks, 2);
	TestTrue(TEXT("End still sees the instance data, to release what the action claimed"), Calls.bHadInstanceDataAtEnd);
	TestFalse(TEXT("After End the instance data is gone"), Rabbit.RunningPlan.InstanceData.IsValid());
	return true;
}

namespace
{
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

		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
		EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, GetTestTargets());

		TestTrue(TEXT("A Drink that leaves thirst at its threshold ends as a failure"), Calls.LastEnd == EEcoActionEnd::Failed);
		TestTrue(TEXT("And is remembered as one"), Rabbit.FailedActions.Num() == 1 && Rabbit.FailedActions[0].Reason == TEXT("NeedNotRelieved"));
		TestTrue(TEXT("The plan fails"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Failed);
		TestEqual(TEXT("With a reason the debugger can show"), Rabbit.GoalMemory.LastPlanFailure.Reason, FName(TEXT("NeedNotRelieved")));
		TestFalse(TEXT("Hydrated stays false, so the next update has nothing to undo"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	}

	{
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakeCreatureDrinking(Calls, 0.2f);

		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
		EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, GetTestTargets());

		TestTrue(TEXT("A Drink that finishes with thirst below its threshold succeeds"), Calls.LastEnd == EEcoActionEnd::Succeeded);
		TestTrue(TEXT("The plan completes"), Rabbit.RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed);
		TestTrue(TEXT("And Hydrated is true"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Hydrated)));
	}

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
		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
		TestEqual(TEXT("Start is given the agent's locomotion"), AtStart, static_cast<IEcoLocomotion*>(Legs.Get()));
		TestEqual(TEXT("So is End, to stop the move it started"), AtEnd, static_cast<IEcoLocomotion*>(Legs.Get()));
	}

	// From here on, every pointer starts at the fake, so a null shows that the action was given null.
	{
		IEcoLocomotion* AtStart = Legs.Get();
		IEcoLocomotion* AtEnd = AtStart;
		FEcoAgentState Plant = MakeCreatureNotingLocomotion(Calls, AtStart, AtEnd);
		EcoPlanExecution::Tick(Plant, 1.0, 0.1f, nullptr, GetTestTargets());
		TestNull(TEXT("An agent with no locomotion gives its actions none"), AtStart);
	}

	{
		IEcoLocomotion* AtStart = Legs.Get();
		IEcoLocomotion* AtEnd = AtStart;
		FEcoAgentState Rabbit = MakeCreatureNotingLocomotion(Calls, AtStart, AtEnd);
		Rabbit.Locomotion = Legs.Get();
		Legs->MarkAsGarbage();
		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
		TestNull(TEXT("Nor does one whose locomotion is gone, as when its actor was destroyed"), AtStart);
	}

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
	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());

	EcoPlanExecution::Abort(Rabbit, 1.5, nullptr);
	TestTrue(TEXT("Outside any action call, an abort ends the running action at once, as aborted"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestFalse(TEXT("Its data is dropped"), Rabbit.RunningPlan.InstanceData.IsValid());
	TestTrue(TEXT("And so is the plan"), Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.RunningPlan.Cursor.GetProgress() != EEcoPlanProgress::Running);
	TestTrue(TEXT("An abort is not a failure: nothing is recorded or discouraged"), Rabbit.GoalMemory.LastPlanFailure.Reason.IsNone() && Rabbit.GoalMemory.GetDiscouragement(0, 1.5, Rabbit.Definitions.GoalSelection) == 1.f);

	EcoPlanExecution::Abort(Rabbit, 1.6, nullptr);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, GetTestTargets());
	TestTrue(TEXT("A second abort ends nothing more, and nothing runs afterwards"), Drink.Ends == 1 && Drink.Starts == 1 && Drink.Ticks == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanExecutionTest_AbortIsForgottenOnceCarriedOut, EcoSimTests::FTestBase, "EcoSim.Actions.Execution.AbortIsForgottenOnceCarriedOut", EcoSimTests::TestFlags)

bool FEcoPlanExecutionTest_AbortIsForgottenOnceCarriedOut::RunTest(const FString& Parameters)
{
	FEcoTestActionCalls Drink;
	FEcoAgentState Rabbit = MakeCreatureFollowingPlan({ MakeDrinkCalling(Drink, 10, &FEcoTestAction::OnStart) });
	EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());

	Rabbit.Definitions.Actions[0].GetMutable<FEcoTestAction>().OnStart = nullptr;
	FEcoPlanActionIndices Plan;
	Plan.Add(0);
	Rabbit.RunningPlan.Goal = 0;
	Rabbit.RunningPlan.Cursor = FEcoPlanCursor(Plan);
	EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, GetTestTargets());

	TestTrue(TEXT("The next plan's action starts and keeps running, not aborted by the abort already carried out"), Drink.Starts == 2 && Drink.Ends == 1 && Rabbit.RunningPlan.bActionStarted);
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
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Fed), false);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());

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

		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
		EcoPlanExecution::Tick(Rabbit, 2.0, 0.1f, nullptr, GetTestTargets());

		AddInfo(bNeedNotRelieved ? TEXT("A Drink that did not relieve its need") : TEXT("A Drink that failed"));
		TestTrue(TEXT("End learns the action failed, and runs once"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Failed);
		TestTrue(TEXT("Aborted from inside that End, the plan is dropped"), Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.RunningPlan.Cursor.GetProgress() != EEcoPlanProgress::Running);
		TestTrue(TEXT("And the failure no longer counts: none is recorded"), Rabbit.GoalMemory.LastPlanFailure.Reason.IsNone());
		TestEqual(TEXT("And the goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 2.0, Rabbit.Definitions.GoalSelection), 1.f);
	}

	return true;
}

#endif
