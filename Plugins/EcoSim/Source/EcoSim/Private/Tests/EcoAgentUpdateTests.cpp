// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "EcoAgentState.h"
#include "EcoAgentStore.h"
#include "EcoAgentUpdate.h"
#include "EcoPlanTypes.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "GameFramework/Character.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_UpdateTest_Thirst, "Need.Test.Update.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_UpdateTest_Hydrated, "Fact.Test.Update.Hydrated");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_UpdateTest_Fed, "Fact.Test.Update.Fed");

	/** Simulation seconds between two frames. */
	constexpr double FrameSeconds = 0.1;

	/** FrameSeconds as the float frame time the update takes, like the engine's DeltaSeconds. */
	constexpr float FrameDelta = static_cast<float>(FrameSeconds);

	/** Updates the agent once per frame, from frame First up to but not including frame Last. */
	void RunFrames(FEcoAgentState& State, FEcoPlanScratch& Scratch, const int32 First, const int32 Last)
	{
		for (int32 Frame = First; Frame < Last; ++Frame)
		{
			EcoAgentUpdate::Tick(State, Scratch, Frame * FrameSeconds, FrameDelta, nullptr, nullptr);
		}
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_DrinksAgainWhenThirstReturns, EcoSimTests::FTestBase, "EcoSim.Agents.Update.DrinksAgainWhenThirstReturns", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_DrinksAgainWhenThirstReturns::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit;
	FEcoNeedDefinition& Thirst = Rabbit.Definitions.Needs.AddDefaulted_GetRef();
	Thirst.Tag = TAG_UpdateTest_Thirst;
	Thirst.SecondsToDesperate = 10.f;
	Thirst.StartingValue = 0.6f;
	Thirst.SatisfiedFact = TAG_UpdateTest_Hydrated;
	Thirst.SatisfiedThreshold = 0.53f;
	Rabbit.Needs.Add({ Thirst.Tag, Thirst.MakeState(0.0) });

	FEcoGoalDefinition& Quench = Rabbit.Definitions.Goals.AddDefaulted_GetRef();
	Quench.Need = TAG_UpdateTest_Thirst;
	Quench.RequiredFacts.AddTag(TAG_UpdateTest_Hydrated);

	FEcoTestActionCalls Calls;
	FEcoTestAction Drink;
	Drink.Calls = &Calls;
	Drink.NeedToRelieve = TAG_UpdateTest_Thirst;
	Drink.EffectsTrue.AddTag(TAG_UpdateTest_Hydrated);
	Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Drink));
	Rabbit.Planning.Build(Rabbit.Definitions);
	const FEcoFactId Hydrated = Rabbit.Planning.Registry.Find(TAG_UpdateTest_Hydrated);
	FEcoPlanScratch Scratch;

	// Thirst starts above the threshold. The drink brings it to 0 at 0.2 s and it grows 0.1 a second, back to 0.53 at
	// 5.5 s, between the re-scores the timer schedules every half second from 0.2 s.
	int32 DrinkEndFrame = INDEX_NONE;
	int32 GoalDroppedFrame = INDEX_NONE;
	int32 ThirstyAgainFrame = INDEX_NONE;
	int32 GoalChosenAgainFrame = INDEX_NONE;
	int32 SecondDrinkStartFrame = INDEX_NONE;
	int32 Rescores = 0;
	double ScheduledRescore = Rabbit.NextEvaluationTime;
	for (int32 Frame = 0; Frame < 70; ++Frame)
	{
		RunFrames(Rabbit, Scratch, Frame, Frame + 1);
		const bool bDrinkEnded = Calls.Ends == 1;
		const bool bIsHydrated = Rabbit.Planning.Facts.Get(Hydrated);
		const bool bHasGoal = Rabbit.GoalMemory.CurrentGoal == 0;
		DrinkEndFrame = DrinkEndFrame == INDEX_NONE && bDrinkEnded ? Frame : DrinkEndFrame;
		GoalDroppedFrame = GoalDroppedFrame == INDEX_NONE && bDrinkEnded && !bHasGoal ? Frame : GoalDroppedFrame;
		ThirstyAgainFrame = ThirstyAgainFrame == INDEX_NONE && bDrinkEnded && !bIsHydrated ? Frame : ThirstyAgainFrame;
		GoalChosenAgainFrame = GoalChosenAgainFrame == INDEX_NONE && ThirstyAgainFrame != INDEX_NONE && bHasGoal ? Frame : GoalChosenAgainFrame;
		SecondDrinkStartFrame = SecondDrinkStartFrame == INDEX_NONE && Calls.Starts == 2 ? Frame : SecondDrinkStartFrame;
		Rescores += Rabbit.NextEvaluationTime != ScheduledRescore ? 1 : 0;
		ScheduledRescore = Rabbit.NextEvaluationTime;
	}

	TestTrue(TEXT("Thirsty at the start, the creature drinks, and the drink succeeds"), DrinkEndFrame != INDEX_NONE);
	TestEqual(TEXT("The plan ends and is replaced in the same frame: satisfied, the creature drops the goal at once"), GoalDroppedFrame, DrinkEndFrame);
	TestTrue(TEXT("Thirst grows back past the threshold, so Hydrated turns false"), ThirstyAgainFrame != INDEX_NONE);
	TestEqual(TEXT("The creature re-scores in that frame, not at its next scheduled re-score"), GoalChosenAgainFrame, ThirstyAgainFrame);
	TestTrue(TEXT("Yet it does not re-score every frame: about 16 re-scores in 7 seconds, not 70"), Rescores > 0 && Rescores <= 20);
	TestEqual(TEXT("The new plan's first action starts on the next frame"), SecondDrinkStartFrame, GoalChosenAgainFrame + 1);
	TestEqual(TEXT("So it drinks again"), Calls.Starts, 2);
	TestTrue(TEXT("And the second drink succeeds too"), Calls.Ends == 2 && Calls.LastEnd == EEcoActionEnd::Succeeded);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_IdleFallbackRescoresOnTimerOnly, EcoSimTests::FTestBase, "EcoSim.Agents.Update.IdleFallbackRescoresOnTimerOnly", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_IdleFallbackRescoresOnTimerOnly::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit;
	Rabbit.Definitions.Goals.AddDefaulted_GetRef().Weight = 0.2f;
	Rabbit.Planning.Build(Rabbit.Definitions);
	FEcoPlanScratch Scratch;

	int32 Rescores = 0;
	bool bAlwaysHasGoal = true;
	double ScheduledRescore = Rabbit.NextEvaluationTime;
	for (int32 Frame = 0; Frame < 40; ++Frame)
	{
		RunFrames(Rabbit, Scratch, Frame, Frame + 1);
		Rescores += Rabbit.NextEvaluationTime != ScheduledRescore ? 1 : 0;
		ScheduledRescore = Rabbit.NextEvaluationTime;
		bAlwaysHasGoal = bAlwaysHasGoal && Rabbit.GoalMemory.CurrentGoal == 0;
	}

	TestTrue(TEXT("A fallback with nothing to do is the creature's goal on every frame"), bAlwaysHasGoal);
	TestTrue(TEXT("Its empty plan asks for no re-score, so 4 seconds hold one re-score per half second, not one per frame"), Rescores > 0 && Rescores <= 8);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_FailingActionRetriedOncePerInterval, EcoSimTests::FTestBase, "EcoSim.Agents.Update.FailingActionRetriedOncePerInterval", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_FailingActionRetriedOncePerInterval::RunTest(const FString& Parameters)
{
	FEcoAgentState Rabbit;
	FEcoGoalDefinition& Quench = Rabbit.Definitions.Goals.AddDefaulted_GetRef();
	Quench.RequiredFacts.AddTag(TAG_UpdateTest_Hydrated);

	FEcoTestActionCalls Calls;
	FEcoTestAction Drink;
	Drink.Calls = &Calls;
	Drink.TicksToFinish = 0;
	Drink.bFails = true;
	Drink.EffectsTrue.AddTag(TAG_UpdateTest_Hydrated);
	Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Drink));
	Rabbit.Planning.Build(Rabbit.Definitions);
	FEcoPlanScratch Scratch;

	RunFrames(Rabbit, Scratch, 0, 20);

	TestTrue(TEXT("A Drink that fails as it starts is retried"), Calls.Starts > 1);
	TestTrue(TEXT("But at most once per half-second re-score interval: 4 times in 2 seconds, not every other frame"), Calls.Starts <= 4);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_FailingGoalDoesNotStarveAnother, EcoSimTests::FTestBase, "EcoSim.Agents.Update.FailingGoalDoesNotStarveAnother", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_FailingGoalDoesNotStarveAnother::RunTest(const FString& Parameters)
{
	FEcoAgentState Fox;
	FEcoGoalDefinition& Hunt = Fox.Definitions.Goals.AddDefaulted_GetRef();
	Hunt.RequiredFacts.AddTag(TAG_UpdateTest_Fed);
	Hunt.Weight = 20.f;
	FEcoGoalDefinition& Quench = Fox.Definitions.Goals.AddDefaulted_GetRef();
	Quench.RequiredFacts.AddTag(TAG_UpdateTest_Hydrated);

	FEcoTestActionCalls ChaseCalls;
	FEcoTestAction Chase;
	Chase.Calls = &ChaseCalls;
	Chase.TicksToFinish = 0;
	Chase.bFails = true;
	Chase.EffectsTrue.AddTag(TAG_UpdateTest_Fed);
	FEcoTestActionCalls DrinkCalls;
	FEcoTestAction Drink;
	Drink.Calls = &DrinkCalls;
	Drink.TicksToFinish = 20;
	Drink.EffectsTrue.AddTag(TAG_UpdateTest_Hydrated);
	Fox.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Chase));
	Fox.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Drink));
	Fox.Planning.Build(Fox.Definitions);
	FEcoPlanScratch Scratch;

	// Hunt's Chase fails as it starts. Even held back (20 x 0.1 = 2),
	// Hunt outranks Quench at every re-score while the 2-second Drink runs.
	RunFrames(Fox, Scratch, 0, 30);

	TestEqual(TEXT("The held-back Hunt never interrupts the Drink, so it starts once"), DrinkCalls.Starts, 1);
	TestTrue(TEXT("And finishes"), DrinkCalls.Ends == 1 && DrinkCalls.LastEnd == EEcoActionEnd::Succeeded);
	TestTrue(TEXT("Hunt is tried again once the fox is free"), ChaseCalls.Starts > 1);
	return true;
}

