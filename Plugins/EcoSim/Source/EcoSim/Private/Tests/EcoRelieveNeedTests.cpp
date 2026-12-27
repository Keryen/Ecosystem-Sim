// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_RelieveNeed.h"
#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoNeedState.h"
#include "EcoSimTests.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "StructUtils/InstancedStruct.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_RelieveTest_Thirst, "Need.Test.Relieve.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_RelieveTest_Hunger, "Need.Test.Relieve.Hunger");

	/** An agent with thirst as its only need, at Thirst at second 3 and growing by 0.05 per second. */
	FEcoAgentState MakeThirstyAgent(const float Thirst)
	{
		FEcoAgentState Agent;
		Agent.Needs.Add({ TAG_RelieveTest_Thirst, FEcoNeedState(Thirst, 0.05f, 3.0) });
		return Agent;
	}

	/** A Relieve Need action that lowers thirst by 0.1 per second, with its instance data. */
	struct FDrinkForTest
	{
		FDrinkForTest()
		{
			Action.Need = TAG_RelieveTest_Thirst;
			Action.SecondsToRelieve = 10.f;
			Data.InitializeAs(Action.GetInstanceDataType());
		}

		FEcoAction_RelieveNeed Action;
		FInstancedStruct Data;
	};

	/** Returns the agent's thirst at Now. */
	float GetThirst(const FEcoAgentState& Agent, const double Now)
	{
		return Agent.FindNeed(TAG_RelieveTest_Thirst)->GetValue(Now);
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoRelieveNeedTest_LowersTheNeedUntilDoneAt, EcoSimTests::FTestBase, "EcoSim.Actions.RelieveNeed.LowersTheNeedUntilDoneAt", EcoSimTests::TestFlags)

bool FEcoRelieveNeedTest_LowersTheNeedUntilDoneAt::RunTest(const FString& Parameters)
{
	FEcoAgentState Agent = MakeThirstyAgent(0.8f);
	FDrinkForTest Drink;
	Drink.Action.DoneAt = 0.35f;
	FEcoActionContext Context{ Agent, Drink.Data, nullptr, 3.0 };

	TestTrue(TEXT("With the need above Done At, it starts running"), Drink.Action.Start(Context).Status == EEcoActionStatus::Running);
	Context.Now = 7.0;
	TestTrue(TEXT("Four seconds in, it still runs"), Drink.Action.Tick(Context, 1.f).Status == EEcoActionStatus::Running);
	TestNearlyEqual(TEXT("At a tenth of Seconds To Relieve per second, without the need's own growth"), GetThirst(Agent, 7.0), 0.4f);
	Context.Now = 8.0;
	TestTrue(TEXT("Once the need is at Done At or below, it succeeds"), Drink.Action.Tick(Context, 1.f).Status == EEcoActionStatus::Succeeded);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoRelieveNeedTest_ReachesZero, EcoSimTests::FTestBase, "EcoSim.Actions.RelieveNeed.ReachesZero", EcoSimTests::TestFlags)

bool FEcoRelieveNeedTest_ReachesZero::RunTest(const FString& Parameters)
{
	FEcoAgentState Agent = MakeThirstyAgent(1.f);
	FDrinkForTest Drink;
	FEcoActionContext Context{ Agent, Drink.Data, nullptr, 3.0 };

	Drink.Action.Start(Context);
	Context.Now = 12.0;
	TestTrue(TEXT("Just before Seconds To Relieve, a desperate need is still being relieved"), Drink.Action.Tick(Context, 1.f).Status == EEcoActionStatus::Running);
	Context.Now = 13.5;
	TestTrue(TEXT("After them, the default Done At of 0 is reached"), Drink.Action.Tick(Context, 1.f).Status == EEcoActionStatus::Succeeded);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoRelieveNeedTest_NeedGrowsAgainHoweverItEnds, EcoSimTests::FTestBase, "EcoSim.Actions.RelieveNeed.NeedGrowsAgainHoweverItEnds", EcoSimTests::TestFlags)

