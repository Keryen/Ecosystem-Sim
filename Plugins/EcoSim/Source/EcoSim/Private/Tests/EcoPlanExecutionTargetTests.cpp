// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoGoalSelection.h"
#include "EcoPlanExecution.h"
#include "EcoPlanExecutionTestHelpers.h"
#include "EcoPlanTypes.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Targets/EcoTargetList.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	using EcoSimTests::GetPlanStatus;
	using EcoSimTests::GetTestTargets;
	using EcoSimTests::MakeActionCosting;
	using EcoSimTests::MakeActionMaking;
	using EcoSimTests::MakeCreatureChoosingGoal;
	using EcoSimTests::MakeGoal;
	using EcoSimTests::TestClover;
	using EcoSimTests::TestNearerClover;
	using EcoSimTests::TestOtherPond;
	using EcoSimTests::TestPond;

	/** Like MakeActionMaking, for an action that needs a target of Kind and finishes after one tick. */
	TInstancedStruct<FEcoAction> MakeTargetedActionMaking(FEcoTestActionCalls& Calls, const FGameplayTag Fact, const FGameplayTag Kind)
	{
		TInstancedStruct<FEcoAction> Action = MakeActionMaking(Calls, Fact, 1);
		Action.GetMutable().TargetKinds = FGameplayTagContainer(Kind);
		return Action;
	}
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
	EcoPlanExecution::UpdatePlan(NothingSelected, Scratch, 0.0, nullptr, GetTestTargets());
	TestEqual(TEXT("With no locomotion no plant is chosen, so the action that needs one is left out, and the costlier forage is planned"), NothingSelected.RunningPlan.Cursor.GetCurrentAction(), ForageIndex);

	for (const EEcoTargetSelectionOutcome Outcome : { EEcoTargetSelectionOutcome::NoLocomotion, EEcoTargetSelectionOutcome::NoLocation, EEcoTargetSelectionOutcome::NoneOfKind,
		EEcoTargetSelectionOutcome::NoneInRange, EEcoTargetSelectionOutcome::NoneReachable, EEcoTargetSelectionOutcome::CannotTell })
	{
		FEcoAgentState NoneChosen = MakeRabbit();
		NoneChosen.TargetSelections = { { .Outcome = Outcome } };
		EcoPlanExecution::UpdatePlan(NoneChosen, Scratch, 0.0, nullptr, GetTestTargets());
		TestEqual(FString::Printf(TEXT("Every outcome but Chosen leaves its action out (outcome %d)"), static_cast<int32>(Outcome)), NoneChosen.RunningPlan.Cursor.GetCurrentAction(), ForageIndex);
	}

	FEcoAgentState PlantChosen = MakeRabbit();
	PlantChosen.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestClover } };
	EcoPlanExecution::UpdatePlan(PlantChosen, Scratch, 0.0, nullptr, GetTestTargets());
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

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());

	const FEcoRunningPlan& Plan = Rabbit.RunningPlan;
	TestTrue(TEXT("Both goals are planned, and the best one's plan costs less"), GetPlanStatus(Rabbit, 1) == TOptional(EEcoPlanSearchStatus::Found) && Plan.Goal == 0 && Plan.Cursor.GetCurrentAction() == 1);
	TestTrue(TEXT("The debugger can still say that the failed plant was left out of it"), Plan.LeftOutReasons == TArray<EEcoLeftOutReason>({ EEcoLeftOutReason::TargetFailed, EEcoLeftOutReason::None, EEcoLeftOutReason::None }));
	return true;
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
	EcoPlanExecution::UpdatePlan(OnlyWater, Scratch, 0.0, nullptr, GetTestTargets());
	TestEqual(TEXT("A chosen pond does not count for the plant action"), OnlyWater.RunningPlan.Cursor.GetCurrentAction(), ForageIndex);

	FEcoAgentState OnlyPlant = MakeRabbit();
	OnlyPlant.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::NoneInRange }, { .Outcome = EEcoTargetSelectionOutcome::Chosen, .TargetHandle = TestClover } };
	EcoPlanExecution::UpdatePlan(OnlyPlant, Scratch, 0.0, nullptr, GetTestTargets());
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

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	if (!TestEqual(TEXT("The plan holds one target per set"), Rabbit.RunningPlan.TargetHandles.Num(), 2))
	{
		return false;
	}

	TestFalse(TEXT("The water's set is not used by the plan, so it holds no target"), Rabbit.RunningPlan.TargetHandles[0].IsSet());
	TestTrue(TEXT("The plan holds the clover chosen when it was made"), Rabbit.RunningPlan.TargetHandles[1] == TestClover);

	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());
	Rabbit.TargetSelections[1].TargetHandle = TestNearerClover;
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());
	TestTrue(TEXT("A later selection does not move the running plan's target"), Rabbit.RunningPlan.TargetHandles[1] == TestClover);

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Fed), true);
	EcoGoals::UpdateIfDue(Rabbit, 2.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 2.0, nullptr, GetTestTargets());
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

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());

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
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	EcoPlanExecution::Tick(Rabbit, 0.0, 0.1f, nullptr, GetTestTargets());

	// A later selection finds another pond, but the running Drink keeps the one its plan was made with.
	Rabbit.TargetSelections[0].TargetHandle = TestOtherPond;
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_ExecutionTest_Fed), false);
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());

	TestTrue(TEXT("The Fed goal's plan aborts the running Drink"), Drink.Ends == 1 && Drink.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("Its End still reads the pond of the plan it belonged to"), DrinkEndRead == TestPond);
	TestTrue(TEXT("Then the new plan holds the clover, and not the old plan's pond"), Rabbit.RunningPlan.TargetHandles.Num() == 2 && !Rabbit.RunningPlan.TargetHandles[0].IsSet() && Rabbit.RunningPlan.TargetHandles[1] == TestClover);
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
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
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
	const TArray<EEcoLeftOutReason> NoneLeftOut = { EEcoLeftOutReason::None, EEcoLeftOutReason::None, EEcoLeftOutReason::None, EEcoLeftOutReason::None };
	TestTrue(TEXT("The plan holds what each action cost in the search, those it does not use included"), Rabbit.RunningPlan.ActionCosts == Expected);
	TestTrue(TEXT("And that none was left out"), Rabbit.RunningPlan.LeftOutReasons == NoneLeftOut);

	// The clover is now nearer. The bush is no longer chosen, so its two actions have no target.
	Rabbit.TargetSelections[0].Distance = 200.0;
	Rabbit.TargetSelections[1] = FEcoTargetSelection();
	EcoGoals::UpdateIfDue(Rabbit, 1.0);
	FEcoPlanScratch Scratch;
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());
	TestTrue(TEXT("A later re-score that keeps the plan keeps them, though the walk would cost less now"), Rabbit.RunningPlan.ActionCosts == Expected);
	TestTrue(TEXT("And which had a target then, not which have one now"), Rabbit.RunningPlan.LeftOutReasons == NoneLeftOut);

	// The first frame starts the walk. The second ends it and starts the meal. The third ends the meal and the plan.
	for (int32 Frame = 0; Frame < 3; ++Frame)
	{
		EcoPlanExecution::Tick(Rabbit, 1.0, 0.1f, nullptr, GetTestTargets());
	}

	Rabbit.Planning.Facts = FEcoWorldState();
	EcoGoals::UpdateIfDue(Rabbit, 2.0);
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 2.0, nullptr, GetTestTargets());
	const TArray<float> Nearer = { 1.f, 1.2f, 2.f, 1.f };
	TestTrue(TEXT("Hungry again, its next plan holds its own costs, and none of the finished plan's"), Rabbit.RunningPlan.ActionCosts == Nearer);
	TestTrue(TEXT("And which actions had no target"), Rabbit.RunningPlan.LeftOutReasons == TArray<EEcoLeftOutReason>({ EEcoLeftOutReason::None, EEcoLeftOutReason::None, EEcoLeftOutReason::NoTarget, EEcoLeftOutReason::NoTarget }));

	EcoPlanExecution::Abort(Rabbit, 3.0, nullptr);
	TestEqual(TEXT("They go with the plan"), Rabbit.RunningPlan.ActionCosts.Num() + Rabbit.RunningPlan.LeftOutReasons.Num(), 0);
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
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 7.0, nullptr, GetTestTargets());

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
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, Simulation, GetTestTargets());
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

	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	TestEqual(TEXT("With no locomotion the action has no target, so it is not asked"), TimesAsked, 0);

	Rabbit.TargetSelections = { { .Outcome = EEcoTargetSelectionOutcome::NoneInRange } };
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 1.0, nullptr, GetTestTargets());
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
		EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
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
	EcoPlanExecution::UpdatePlan(Rabbit, Scratch, 0.0, nullptr, GetTestTargets());
	TestEqual(TEXT("A Cost of 0 or below stays unusable though the action adds 3 to it"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 2);
	return true;
}

#endif