namespace
{
	/**
	 * Adds an agent to Store that follows a plan of one test action
	 * taking TicksToFinish ticks and making Fed true; it never re-scores.
	 */
	FEcoAgentHandle AddCreatureRunningAction(FEcoAgentStore& Store, FEcoTestActionCalls& Calls, const int32 TicksToFinish)
	{
		FEcoTestAction Action;
		Action.TicksToFinish = TicksToFinish;
		Action.Calls = &Calls;
		Action.EffectsTrue.AddTag(TAG_UpdateTest_Fed);
		FEcoAgentDefinitions Definitions;
		Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
		Definitions.Goals.AddDefaulted();
		const FEcoAgentHandle Handle = Store.Add(Definitions, 0.0);

		FEcoAgentState& State = *Store.Find(Handle);
		FEcoPlanActionIndices Plan;
		Plan.Add(0);
		State.RunningPlan = { .Goal = 0, .Cursor = FEcoPlanCursor(Plan) };
		State.NextEvaluationTime = 100.0;
		return Handle;
	}

	/** The agent's test action, to give it callbacks. */
	FEcoTestAction& GetTestAction(FEcoAgentStore& Store, const FEcoAgentHandle& Handle)
	{
		return Store.Find(Handle)->Definitions.Actions[0].GetMutable<FEcoTestAction>();
	}

	/** A callback that removes the agent Handle names from Store, as an action killing or eating it would. */
	TFunction<void(FEcoActionContext&)> MakeRemoval(FEcoAgentStore& Store, const FEcoAgentHandle Handle)
	{
		return [&Store, Handle](FEcoActionContext& Context) { EcoAgentUpdate::Remove(Store, Handle, Context.Now, nullptr); };
	}

	/** Updates every agent in Store for frame Frame, as the subsystem's tick does. */
	void TickStore(FEcoAgentStore& Store, FEcoPlanScratch& Scratch, const int32 Frame)
	{
		Store.ForEach([&Scratch, Frame](FEcoAgentState& State) { EcoAgentUpdate::Tick(State, Scratch, Frame * FrameSeconds, FrameDelta, nullptr, nullptr); });
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_RemoveEndsRunningActionAtOnce, EcoSimTests::FTestBase, "EcoSim.Agents.Update.RemoveEndsRunningActionAtOnce", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_RemoveEndsRunningActionAtOnce::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls Calls;
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, Calls, 10);
	TickStore(Store, Scratch, 0);