bool FEcoRelieveNeedTest_NeedGrowsAgainHoweverItEnds::RunTest(const FString& Parameters)
{
	for (const EEcoActionEnd How : { EEcoActionEnd::Succeeded, EEcoActionEnd::Failed, EEcoActionEnd::Aborted })
	{
		FEcoAgentState Agent = MakeThirstyAgent(0.8f);
		FDrinkForTest Drink;
		FEcoActionContext Context{ Agent, Drink.Data, nullptr, 3.0 };

		Drink.Action.Start(Context);
		Context.Now = 5.0;
		Drink.Action.End(Context, How);

		const FString Ending = FString::Printf(TEXT("Ended as %d: "), static_cast<int32>(How));
		TestNearlyEqual(Ending + TEXT("what it relieved stays"), GetThirst(Agent, 5.0), 0.6f);
		TestNearlyEqual(Ending + TEXT("the need grows again at the rate it had before"), GetThirst(Agent, 7.0), 0.7f);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoRelieveNeedTest_LowNeedSucceedsAtStart, EcoSimTests::FTestBase, "EcoSim.Actions.RelieveNeed.LowNeedSucceedsAtStart", EcoSimTests::TestFlags)

bool FEcoRelieveNeedTest_LowNeedSucceedsAtStart::RunTest(const FString& Parameters)
{
	FEcoAgentState Agent = MakeThirstyAgent(0.2f);
	FDrinkForTest Drink;
	Drink.Action.DoneAt = 0.3f;
	FEcoActionContext Context{ Agent, Drink.Data, nullptr, 3.0 };

	TestTrue(TEXT("A need already below Done At has nothing to relieve"), Drink.Action.Start(Context).Status == EEcoActionStatus::Succeeded);
	Drink.Action.End(Context, EEcoActionEnd::Succeeded);
	TestNearlyEqual(TEXT("And it goes on growing at its own rate"), GetThirst(Agent, 4.0), 0.25f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoRelieveNeedTest_MissingNeedFails, EcoSimTests::FTestBase, "EcoSim.Actions.RelieveNeed.MissingNeedFails", EcoSimTests::TestFlags)

bool FEcoRelieveNeedTest_MissingNeedFails::RunTest(const FString& Parameters)
{
	FEcoAgentState Agent = MakeThirstyAgent(0.8f);
	FDrinkForTest Eat;
	Eat.Action.Need = TAG_RelieveTest_Hunger;
	Eat.Action.Label = TEXT("Eat");
	FEcoActionContext Context{ Agent, Eat.Data, nullptr, 3.0 };
	AddExpectedMessagePlain(TEXT("action Eat lowers Need.Test.Relieve.Hunger, a need the creature does not have"), ELogVerbosity::Warning);

	const FEcoActionResult Result = Eat.Action.Start(Context);
	Eat.Action.End(Context, EEcoActionEnd::Failed);

	TestTrue(TEXT("Relieving a need the agent does not have fails"), Result.Status == EEcoActionStatus::Failed);
	TestEqual(TEXT("With a reason the debugger can show"), Result.Reason, FName(TEXT("NeedMissing")));
	TestFalse(TEXT("Without blaming a target"), Result.bTargetFailed);
	TestNearlyEqual(TEXT("The needs it does have are left alone"), GetThirst(Agent, 4.0), 0.85f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoRelieveNeedTest_ZeroSecondsRelievesAtOnce, EcoSimTests::FTestBase, "EcoSim.Actions.RelieveNeed.ZeroSecondsRelievesAtOnce", EcoSimTests::TestFlags)

bool FEcoRelieveNeedTest_ZeroSecondsRelievesAtOnce::RunTest(const FString& Parameters)
{
	// Starts below 1, because a value that is not a number is clamped to 1 and would look right.
	FEcoAgentState Agent = MakeThirstyAgent(0.8f);
	FDrinkForTest Gulp;
	Gulp.Action.SecondsToRelieve = 0.f;
	FEcoActionContext Context{ Agent, Gulp.Data, nullptr, 3.0 };

	Gulp.Action.Start(Context);

	TestNearlyEqual(TEXT("Seconds To Relieve set to 0 from code leaves the need as it is when the action starts"), GetThirst(Agent, 3.0), 0.8f);
	TestNearlyEqual(TEXT("And the need is relieved by the next frame"), GetThirst(Agent, 3.01), 0.f);
	return true;
}

#endif
