// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoAgentUpdate.h"
#include "EcoPlanTypes.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_UpdateTest_Thirst, "Need.Test.Update.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_UpdateTest_Hydrated, "Fact.Test.Update.Hydrated");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_UpdateTest_Fed, "Fact.Test.Update.Fed");

	/** Simulation seconds between two frames. */
	constexpr double FrameSeconds = 0.1;

	/** Updates the creature once per frame, from frame First up to but not including frame Last. */
	void RunFrames(FEcoAgentState& State, FEcoPlanScratch& Scratch, const int32 First, const int32 Last)
	{
		for (int32 Frame = First; Frame < Last; ++Frame)
		{
			EcoAgentUpdate::Tick(State, Scratch, Frame * FrameSeconds, FrameSeconds);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_DrinksAgainWhenThirstReturns, "EcoSim.Agents.Update.DrinksAgainWhenThirstReturns", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_IdleFallbackRescoresOnTimerOnly, "EcoSim.Agents.Update.IdleFallbackRescoresOnTimerOnly", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_FailingActionRetriedOncePerInterval, "EcoSim.Agents.Update.FailingActionRetriedOncePerInterval", EcoSimTests::TestFlags)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoAgentUpdateTest_FailingGoalDoesNotStarveAnother, "EcoSim.Agents.Update.FailingGoalDoesNotStarveAnother", EcoSimTests::TestFlags)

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

	// Hunt's Chase fails as it starts. Even held back (20 x 0.1 = 2), Hunt outranks Quench at every re-score while the 2-second Drink runs.
	RunFrames(Fox, Scratch, 0, 30);

	TestEqual(TEXT("The held-back Hunt never interrupts the Drink, so it starts once"), DrinkCalls.Starts, 1);
	TestTrue(TEXT("And finishes"), DrinkCalls.Ends == 1 && DrinkCalls.LastEnd == EEcoActionEnd::Succeeded);
	TestTrue(TEXT("Hunt is tried again once the fox is free"), ChaseCalls.Starts > 1);
	return true;
}

#endif