	TestTrue(TEXT("Removing a creature outside the update succeeds"), EcoAgentUpdate::Remove(Store, Rabbit, 0.05, nullptr));
	TestTrue(TEXT("Its running action ends at once, as aborted, while what it holds still exists"), Calls.Ends == 1 && Calls.LastEnd == EEcoActionEnd::Aborted);
	TestNull(TEXT("And the creature is gone"), Store.Find(Rabbit));
	TestFalse(TEXT("Removing it again fails"), EcoAgentUpdate::Remove(Store, Rabbit, 0.06, nullptr));
	TestEqual(TEXT("And ends nothing more"), Calls.Ends, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_RemoveByAHandleItsEndChanges, EcoSimTests::FTestBase, "EcoSim.Agents.Update.RemoveByAHandleItsEndChanges", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_RemoveByAHandleItsEndChanges::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls RabbitCalls;
	FEcoTestActionCalls FoxCalls;
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, RabbitCalls, 10);
	const FEcoAgentHandle Fox = AddCreatureRunningAction(Store, FoxCalls, 10);
	TArray<FEcoAgentHandle> Herd = { Rabbit, Fox };
	GetTestAction(Store, Rabbit).OnEnd = [&Herd](FEcoActionContext&) { Herd.RemoveAt(0); };
	TickStore(Store, Scratch, 0);

	TestTrue(TEXT("Removing a creature by a handle kept in a list succeeds"), EcoAgentUpdate::Remove(Store, Herd[0], 0.05, nullptr));
	TestNull(TEXT("It removes the creature the handle named when the call began"), Store.Find(Rabbit));
	TestNotNull(TEXT("Not the one its action's End left in that place of the list"), Store.Find(Fox));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_ActionRemovingItsOwnCreature, EcoSimTests::FTestBase, "EcoSim.Agents.Update.ActionRemovingItsOwnCreature", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_ActionRemovingItsOwnCreature::RunTest(const FString& Parameters)
{
	using FCallback = TFunction<void(FEcoActionContext&)> FEcoTestAction::*;
	struct FCase
	{
		FCallback Callback;
		const TCHAR* Name;
		EEcoActionEnd ExpectedEnd;
	};

	// Removed from inside End, the action is already ending with its own result, so End is not called again as aborted.
	const FCase Cases[] = { { &FEcoTestAction::OnStart, TEXT("Start"), EEcoActionEnd::Aborted }, { &FEcoTestAction::OnTick, TEXT("Tick"), EEcoActionEnd::Aborted }, { &FEcoTestAction::OnEnd, TEXT("End"), EEcoActionEnd::Succeeded } };
	for (const FCase& Case : Cases)
	{
		FEcoAgentStore Store;
		FEcoPlanScratch Scratch;
		FEcoTestActionCalls Calls;
		const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, Calls, 1);
		GetTestAction(Store, Rabbit).*Case.Callback = MakeRemoval(Store, Rabbit);

		// The agent's state is wiped when the loop ends, so its facts are read right after its own update.
		bool bFedEver = false;
		const auto TickAndWatchFed = [&Store, &Scratch, &bFedEver](const int32 Frame)
		{
			Store.ForEach([&Scratch, &bFedEver, Frame](FEcoAgentState& State)
			{
				EcoAgentUpdate::Tick(State, Scratch, Frame * FrameSeconds, FrameDelta, nullptr, nullptr);
				bFedEver = bFedEver || State.Planning.Facts.Get(State.Planning.Registry.Find(TAG_UpdateTest_Fed));
			});
		};

		// Frame 0 starts the action, frame 1 ticks it to success and ends it, frame 2 would start nothing anyway.
		TickAndWatchFed(0);
		TickAndWatchFed(1);
		TickAndWatchFed(2);

		AddInfo(FString::Printf(TEXT("Removed from inside %s"), Case.Name));
		TestEqual(TEXT("The action ends once"), Calls.Ends, 1);
		TestTrue(TEXT("As aborted, unless the removal came from End itself"), Calls.LastEnd == Case.ExpectedEnd);
		TestFalse(TEXT("Its effect is never applied: once its creature is removed, its result no longer counts"), bFedEver);
		TestFalse(TEXT("Never inside one of its own calls"), Calls.bCallInsideCall);
		TestTrue(TEXT("And is never started or ticked again"), Calls.Starts == 1 && Calls.Ticks <= 1);
		TestTrue(TEXT("The creature is gone"), Store.Find(Rabbit) == nullptr && Store.Num() == 0);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_ActionRemovingAnotherCreature, EcoSimTests::FTestBase, "EcoSim.Agents.Update.ActionRemovingAnotherCreature", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_ActionRemovingAnotherCreature::RunTest(const FString& Parameters)
{
	for (const bool bRabbitFirst : { false, true })
	{
		FEcoAgentStore Store;
		FEcoPlanScratch Scratch;
		FEcoTestActionCalls FoxCalls;
		FEcoTestActionCalls RabbitCalls;
		// Slots are updated in the order the agents were added.
		FEcoAgentHandle Rabbit;
		FEcoAgentHandle Fox;
		if (bRabbitFirst)
		{
			Rabbit = AddCreatureRunningAction(Store, RabbitCalls, 10);
			Fox = AddCreatureRunningAction(Store, FoxCalls, 10);
		}
		else
		{
			Fox = AddCreatureRunningAction(Store, FoxCalls, 10);
			Rabbit = AddCreatureRunningAction(Store, RabbitCalls, 10);
		}

		// The fox eats the rabbit on its first tick, in frame 1.
		GetTestAction(Store, Fox).OnTick = MakeRemoval(Store, Rabbit);
		TickStore(Store, Scratch, 0);
		TickStore(Store, Scratch, 1);
		TickStore(Store, Scratch, 2);

		AddInfo(bRabbitFirst ? TEXT("The rabbit's turn comes before the fox's") : TEXT("The rabbit's turn comes after the fox's"));
		TestTrue(TEXT("The rabbit's action ends once, as aborted"), RabbitCalls.Ends == 1 && RabbitCalls.LastEnd == EEcoActionEnd::Aborted);
		TestEqual(TEXT("Ticked only if its turn came before the fox's, and never after it was eaten"), RabbitCalls.Ticks, bRabbitFirst ? 1 : 0);
		TestNull(TEXT("The rabbit is gone"), Store.Find(Rabbit));
		TestTrue(TEXT("The fox carries on"), FoxCalls.Ticks == 2 && FoxCalls.Ends == 0);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_RemovingAgainFromAbortedEnd, EcoSimTests::FTestBase, "EcoSim.Agents.Update.RemovingAgainFromAbortedEnd", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_RemovingAgainFromAbortedEnd::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls Calls;
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, Calls, 10);
	TickStore(Store, Scratch, 0);
	GetTestAction(Store, Rabbit).OnEnd = MakeRemoval(Store, Rabbit);

	TestTrue(TEXT("Outside the update, the outer removal succeeds although End removes the creature again"), EcoAgentUpdate::Remove(Store, Rabbit, 0.05, nullptr));
	TestEqual(TEXT("End runs once"), Calls.Ends, 1);
	TestTrue(TEXT("And the creature is gone"), Store.Find(Rabbit) == nullptr && Store.Num() == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_NestedRemovals, EcoSimTests::FTestBase, "EcoSim.Agents.Update.NestedRemovals", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_NestedRemovals::RunTest(const FString& Parameters)
{
	for (const bool bInsideLoop : { false, true })
	{
		FEcoAgentStore Store;
		FEcoPlanScratch Scratch;
		FEcoTestActionCalls FoxCalls;
		FEcoTestActionCalls RabbitCalls;
		const FEcoAgentHandle Fox = AddCreatureRunningAction(Store, FoxCalls, 10);
		const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, RabbitCalls, 10);
		TickStore(Store, Scratch, 0);

		// Each one's End removes the other, as two agents that kill each other would.
		GetTestAction(Store, Fox).OnEnd = MakeRemoval(Store, Rabbit);
		GetTestAction(Store, Rabbit).OnEnd = MakeRemoval(Store, Fox);
		if (bInsideLoop)
		{
			bool bRemoved = false;
			Store.ForEach([&Store, &bRemoved, Fox](FEcoAgentState& State)
			{
				if (!bRemoved)
				{
					bRemoved = true;
					EcoAgentUpdate::Remove(Store, Fox, 0.05, nullptr);
				}
			});
		}
		else
		{
			EcoAgentUpdate::Remove(Store, Fox, 0.05, nullptr);
		}

		AddInfo(bInsideLoop ? TEXT("Removed during the store's loop") : TEXT("Removed outside the loop"));
		TestTrue(TEXT("Each action ends once, as aborted"), FoxCalls.Ends == 1 && FoxCalls.LastEnd == EEcoActionEnd::Aborted && RabbitCalls.Ends == 1 && RabbitCalls.LastEnd == EEcoActionEnd::Aborted);
		TestTrue(TEXT("Never inside one of its own calls"), !FoxCalls.bCallInsideCall && !RabbitCalls.bCallInsideCall);
		TestTrue(TEXT("And both creatures are gone"), Store.Find(Fox) == nullptr && Store.Find(Rabbit) == nullptr && Store.Num() == 0);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_RemovalHoldsStoreChanges, EcoSimTests::FTestBase, "EcoSim.Agents.Update.RemovalHoldsStoreChanges", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_RemovalHoldsStoreChanges::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls RabbitCalls;
	FEcoTestActionCalls FoxCalls;
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, RabbitCalls, 10);
	const FEcoAgentHandle Fox = AddCreatureRunningAction(Store, FoxCalls, 10);
	TickStore(Store, Scratch, 0);
	const FEcoAgentState* const FoxState = Store.Find(Fox);

	// The rabbit's End gives birth to a cub, then kills the fox, while the rabbit is removed outside the store's loop.
	FEcoAgentHandle Cub;
	bool bCubFoundDuringEnd = true;
	int32 CountAfterBirth = 0;
	bool bFoxStateKeptDuringEnd = false;
	GetTestAction(Store, Rabbit).OnEnd = [&](FEcoActionContext& Context)
	{
		Cub = Store.Add(FEcoAgentDefinitions(), Context.Now);
		bCubFoundDuringEnd = Store.Find(Cub) != nullptr;
		CountAfterBirth = Store.Num();
		EcoAgentUpdate::Remove(Store, Fox, Context.Now, nullptr);
		bFoxStateKeptDuringEnd = FoxState->Handle == Fox;
	};

	EcoAgentUpdate::Remove(Store, Rabbit, 0.05, nullptr);

	TestFalse(TEXT("During the removal, the cub is not found yet"), bCubFoundDuringEnd);
	TestEqual(TEXT("Nor counted"), CountAfterBirth, 2);
	TestTrue(TEXT("The fox's action ends at once, as aborted"), FoxCalls.Ends == 1 && FoxCalls.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("But its slot is freed only when the removal returns, so the store never changes under the rabbit's End"), bFoxStateKeptDuringEnd);
	const FEcoAgentState* const CubState = Store.Find(Cub);
	TestTrue(TEXT("Once the removal returns, the cub exists under the handle Add returned"), CubState != nullptr && CubState->Handle == Cub);
	TestTrue(TEXT("And the rabbit and the fox are gone"), Store.Find(Rabbit) == nullptr && Store.Find(Fox) == nullptr && Store.Num() == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_LoopInsideRemovalIsSkipped, EcoSimTests::FTestBase, "EcoSim.Agents.Update.LoopInsideRemovalIsSkipped", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_LoopInsideRemovalIsSkipped::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls RabbitCalls;
	FEcoTestActionCalls FoxCalls;
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, RabbitCalls, 10);
	AddCreatureRunningAction(Store, FoxCalls, 10);
	TickStore(Store, Scratch, 0);

	// Updating the store from the rabbit's End would apply the removal's held changes when the loop ended.
	GetTestAction(Store, Rabbit).OnEnd = [&Store, &Scratch](FEcoActionContext& Context) { TickStore(Store, Scratch, 1); };
	// Only swallowed, not counted: an ensure fires once per session,
	// so a count would fail on a second run in the same editor.
	AddExpectedMessagePlain(TEXT("inside another loop or a removal; it was skipped"), ELogVerbosity::Warning);
	const FEnsureScope NestedLoop([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("inside another loop or a removal")) != nullptr; });
	EcoAgentUpdate::Remove(Store, Rabbit, 0.05, nullptr);

	TestEqual(TEXT("A loop started inside a removal is skipped: the fox is not ticked"), FoxCalls.Ticks, 0);
	TestTrue(TEXT("The removal still completes"), Store.Find(Rabbit) == nullptr && Store.Num() == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_NestedRemovalsBothSucceed, EcoSimTests::FTestBase, "EcoSim.Agents.Update.NestedRemovalsBothSucceed", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_NestedRemovalsBothSucceed::RunTest(const FString& Parameters)
{
	for (const bool bInsideLoop : { false, true })
	{
		FEcoAgentStore Store;
		FEcoPlanScratch Scratch;
		FEcoTestActionCalls FoxCalls;
		FEcoTestActionCalls RabbitCalls;
		const FEcoAgentHandle Fox = AddCreatureRunningAction(Store, FoxCalls, 10);
		const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, RabbitCalls, 10);
		TickStore(Store, Scratch, 0);

		// The rabbit's End removes the rabbit again, as an action that kills its own agent would.
		bool bInnerRemoved = false;
		GetTestAction(Store, Rabbit).OnEnd = [&Store, &bInnerRemoved, Rabbit](FEcoActionContext& Context) { bInnerRemoved = EcoAgentUpdate::Remove(Store, Rabbit, Context.Now, nullptr); };
		bool bOuterRemoved = false;
		if (bInsideLoop)
		{
			// The fox eats the rabbit on its next tick.
			GetTestAction(Store, Fox).OnTick = [&Store, &bOuterRemoved, Rabbit](FEcoActionContext& Context) { bOuterRemoved = EcoAgentUpdate::Remove(Store, Rabbit, Context.Now, nullptr); };
			TickStore(Store, Scratch, 1);
		}
		else
		{
			bOuterRemoved = EcoAgentUpdate::Remove(Store, Rabbit, 0.05, nullptr);
		}

		AddInfo(bInsideLoop ? TEXT("The fox removes the rabbit during the store's loop") : TEXT("The rabbit is removed outside the loop"));
		TestTrue(TEXT("Both removals report success: each found the rabbit alive when it began"), bOuterRemoved && bInnerRemoved);
		TestTrue(TEXT("The rabbit's action ends once"), RabbitCalls.Ends == 1);
		TestTrue(TEXT("And the rabbit is gone"), Store.Find(Rabbit) == nullptr && Store.Num() == 1);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_RemovingCreatureAddedInSameHold, EcoSimTests::FTestBase, "EcoSim.Agents.Update.RemovingCreatureAddedInSameHold", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_RemovingCreatureAddedInSameHold::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls FoxCalls;
	const FEcoAgentHandle Fox = AddCreatureRunningAction(Store, FoxCalls, 10);
	TickStore(Store, Scratch, 0);

	// An egg is laid and eaten during the fox's tick, before the loop ends and the egg is created.
	FEcoAgentHandle Egg;
	bool bFirstRemoved = false;
	bool bSecondRemoved = true;
	GetTestAction(Store, Fox).OnTick = [&](FEcoActionContext& Context)
	{
		Egg = Store.Add(FEcoAgentDefinitions(), Context.Now);
		bFirstRemoved = EcoAgentUpdate::Remove(Store, Egg, Context.Now, nullptr);
		bSecondRemoved = EcoAgentUpdate::Remove(Store, Egg, Context.Now, nullptr);
	};
	TickStore(Store, Scratch, 1);

	TestTrue(TEXT("Removing a creature added in the same hold succeeds, though Find cannot see it yet: it is cancelled"), bFirstRemoved);
	TestFalse(TEXT("Removing it a second time fails"), bSecondRemoved);
	TestTrue(TEXT("It never joins the store"), Store.Find(Egg) == nullptr && Store.Num() == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_AddedFromNestedRemovalWaitsForLoop, EcoSimTests::FTestBase, "EcoSim.Agents.Update.AddedFromNestedRemovalWaitsForLoop", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_AddedFromNestedRemovalWaitsForLoop::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls FoxCalls;
	FEcoTestActionCalls RabbitCalls;
	const FEcoAgentHandle Fox = AddCreatureRunningAction(Store, FoxCalls, 10);
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, RabbitCalls, 10);
	TickStore(Store, Scratch, 0);

	// The fox eats the rabbit on its next tick; the rabbit's aborted End gives birth to a kit.
	FEcoAgentHandle Kit;
	GetTestAction(Store, Rabbit).OnEnd = [&Store, &Kit](FEcoActionContext& Context) { Kit = Store.Add(FEcoAgentDefinitions(), Context.Now); };
	bool bKitFoundAfterRemoval = true;
	GetTestAction(Store, Fox).OnTick = [&](FEcoActionContext& Context)
	{
		EcoAgentUpdate::Remove(Store, Rabbit, Context.Now, nullptr);
		bKitFoundAfterRemoval = Store.Find(Kit) != nullptr;
	};

	// The same loop TickStore runs, also noting every agent it visits.
	TArray<FEcoAgentHandle> Visited;
	Store.ForEach([&](FEcoAgentState& State)
	{
		Visited.Add(State.Handle);
		EcoAgentUpdate::Tick(State, Scratch, 1 * FrameSeconds, FrameDelta, nullptr, nullptr);
	});

	TestFalse(TEXT("The removal nested in the loop returns without creating the kit: holds nest, and the loop is the outermost"), bKitFoundAfterRemoval);
	TestFalse(TEXT("So the kit is not updated in the frame it is born"), Visited.Contains(Kit));
	TestTrue(TEXT("Once the loop ends, the kit exists, and the rabbit is gone"), Store.Find(Kit) != nullptr && Store.Find(Rabbit) == nullptr && Store.Num() == 2);
	return true;
}

namespace
{
	/**
	 * Swallows the ensure a removal raises when it cannot free an agent inside
	 * one of its action calls; not counted, as an ensure fires once per session.
	 */
	bool IsWaitingRemoval(const FEnsureHandlerArgs& Args)
	{
		return FCString::Strstr(Args.Message, TEXT("waits for the next hold to free it")) != nullptr;
	}

	/** Runs one loop over Store, as the subsystem's tick does, and returns the agents it visited. */
	TArray<FEcoAgentHandle> TickStoreNotingVisits(FEcoAgentStore& Store, FEcoPlanScratch& Scratch, const int32 Frame)
	{
		TArray<FEcoAgentHandle> Visited;
		Store.ForEach([&](FEcoAgentState& State)
		{
			Visited.Add(State.Handle);
			EcoAgentUpdate::Tick(State, Scratch, Frame * FrameSeconds, FrameDelta, nullptr, nullptr);
		});

		return Visited;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_SelfRemovalOutsideHoldWaits, EcoSimTests::FTestBase, "EcoSim.Agents.Update.SelfRemovalOutsideHoldWaits", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_SelfRemovalOutsideHoldWaits::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls Calls;
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, Calls, 10);
	TickStore(Store, Scratch, 0);

	// The rabbit's Tick removes the rabbit; its End notes whether the state it runs on is still whole.
	GetTestAction(Store, Rabbit).OnTick = MakeRemoval(Store, Rabbit);
	bool bStateWholeAtEnd = false;
	GetTestAction(Store, Rabbit).OnEnd = [&bStateWholeAtEnd, Rabbit](FEcoActionContext& Context)
	{
		bStateWholeAtEnd = Context.State.Handle == Rabbit && Context.State.Definitions.Actions.Num() == 1;
	};

	// Breaks the rule on purpose: the action call runs outside any hold, so the removal nested in it is the outermost.
	AddExpectedMessagePlain(TEXT("waits for the next hold to free it"), ELogVerbosity::Warning);
	const FEnsureScope Waiting(IsWaitingRemoval);
	EcoPlanExecution::Tick(*Store.Find(Rabbit), 1 * FrameSeconds, FrameDelta, nullptr, nullptr);

	TestTrue(TEXT("The action still ends once, as aborted, after its Tick returns"), Calls.Ends == 1 && Calls.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("On state the removal did not free"), bStateWholeAtEnd);
	TestTrue(TEXT("Afterwards the rabbit is not found or counted"), Store.Find(Rabbit) == nullptr && Store.Num() == 0);
	TestFalse(TEXT("Nor visited by the next loop"), TickStoreNotingVisits(Store, Scratch, 2).Contains(Rabbit));
	TestEqual(TEXT("Which frees it: the next creature takes its slot"), Store.Add(FEcoAgentDefinitions(), 0.3).Index, Rabbit.Index);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_DirectStoreRemovalDuringActionWaits, EcoSimTests::FTestBase, "EcoSim.Agents.Update.DirectStoreRemovalDuringActionWaits", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_DirectStoreRemovalDuringActionWaits::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls Calls;
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, Calls, 10);
	TickStore(Store, Scratch, 0);

	// The rabbit's Tick removes it from the store directly, skipping EcoAgentUpdate::Remove, outside any hold.
	bool bRemoved = false;
	bool bStateWholeAfterRemoval = false;
	GetTestAction(Store, Rabbit).OnTick = [&Store, &bRemoved, &bStateWholeAfterRemoval, Rabbit](FEcoActionContext& Context)
	{
		bRemoved = Store.Remove(Rabbit);
		bStateWholeAfterRemoval = Context.State.Handle == Rabbit && Context.State.Definitions.Actions.Num() == 1 && Context.InstanceData.IsValid();
	};
	AddExpectedMessagePlain(TEXT("waits for the next hold to free it"), ELogVerbosity::Warning);
	const FEnsureScope Waiting(IsWaitingRemoval);
	EcoPlanExecution::Tick(*Store.Find(Rabbit), 1 * FrameSeconds, FrameDelta, nullptr, nullptr);

	TestTrue(TEXT("The removal reports success"), bRemoved);
	TestTrue(TEXT("But leaves the state the Tick still runs on whole"), bStateWholeAfterRemoval);
	TestTrue(TEXT("Afterwards the rabbit is not found or counted"), Store.Find(Rabbit) == nullptr && Store.Num() == 0);
	TestFalse(TEXT("Nor visited by the next loop"), TickStoreNotingVisits(Store, Scratch, 2).Contains(Rabbit));
	TestEqual(TEXT("Which frees it: the next creature takes its slot"), Store.Add(FEcoAgentDefinitions(), 0.3).Index, Rabbit.Index);
	TestEqual(TEXT("A direct store removal never ends the action: only EcoAgentUpdate::Remove does"), Calls.Ends, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_AddWaitsWhileRemovedCreatureIsInCall, EcoSimTests::FTestBase, "EcoSim.Agents.Update.AddWaitsWhileRemovedCreatureIsInCall", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_AddWaitsWhileRemovedCreatureIsInCall::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls FoxCalls;
	FEcoTestActionCalls RabbitCalls;
	const FEcoAgentHandle Fox = AddCreatureRunningAction(Store, FoxCalls, 10);
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, RabbitCalls, 10);
	TickStore(Store, Scratch, 0);

	// The fox's Tick removes the rabbit;
	// the rabbit's aborted End lays an egg and removes the fox, still inside its Tick.
	FEcoAgentHandle Egg;
	GetTestAction(Store, Rabbit).OnEnd = [&Store, &Egg, Fox](FEcoActionContext& Context)
	{
		Egg = Store.Add(FEcoAgentDefinitions(), Context.Now);
		EcoAgentUpdate::Remove(Store, Fox, Context.Now, nullptr);
	};

	// Whether the egg exists once the removal returns: creating it appends a slot, which can move the fox's state.
	bool bEggFoundDuringFoxTick = true;
	bool bFoxStateWhole = false;
	GetTestAction(Store, Fox).OnTick = [&Store, &Egg, &bEggFoundDuringFoxTick, &bFoxStateWhole, Fox, Rabbit](FEcoActionContext& Context)
	{
		EcoAgentUpdate::Remove(Store, Rabbit, Context.Now, nullptr);
		bEggFoundDuringFoxTick = Store.Find(Egg) != nullptr;
		bFoxStateWhole = Context.State.Handle == Fox && Context.State.Definitions.Actions.Num() == 1 && Context.InstanceData.IsValid();
	};

	// Breaks the rule on purpose: the fox's Tick runs outside any hold, so the rabbit's removal is the outermost.
	AddExpectedMessagePlain(TEXT("waits for the next hold to free it"), ELogVerbosity::Warning);
	const FEnsureScope Waiting(IsWaitingRemoval);
	EcoPlanExecution::Tick(*Store.Find(Fox), 1 * FrameSeconds, FrameDelta, nullptr, nullptr);

	TestFalse(TEXT("The removal keeps the fox for its Tick and creates no creature while that Tick runs"), bEggFoundDuringFoxTick);
	TestTrue(TEXT("So the fox's state stays whole"), bFoxStateWhole);
	TestTrue(TEXT("The fox's action ends once, as aborted, after its Tick returns"), FoxCalls.Ends == 1 && FoxCalls.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("The egg still waits after the Tick: nothing has applied it"), Store.Find(Egg) == nullptr && Store.Num() == 0);

	const TArray<FEcoAgentHandle> Visited = TickStoreNotingVisits(Store, Scratch, 2);
	TestFalse(TEXT("The next loop visits neither the fox nor the egg"), Visited.Contains(Fox) || Visited.Contains(Egg));
	TestTrue(TEXT("Once it ends, the egg exists in the slot its handle names and the fox is gone"), Store.Find(Egg) != nullptr && Store.Find(Fox) == nullptr && Store.Num() == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_WaitingCreatureIsRemovedOnce, EcoSimTests::FTestBase, "EcoSim.Agents.Update.WaitingCreatureIsRemovedOnce", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_WaitingCreatureIsRemovedOnce::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls Calls;
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, Calls, 10);
	TickStore(Store, Scratch, 0);

	// Breaks the rule on purpose: the rabbit's Tick runs outside
	// any hold and removes the rabbit, which waits to be freed.
	GetTestAction(Store, Rabbit).OnTick = MakeRemoval(Store, Rabbit);
	AddExpectedMessagePlain(TEXT("waits for the next hold to free it"), ELogVerbosity::Warning);
	const FEnsureScope Waiting(IsWaitingRemoval);
	EcoPlanExecution::Tick(*Store.Find(Rabbit), 1 * FrameSeconds, FrameDelta, nullptr, nullptr);

	TestFalse(TEXT("Removing the waiting rabbit again from the store fails: it is already removed"), Store.Remove(Rabbit));
	TestFalse(TEXT("So does removing it through the update, which finds no action to end"), EcoAgentUpdate::Remove(Store, Rabbit, 1 * FrameSeconds, nullptr));
	TestEqual(TEXT("Its action ended once, after its Tick returned"), Calls.Ends, 1);

	// The rabbit is free here only because the EcoAgentUpdate::Remove above opened a hold,
	// whose apply freed it once out of its call. Without that call it would still wait,
	// so this Add would wait too (MustAddWait) and get a new index.
	TestEqual(TEXT("Freed once: the next creature takes its slot"), Store.Add(FEcoAgentDefinitions(), 0.2).Index, Rabbit.Index);
	TestEqual(TEXT("And the one after takes a new slot, not the same one again"), Store.Add(FEcoAgentDefinitions(), 0.2).Index, Rabbit.Index + 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_AddFromWaitingCreatureWaits, EcoSimTests::FTestBase, "EcoSim.Agents.Update.AddFromWaitingCreatureWaits", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_AddFromWaitingCreatureWaits::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls Calls;
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, Calls, 10);
	TickStore(Store, Scratch, 0);

	// The rabbit's Tick, outside any hold, removes the rabbit and then lays an egg straight into the store.
	FEcoAgentHandle Egg;
	bool bEggFoundDuringTick = true;
	GetTestAction(Store, Rabbit).OnTick = [&Store, &Egg, &bEggFoundDuringTick, Rabbit](FEcoActionContext& Context)
	{
		EcoAgentUpdate::Remove(Store, Rabbit, Context.Now, nullptr);
		Egg = Store.Add(FEcoAgentDefinitions(), Context.Now);
		bEggFoundDuringTick = Store.Find(Egg) != nullptr;
	};
	AddExpectedMessagePlain(TEXT("waits for the next hold to free it"), ELogVerbosity::Warning);
	const FEnsureScope Waiting(IsWaitingRemoval);
	EcoPlanExecution::Tick(*Store.Find(Rabbit), 1 * FrameSeconds, FrameDelta, nullptr, nullptr);

	TestFalse(TEXT("The egg is not created while the rabbit's Tick runs on its slot: creating it could move that slot"), bEggFoundDuringTick);
	TestNotEqual(TEXT("Nor does it take the waiting rabbit's slot"), Egg.Index, Rabbit.Index);
	TestTrue(TEXT("It still waits after the Tick"), Store.Find(Egg) == nullptr && Store.Num() == 0);

	TickStore(Store, Scratch, 2);
	TestTrue(TEXT("The next loop frees the rabbit and creates the egg"), Store.Find(Egg) != nullptr && Store.Find(Rabbit) == nullptr && Store.Num() == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_WaitingAddCanBeCancelled, EcoSimTests::FTestBase, "EcoSim.Agents.Update.WaitingAddCanBeCancelled", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_WaitingAddCanBeCancelled::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls Calls;
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, Calls, 10);
	TickStore(Store, Scratch, 0);

	// As above, the rabbit removes itself and lays an egg, which waits.
	FEcoAgentHandle Egg;
	GetTestAction(Store, Rabbit).OnTick = [&Store, &Egg, Rabbit](FEcoActionContext& Context)
	{
		EcoAgentUpdate::Remove(Store, Rabbit, Context.Now, nullptr);
		Egg = Store.Add(FEcoAgentDefinitions(), Context.Now);
	};
	AddExpectedMessagePlain(TEXT("waits for the next hold to free it"), ELogVerbosity::Warning);
	const FEnsureScope Waiting(IsWaitingRemoval);
	EcoPlanExecution::Tick(*Store.Find(Rabbit), 1 * FrameSeconds, FrameDelta, nullptr, nullptr);

	// Outside any hold, the egg's handle still cancels it, as during a hold.
	TestTrue(TEXT("Removing the waiting egg outside a hold cancels it"), Store.Remove(Egg));
	TestFalse(TEXT("Removing it a second time fails"), Store.Remove(Egg));

	TickStore(Store, Scratch, 2);
	TestTrue(TEXT("After the next loop the egg never joined the store"), Store.Find(Egg) == nullptr && Store.Num() == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_StillInCallAtSecondApplyIsKeptAgain, EcoSimTests::FTestBase, "EcoSim.Agents.Update.StillInCallAtSecondApplyIsKeptAgain", EcoSimTests::TestFlags)

bool FEcoAgentUpdateTest_StillInCallAtSecondApplyIsKeptAgain::RunTest(const FString& Parameters)
{
	FEcoAgentStore Store;
	FEcoPlanScratch Scratch;
	FEcoTestActionCalls FoxCalls;
	FEcoTestActionCalls RabbitCalls;
	const FEcoAgentHandle Fox = AddCreatureRunningAction(Store, FoxCalls, 10);
	const FEcoAgentHandle Rabbit = AddCreatureRunningAction(Store, RabbitCalls, 10);
	TickStore(Store, Scratch, 0);

	// The fox's Tick, outside any hold, removes the fox, then the rabbit: two removals, each applied when it returns.
	bool bFoxStateWholeAfterSecond = false;
	bool bRabbitGoneAfterSecond = false;
	GetTestAction(Store, Fox).OnTick = [&Store, &bFoxStateWholeAfterSecond, &bRabbitGoneAfterSecond, Fox, Rabbit](FEcoActionContext& Context)
	{
		EcoAgentUpdate::Remove(Store, Fox, Context.Now, nullptr);
		EcoAgentUpdate::Remove(Store, Rabbit, Context.Now, nullptr);
		bFoxStateWholeAfterSecond = Context.State.Handle == Fox && Context.State.Definitions.Actions.Num() == 1 && Context.InstanceData.IsValid();
		bRabbitGoneAfterSecond = Store.Find(Rabbit) == nullptr;
	};
	AddExpectedMessagePlain(TEXT("waits for the next hold to free it"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	const FEnsureScope Waiting(IsWaitingRemoval);
	EcoPlanExecution::Tick(*Store.Find(Fox), 1 * FrameSeconds, FrameDelta, nullptr, nullptr);

	TestTrue(TEXT("The second removal's apply still finds the fox in its Tick and keeps it, with a second warning"), bFoxStateWholeAfterSecond);
	TestTrue(TEXT("While it frees the rabbit, which is in no call"), bRabbitGoneAfterSecond && RabbitCalls.Ends == 1);
	TestTrue(TEXT("The fox's action ends once, as aborted, after its Tick returns"), FoxCalls.Ends == 1 && FoxCalls.LastEnd == EEcoActionEnd::Aborted);

	TickStore(Store, Scratch, 2);
	TestEqual(TEXT("The next loop frees the fox"), Store.Add(FEcoAgentDefinitions(), 0.3).Index, Fox.Index);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentLocationTest_FollowsItsActorAndOutlivesIt, EcoSimTests::FTestBase, "EcoSim.Agents.Location.FollowsItsActorAndOutlivesIt", EcoSimTests::TestFlags)

bool FEcoAgentLocationTest_FollowsItsActorAndOutlivesIt::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	ACharacter* const Body = TestWorld.World->SpawnActor<ACharacter>(FVector(100.0, 200.0, 300.0), FRotator::ZeroRotator);
	const FVector ToFeet(0.0, 0.0, -Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	FEcoAgentState Rabbit;
	Rabbit.Actor = Body;
	FEcoPlanScratch Scratch;
	const auto LocationAfterUpdate = [&](const double Now)
	{
		EcoAgentUpdate::Tick(Rabbit, Scratch, Now, FrameDelta, nullptr, nullptr);
		return Rabbit.Location.Get(FVector::ZeroVector);
	};

	TestEqual(TEXT("A Character's is at its feet, where its moves start, not its capsule's centre"), LocationAfterUpdate(0.0), Body->GetActorLocation() + ToFeet);
	Body->SetActorLocation(FVector(-400.0, 0.0, 300.0));
	const FVector Last = Body->GetActorLocation() + ToFeet;
	TestEqual(TEXT("Each update takes it again"), LocationAfterUpdate(0.1), Last);

	Body->Destroy();
	TestEqual(TEXT("With the actor gone, the agent stays where it was"), LocationAfterUpdate(0.2), Last);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentLocationTest_AnyPawnGivesItsNavAgentLocation, EcoSimTests::FTestBase, "EcoSim.Agents.Location.AnyPawnGivesItsNavAgentLocation", EcoSimTests::TestFlags)

bool FEcoAgentLocationTest_AnyPawnGivesItsNavAgentLocation::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	APawn* const Body = TestWorld.World->SpawnActor<APawn>();
	Body->SetRootComponent(NewObject<USceneComponent>(Body));
	Body->SetActorLocation(FVector(100.0, 200.0, 300.0));
	Body->BaseEyeHeight = 64.f;
	FEcoAgentState Rabbit;
	Rabbit.Actor = Body;

	Rabbit.UpdateLocation();
	TestEqual(TEXT("A pawn that is no Character is at its pivot lowered by its eye height"), Rabbit.Location.Get(FVector::ZeroVector), FVector(100.0, 200.0, 236.0));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentLocationTest_AnActorThatIsNoPawnGivesItsOwn, EcoSimTests::FTestBase, "EcoSim.Agents.Location.AnActorThatIsNoPawnGivesItsOwn", EcoSimTests::TestFlags)

bool FEcoAgentLocationTest_AnActorThatIsNoPawnGivesItsOwn::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	const FVector Place(100.0, 200.0, 300.0);
	AActor* const Body = TestWorld.World->SpawnActor<AActor>();
	Body->SetRootComponent(NewObject<USceneComponent>(Body));
	Body->SetActorLocation(Place);

	FEcoAgentStore Store;
	const FEcoAgentHandle Added = Store.Add({}, 0.0, nullptr, nullptr, Body);
	FEcoAgentHandle AddedInHold;
	Store.HoldChanges([&Store, &AddedInHold, Body] { AddedInHold = Store.Add({}, 0.0, nullptr, nullptr, Body); });
	const FEcoAgentHandle WithNoActor = Store.Add({}, 0.0);

	TestEqual(TEXT("An added agent has its actor's location at once"), Store.Find(Added)->Location.Get(FVector::ZeroVector), Place);
	TestEqual(TEXT("Also when its add waited"), Store.Find(AddedInHold)->Location.Get(FVector::ZeroVector), Place);
	TestFalse(TEXT("One with no actor has none until something sets it"), Store.Find(WithNoActor)->Location.IsSet());
	return true;
}

#endif
