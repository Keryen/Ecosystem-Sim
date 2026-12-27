// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoAgentUpdate.h"
#include "EcoFakeLocomotion.h"
#include "EcoPlanExecution.h"
#include "EcoPlanTypes.h"
#include "EcoSimTests.h"
#include "EcoTargetTestHelpers.h"
#include "EcoTestAction.h"
#include "GameplayTagsManager.h"
#include "Misc/AutomationTest.h"
#include "Targets/EcoTargetList.h"
#include "Tests/EnsureScope.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	using EcoSimTests::GetHeldTarget;
	using EcoSimTests::GetOnlyArrivalFact;
	using EcoSimTests::MakeActionFor;
	using EcoSimTests::MakeCreatureAtOrigin;
	using EcoSimTests::MakeEatAtFood;
	using EcoSimTests::MakeLongWalk;
	using EcoSimTests::MakePlanningCreature;
	using EcoSimTests::MakePlantAt;
	using EcoSimTests::MakePondAt;
	using EcoSimTests::MakeWalkTo;
	using EcoSimTests::MakeWayTo;
	using EcoSimTests::MoveAgent;
	using EcoSimTests::RunRescore;
	using EcoSimTests::RunTargetFrames;
	using EcoSimTests::TargetTestFrame;

	/** True if the agent has no plan and still pursues Goal, which has neither failed nor been held back. */
	bool HasStoppedWithoutFailing(const FEcoAgentState& State, const int32 Goal)
	{
		return State.RunningPlan.Goal == INDEX_NONE && State.GoalMemory.CurrentGoal == Goal
			&& State.GoalMemory.LastPlanFailure.Goal == INDEX_NONE && !State.GoalMemory.IsDiscouraged(Goal, State.NextEvaluationTime, State.Definitions.GoalSelection);
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_LeavesForAClearlyCheaperWay, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.LeavesForAClearlyCheaperWay", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_LeavesForAClearlyCheaperWay::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls ToPlant;
	FEcoTestActionCalls ToPond;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(ToPlant, TAG_TargetTest_Plant), MakeWayTo(ToPond, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// The way through the plant costs 2.5, and the default margin is 0.5.
	Targets.Add(MakePondAt(FVector(0.0, 1000.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A way cheaper by exactly the margin is not taken"), ToPlant.Ends == 0 && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0);

	const FEcoTargetHandle NearPond = Targets.Add(MakePondAt(FVector(0.0, 900.0, 0.0)));
	const float HeldUrgency = Rabbit.RunningPlan.HeldUrgency;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("One cheaper by more is"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && GetHeldTarget(Rabbit, 1) == NearPond);
	TestFalse(TEXT("The new plan holds no target of the old one"), GetHeldTarget(Rabbit, 0).IsSet());
	TestTrue(TEXT("The walk it left ended once, as aborted"), ToPlant.Ends == 1 && ToPlant.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("The goal stays, with its urgency"), Rabbit.RunningPlan.Goal == 0 && Rabbit.GoalMemory.CurrentGoal == 0 && Rabbit.RunningPlan.HeldUrgency == HeldUrgency);
	TestTrue(TEXT("Nothing failed, so nothing is discouraged"), Rabbit.GoalMemory.LastPlanFailure.Goal == INDEX_NONE && Rabbit.GoalMemory.GetDiscouragement(0, Rabbit.NextEvaluationTime, Rabbit.Definitions.GoalSelection) == 1.f);
	TestTrue(TEXT("The debugger can say what the new plan cost"), FMath::IsNearlyEqual(Rabbit.RunningPlan.ActionCosts[1], 1.9f));

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The new way starts at the next update"), ToPond.Starts == 1 && ToPlant.Starts == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_RecordsEachComparison, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.RecordsEachComparison", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_RecordsEachComparison::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	const FEcoPlanComparison& Comparison = Rabbit.LastPlanComparison;
	RunTargetFrames(Rabbit, Targets, 0, 1);
	TestTrue(TEXT("A plan just made was not compared"), Comparison.Outcome == EEcoPlanComparisonOutcome::NotStarted && Comparison.Goal == 0);

	RunTargetFrames(Rabbit, Targets, 1, 2);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With one way, it is still the cheapest"), Comparison.Outcome == EEcoPlanComparisonOutcome::StillCheapest);
	TestTrue(TEXT("What is left has its cost"), Comparison.StepsLeft == FEcoPlanActionIndices({ 0 }) && FMath::IsNearlyEqual(Comparison.CostLeft, 2.5f));

	const FEcoTargetHandle FarPond = Targets.Add(MakePondAt(FVector(0.0, 1200.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A way not cheaper by enough is kept too, with its cost and the margin"), Comparison.Outcome == EEcoPlanComparisonOutcome::NotClearlyCheaper
		&& Comparison.OtherSteps == FEcoPlanActionIndices({ 1 }) && FMath::IsNearlyEqual(Comparison.OtherCost, 2.2f) && Comparison.Margin == 0.5f);
	TestEqual(TEXT("No plan has changed yet"), Rabbit.LastCheaperPlan.Goal, static_cast<int32>(INDEX_NONE));

	Targets.Add(MakePondAt(FVector(0.0, 900.0, 0.0)));
	const double ChangeTime = Rabbit.NextEvaluationTime;
	Rabbit.RunningPlan.TiedGoals.AddDefaulted();
	RunRescore(Rabbit, Targets);
	const FEcoPlanComparison& Changed = Rabbit.LastCheaperPlan;
	TestTrue(TEXT("The new plan does not keep the goals the old one tied with"), Rabbit.RunningPlan.TiedGoals.IsEmpty());
	TestTrue(TEXT("A change says why"), Comparison.Outcome == EEcoPlanComparisonOutcome::ChangedForCheaper && Changed.Outcome == EEcoPlanComparisonOutcome::ChangedForCheaper);
	TestTrue(TEXT("Its record holds both plans"), Changed.StepsLeft == FEcoPlanActionIndices({ 0 }) && Changed.OtherSteps == FEcoPlanActionIndices({ 1 }));
	TestTrue(TEXT("Their costs, the goal and the time"), FMath::IsNearlyEqual(Changed.CostLeft, 2.5f) && FMath::IsNearlyEqual(Changed.OtherCost, 1.9f) && Changed.Goal == 0 && Changed.Time == ChangeTime);

	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The new plan is compared in its turn, with twice the margin"), Comparison.Outcome == EEcoPlanComparisonOutcome::StillCheapest && Comparison.Margin == 1.f);
	TestTrue(TEXT("No target failed, so no way is marked as closed by one"), Rabbit.RunningPlan.FailedTargetActions.IsEmpty());
	TestTrue(TEXT("The last change stays"), Changed.Outcome == EEcoPlanComparisonOutcome::ChangedForCheaper && Changed.Time == ChangeTime);

	// The only pond left fails. The plant costs more, but any other way is better than one to a failed target.
	Targets.Remove(FarPond);
	Rabbit.RecordFailedTarget(GetHeldTarget(Rabbit, 1), 1, EcoMoveFailure::Stuck, Rabbit.NextEvaluationTime);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Leaving a failed target is another reason"), Changed.Outcome == EEcoPlanComparisonOutcome::ChangedForFailedTarget && Changed.OtherSteps == FEcoPlanActionIndices({ 0 }));
	TestTrue(TEXT("What was left counts the way to the failed target: 1 and 0.9"), FMath::IsNearlyEqual(Changed.CostLeft, 1.9f));
	TestTrue(TEXT("The new plan keeps which way its target's failure closed"), Rabbit.RunningPlan.FailedTargetActions == TArray<bool>({ false, true }));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_RecordsWhyNothingWasCompared, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.RecordsWhyNothingWasCompared", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_RecordsWhyNothingWasCompared::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestAction Eat = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Eat.bAcceptsNewTarget = false;
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		Targets.Add(MakePondAt(FVector(0.0, 100.0, 0.0)));
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("An action that accepts no new target is finished first"), Rabbit.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::MustFinishAction);
		TestTrue(TEXT("However cheap the other way"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0 && Calls.Ends == 0);
	}

	{
		FEcoTargetList Targets;
		const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestAction Eat = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat }, { TAG_TargetTest_Fed });
		const FEcoFactId KnowsFood = Rabbit.Planning.Registry.Find(TAG_TargetTest_KnowsFood);
		Rabbit.Planning.Facts.Set(KnowsFood, true);
		RunTargetFrames(Rabbit, Targets, 0, 2);
		Rabbit.RecordFailedTarget(Plant, 0, EcoMoveFailure::Stuck, 0.1);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("With its only target failed, the plan is still the cheapest way"), Rabbit.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::StillCheapest);
		TestTrue(TEXT("What is left counts the way to it: 1 and 1.5"), FMath::IsNearlyEqual(Rabbit.LastPlanComparison.CostLeft, 2.5f));

		// The running action finishes, but it could not be planned again from here.
		Rabbit.Planning.Facts.Set(KnowsFood, false);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("Once it could not start any more, there is no other way"), Rabbit.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::NoOtherWay
			&& Rabbit.LastPlanComparison.SearchStatus == EEcoPlanSearchStatus::NoPlan && Rabbit.LastPlanComparison.OtherSteps.IsEmpty());
	}

	{
		// Each action of the other way needs the one before it. There are nine, one more than the depth limit.
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		TArray<FEcoTestAction> Actions = { MakeWayTo(Calls, TAG_TargetTest_Plant) };
		Actions[0].PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		FGameplayTag LastFact;
		for (int32 Step = 1; Step <= 9; ++Step)
		{
			const FGameplayTag Fact = Step == 9 ? TAG_TargetTest_Fed.GetTag() : UGameplayTagsManager::Get().AddNativeGameplayTag(FName(*FString::Printf(TEXT("Fact.Test.Target.Step.%d"), Step)));
			FEcoTestAction& Action = Actions.Add_GetRef(MakeActionFor(Calls, Fact, 1, false));
			if (LastFact.IsValid())
			{
				Action.PreconditionsTrue.AddTag(LastFact);
			}

			LastFact = Fact;
		}

		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, Actions, { TAG_TargetTest_Fed });
		const FEcoFactId KnowsFood = Rabbit.Planning.Registry.Find(TAG_TargetTest_KnowsFood);
		Rabbit.Planning.Facts.Set(KnowsFood, true);
		RunTargetFrames(Rabbit, Targets, 0, 2);
		Rabbit.Planning.Facts.Set(KnowsFood, false);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("When the other way is too long, the record says so"), Rabbit.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::NoOtherWay
			&& Rabbit.LastPlanComparison.SearchStatus == EEcoPlanSearchStatus::DepthLimit);
	}

	{
		// The walk goes to the pond, and the meal after it needs the plant.
		FEcoTargetList Targets;
		const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
		Targets.Add(MakePondAt(FVector(0.0, 1500.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestAction Walk = MakeWayTo(Calls, TAG_TargetTest_Water);
		Walk.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_KnowsFood.GetTag());
		FEcoTestAction Eat = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("While both targets exist, both steps are compared"), Rabbit.LastPlanComparison.StepsLeft.Num(), 2);
		Targets.Remove(Plant);
		FEcoPlanScratch Scratch;
		const FEnsureScope Refused([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("compared a plan whose target no longer exists")) != nullptr; });
		AddExpectedMessagePlain(TEXT("compared a plan whose target no longer exists"), ELogVerbosity::Warning);
		EcoPlanExecution::ChangeToCheaperPlan(Rabbit, Scratch, Rabbit.NextEvaluationTime, nullptr, Targets);
		TestTrue(TEXT("Called on a plan with a later target gone, which an update stops first, it compares nothing"), Rabbit.LastPlanComparison.Outcome == EEcoPlanComparisonOutcome::NotStarted && Calls.Ends == 0);
		TestTrue(TEXT("And nothing stays of the comparison before"), Rabbit.LastPlanComparison.StepsLeft.IsEmpty() && Rabbit.LastPlanComparison.CostLeft == 0.f);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_ComparesWithWhatIsLeft, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.ComparesWithWhatIsLeft", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_ComparesWithWhatIsLeft::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		MoveAgent(Rabbit, *Legs, FVector(1000.0, 0.0, 0.0));
		Targets.Add(MakePondAt(FVector(1000.0, 300.0, 0.0)));
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("With 1.5 left of the 2.5 it cost, a way of 1.3 is not enough"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 0);
	}

	Legs->Location = FVector::ZeroVector;
	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestAction Walk = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Walk.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_KnowsFood.GetTag());
		FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		Eat.Cost = 3.f;
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		Targets.Add(MakePondAt(FVector(0.0, 1500.0, 0.0)));
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("The steps to come count: 1.5 and 3 are left, so a way of 2.5 wins"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 2);
	}

	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestAction Sniff = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, false);
		Sniff.Cost = 5.f;
		FEcoTestAction Walk = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Walk.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Sniff, Walk, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 4);
		TestEqual(TEXT("The first step is done"), Rabbit.RunningPlan.Cursor.GetStep(), 1);
		Targets.Add(MakePondAt(FVector(0.0, 200.0, 0.0)));
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("The steps done do not count: 1.5 is left, so a way of 1.2 is not enough"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 1);
	}

	{
		// The walk goes to the pond, and the meal after it needs the plant.
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
		const FEcoTargetHandle Pond = Targets.Add(MakePondAt(FVector(0.0, 500.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoTestAction Walk = MakeWayTo(Calls, TAG_TargetTest_Water);
		Walk.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_KnowsFood.GetTag());
		FEcoTestAction Eat = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		FEcoTestAction Forage = MakeActionFor(Calls, TAG_TargetTest_Fed, 1000, false);
		Forage.Cost = 10.f;
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat, Forage }, { TAG_TargetTest_Fed });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("While no target failed, a way of 10 does not replace the 3 left"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 0);
		Rabbit.RecordFailedTarget(Pond, 0, EcoMoveFailure::Stuck, Rabbit.NextEvaluationTime);
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("One failed target among the steps left is enough to leave the plan, though the last step's did not fail"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 2);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_PlansWithTheTargetsThePlanHolds, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.PlansWithTheTargetsThePlanHolds", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_PlansWithTheTargetsThePlanHolds::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Held = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction OtherWalk = MakeWayTo(Calls, TAG_TargetTest_Plant);
	OtherWalk.Cost = 1.1f;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), OtherWalk, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(0.0, 200.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Another target of the same kinds, chosen but not better, is not reached by another walk"),
		Rabbit.TargetSelections[0].TargetHandle == Nearer && GetHeldTarget(Rabbit, 0) == Held && Calls.Ends == 0);

	Targets.Add(MakePondAt(FVector(0.0, 700.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("What is left is measured to the target held: 2.5, so a way of 1.7 wins"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_NotForATargetThatFailed, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.NotForATargetThatFailed", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_NotForATargetThatFailed::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle Pond = Targets.Add(MakePondAt(FVector(0.0, 100.0, 0.0)));
	Rabbit.RecordFailedTarget(Pond, 1, EcoMoveFailure::Stuck, 0.1);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A way to a target that failed recently is not taken, though it is chosen"),
		Rabbit.TargetSelections[1].TargetHandle == Pond && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0);

	Rabbit.FailedTargets.Empty();
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("Once forgotten, it is"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_EachChangeMakesTheNextHarder, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.EachChangeMakesTheNextHarder", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_EachChangeMakesTheNextHarder::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction ToPond = MakeWayTo(Calls, TAG_TargetTest_Water);
	ToPond.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return static_cast<float>(1.0 / Context.Distance); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), ToPond }, { TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].TargetInertia = 1.5f;
	RunTargetFrames(Rabbit, Targets, 0, 2);
	const FEcoTargetHandle FirstPond = Targets.Add(MakePondAt(FVector(0.0, 900.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The first change takes the goal's margin"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && Rabbit.RunningPlan.TargetChanges == 1);

	// The way to the pond has 1.9 left. The new walk starts in this update.
	Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The next takes twice that, so a way 0.6 cheaper is not enough"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && Rabbit.RunningPlan.bActionStarted);

	Targets.Add(MakePondAt(FVector(0.0, -450.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A change of plan makes a change of target harder too: twice as good is not enough"), GetHeldTarget(Rabbit, 1) == FirstPond);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_AFinishedActionStartsTheCountAgain, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.AFinishedActionStartsTheCountAgain", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_AFinishedActionStartsTheCountAgain::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Walk = MakeLongWalk(Calls);
	Walk.TicksToFinish = 3;
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 1000, true);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Add(MakePlantAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("The walk changed its target"), Rabbit.RunningPlan.TargetChanges, 1);

	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The next action starts from none"), Rabbit.RunningPlan.Cursor.GetStep() == 1 && Rabbit.RunningPlan.TargetChanges == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_TheSamePlanGoesOn, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.TheSamePlanGoesOn", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_TheSamePlanGoesOn::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Walk = MakeLongWalk(Calls);
	FEcoTestAction Sniff = MakeActionFor(Calls, TAG_TargetTest_Hidden, 10, false);
	Sniff.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, false);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Hidden);

	// Added from last to first, as the search does, these costs give a slightly lower sum than from first to last.
	Walk.Cost = 1.1f;
	Sniff.Cost = 1.1f;
	Eat.Cost = 1.5f;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Sniff, Eat }, { TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].CheaperPlanMargin = 0.f;
	RunTargetFrames(Rabbit, Targets, 0, 2);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With no margin, a rounding error does not start the same plan again"), Calls.Starts == 1 && Calls.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_AFinishedStepsTargetMayBeGone, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.AFinishedStepsTargetMayBeGone", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_AFinishedStepsTargetMayBeGone::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTargetList Targets;
	const FEcoTargetHandle Pond = Targets.Add(MakePondAt(FVector(100.0, 0.0, 0.0)));
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	FEcoTestActionCalls Calls;
	FEcoTestAction Drink = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, false);
	Drink.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	FEcoTestAction ToPlant = MakeWayTo(Calls, TAG_TargetTest_Plant);
	ToPlant.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction Dig = MakeActionFor(Calls, TAG_TargetTest_Fed, 1000, false);
	Dig.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Drink, ToPlant, Dig }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 4);
	TestTrue(TEXT("The creature is on its second step"), Rabbit.RunningPlan.Cursor.GetStep() == 1 && Rabbit.RunningPlan.bActionStarted);

	Targets.Remove(Pond);
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested), true);
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("The target of a step already done does not matter, so a cheaper plan is taken"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_AnAbortWhileLeavingDropsThePlan, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.AnAbortWhileLeavingDropsThePlan", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_AnAbortWhileLeavingDropsThePlan::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction ToPlant = MakeWayTo(Calls, TAG_TargetTest_Plant);
	ToPlant.OnEnd = [](FEcoActionContext& Context) { EcoPlanExecution::Abort(Context.State, Context.Now, nullptr); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { ToPlant, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Add(MakePondAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("An action that aborts its creature as it is left leaves it with no plan"),
		Calls.Ends == 1 && Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.RunningPlan.Cursor.GetProgress() != EEcoPlanProgress::Running);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_TheOldActionMayRemoveTheNewTarget, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.TheOldActionMayRemoveTheNewTarget", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_TheOldActionMayRemoveTheNewTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls ToPlant;
	FEcoTestActionCalls ToPond;
	FEcoTargetHandle Pond;
	FEcoTestAction WayToPlant = MakeWayTo(ToPlant, TAG_TargetTest_Plant);
	WayToPlant.OnEnd = [&Targets, &Pond](FEcoActionContext&) { Targets.Remove(Pond); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { WayToPlant, MakeWayTo(ToPond, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	Pond = Targets.Add(MakePondAt(FVector(0.0, 300.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The plan changes to a target that the old action removed as it ended"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && !Targets.Find(Pond));

	FEcoPlanScratch Scratch;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime - 0.1, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("The new action never starts on it"), ToPond.Starts, 0);
	TestTrue(TEXT("The agent goes back to what is left in the same update"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0 && GetHeldTarget(Rabbit, 0) == Plant);
	TestTrue(TEXT("And nothing failed"), Rabbit.GoalMemory.LastPlanFailure.Goal == INDEX_NONE && Rabbit.FailedTargets.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_BeingAtAnotherTargetIsNotArriving, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.BeingAtAnotherTargetIsNotArriving", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_BeingAtAnotherTargetIsNotArriving::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Held = Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWalkTo(Walks, TAG_TargetTest_Plant), MakeEatAtFood(Meals) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// It is as good as the current target and nearer, so it is selected, but the plan keeps its own.
	const FEcoTargetHandle Beside = Targets.Add(MakePlantAt(FVector(10.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The creature stands at a plant its plan does not hold"), Rabbit.TargetSelections[0].TargetHandle == Beside && Rabbit.TargetSelections[0].bIsAtTarget);
	TestTrue(TEXT("So it goes on walking to its own, and does not eat that one from here"), GetHeldTarget(Rabbit, 0) == Held && Walks.Ends == 0 && Meals.Starts == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_TheWalkDecidesWhenItArrives, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.TheWalkDecidesWhenItArrives", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_TheWalkDecidesWhenItArrives::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWalkTo(Walks, TAG_TargetTest_Plant), MakeEatAtFood(Meals) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// Near its target in a straight line, as when only a thin wall is between them and the path goes around it.
	MoveAgent(Rabbit, *Legs, FVector(990.0, 0.0, 0.0));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The arrival fact is true while the walk goes on"), Rabbit.Planning.Facts.Get(GetOnlyArrivalFact(Rabbit)));
	TestEqual(TEXT("The walk is not cut short for a plan without it"), Walks.Ends, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_LaterTargetsAreCheckedWhereTheyAre, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.LaterTargetsAreCheckedWhereTheyAre", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_LaterTargetsAreCheckedWhereTheyAre::RunTest(const FString& Parameters)
{
	// The agent fetches a plant, washes it at the pond where it stands and eats it.
	// Once a sniff is possible, it replaces the fetch.
	const auto MakeRabbit = [](UEcoFakeLocomotion& Legs, FEcoTestActionCalls& Calls)
	{
		FEcoTestAction Fetch = MakeWayTo(Calls, TAG_TargetTest_Plant);
		Fetch.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_KnowsFood.GetTag());
		FEcoTestAction Wash = MakeActionFor(Calls, TAG_TargetTest_Washed, 10, false);
		Wash.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
		Wash.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		Wash.bWorksFromAfar = false;
		FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Washed);
		FEcoTestAction Sniff = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 10, false);
		Sniff.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
		return MakePlanningCreature(Legs, { Fetch, Wash, Eat, MakeWalkTo(Calls, TAG_TargetTest_Water), Sniff }, { TAG_TargetTest_Fed });
	};
	const auto AllowSniff = [](FEcoAgentState& Rabbit)
	{
		Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested), true);
	};
	constexpr FEcoActionIndex FetchIndex = 0;
	constexpr FEcoActionIndex SniffIndex = 4;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
		Targets.Add(MakePondAt(FVector(0.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakeRabbit(*Legs, Calls);
		RunTargetFrames(Rabbit, Targets, 0, 2);
		AllowSniff(Rabbit);
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("At the pond its plan holds, the way that washes from here is cheaper by 1"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), SniffIndex);
	}

	{
		Legs->Location = FVector::ZeroVector;
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
		const FEcoTargetHandle Held = Targets.Add(MakePondAt(FVector(0.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakeRabbit(*Legs, Calls);
		RunTargetFrames(Rabbit, Targets, 0, 2);
		MoveAgent(Rabbit, *Legs, FVector(0.0, 500.0, 0.0));
		Targets.Add(MakePondAt(FVector(0.0, 500.0, 0.0)));
		AllowSniff(Rabbit);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("At another pond it is not at its own, so that way needs a walk and is not cheaper"),
			Rabbit.RunningPlan.Cursor.GetCurrentAction() == FetchIndex && GetHeldTarget(Rabbit, 1) == Held);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_ABetterTargetOfTheSameKindsComesFirst, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.ABetterTargetOfTheSameKindsComesFirst", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_ABetterTargetOfTheSameKindsComesFirst::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction ToPlant = MakeWayTo(Calls, TAG_TargetTest_Plant);
	ToPlant.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return static_cast<float>(1.0 / Context.Distance); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { ToPlant, MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(200.0, 0.0, 0.0)));
	Targets.Add(MakePondAt(FVector(0.0, 300.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The pond is cheaper than the old plant, but the walk has turned to a nearer plant"),
		Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0 && GetHeldTarget(Rabbit, 0) == Nearer && Calls.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_ASecondChangeTakesTwiceTheMargin, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.ASecondChangeTakesTwiceTheMargin", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_ASecondChangeTakesTwiceTheMargin::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1900.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Add(MakePondAt(FVector(0.0, 1300.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A way 0.6 cheaper is taken first"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && Rabbit.RunningPlan.TargetChanges == 1);

	Targets.Add(MakePlantAt(FVector(250.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("One 1.05 cheaper is taken next, and counts as the second change"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 0 && Rabbit.RunningPlan.TargetChanges == 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoCheaperPlanTest_ThePlansGoalDecides, EcoSimTests::FTestBase, "EcoSim.Targets.CheaperPlan.ThePlansGoalDecides", EcoSimTests::TestFlags)

bool FEcoCheaperPlanTest_ThePlansGoalDecides::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1500.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeWayTo(Calls, TAG_TargetTest_Plant), MakeWayTo(Calls, TAG_TargetTest_Water) }, { TAG_TargetTest_Rested, TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].CheaperPlanMargin = 100.f;
	Rabbit.Definitions.Goals[1].CheaperPlanMargin = 1.2f;
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestEqual(TEXT("Nothing makes the first goal's fact true, so the plan is the second's"), Rabbit.RunningPlan.Goal, 1);

	Targets.Add(MakePondAt(FVector(0.0, 500.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("A way 1 cheaper is not enough for that goal's margin"), Rabbit.RunningPlan.Cursor.GetCurrentAction(), 0);

	Targets.Add(MakePondAt(FVector(0.0, 200.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A way 1.3 cheaper is, whatever the first goal's margin"), Rabbit.RunningPlan.Cursor.GetCurrentAction() == 1 && Rabbit.RunningPlan.Goal == 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_ALaterTargetGoneStopsTheNextAction, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.ALaterTargetGoneStopsTheNextAction", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_ALaterTargetGoneStopsTheNextAction::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	FEcoTestActionCalls Sniffs;
	FEcoTestActionCalls Hides;
	FEcoTestActionCalls Meals;
	FEcoTestAction Hide = MakeActionFor(Hides, TAG_TargetTest_Hidden, 10, false);
	Hide.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_Fed, 10, true);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Hidden);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(Sniffs, TAG_TargetTest_KnowsFood, 2, false), Hide, Eat }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Remove(Plant);
	RunTargetFrames(Rabbit, Targets, 2, 3);
	TestTrue(TEXT("The action under way goes on"), Sniffs.Ticks == 1 && Sniffs.Ends == 0);

	EcoPlanExecution::Tick(Rabbit, 0.3, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("It finishes, but the next one, now pointless, never starts"), Sniffs.LastEnd == EEcoActionEnd::Succeeded && Hides.Starts == 0 && Hides.Ends == 0);
	TestTrue(TEXT("That is no failure"), HasStoppedWithoutFailing(Rabbit, 0));
	TestEqual(TEXT("And asks for a re-score now"), Rabbit.NextEvaluationTime, 0.3);
	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("The debugger can say the plan was on the second action, and the third lost its target"),
		Stopped.Goal == 0 && Stopped.Action == 1 && Stopped.LostTargetAction == 2 && !Stopped.UnmetFact.IsSet() && Stopped.Time == 0.3);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_ALaterTargetGoneEndsTheWalk, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.ALaterTargetGoneEndsTheWalk", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_ALaterTargetGoneEndsTheWalk::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePondAt(FVector(500.0, 0.0, 0.0)));
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(600.0, 0.0, 0.0)));
	const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(900.0, 0.0, 0.0)));
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Digs;
	FEcoTestAction ToPond = MakeWayTo(Walks, TAG_TargetTest_Water);
	ToPond.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_KnowsFood.GetTag());
	FEcoTestAction ToPlant = MakeWayTo(Meals, TAG_TargetTest_Plant);
	ToPlant.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction Dig = MakeActionFor(Digs, TAG_TargetTest_Fed, 10, false);
	Dig.Cost = 100.f;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { ToPond, ToPlant, Dig }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	const int32 PlantSet = Rabbit.Planning.ActionTargetKinds[1];

	Targets.Remove(First);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("While there is another plant, the plan takes it and the walk goes on"), Walks.Ends == 0 && GetHeldTarget(Rabbit, PlantSet) == Second);

	Targets.Remove(Second);
	EcoPlanExecution::Tick(Rabbit, Rabbit.NextEvaluationTime - 0.1, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("With none left, the walk goes on until the next re-score"), Walks.Ends == 0 && Rabbit.RunningPlan.Goal == 0);

	// If the plan were compared before it is stopped, a warning would fail this test.
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("There it ends once, as aborted"), Walks.Ends == 1 && Walks.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("That is no failure"), HasStoppedWithoutFailing(Rabbit, 0));
	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("The debugger can say the plan was on the walk, and the second action lost its target"), Stopped.Action == 0 && Stopped.LostTargetAction == 1);
	TestEqual(TEXT("A re-score is asked for now"), Rabbit.NextEvaluationTime, Stopped.Time);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The next update plans the way that is left"), Rabbit.RunningPlan.Goal == 0 && Rabbit.RunningPlan.Cursor.GetCurrentAction() == 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_AFactALaterActionNeedsStopsThePlan, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.AFactALaterActionNeedsStopsThePlan", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_AFactALaterActionNeedsStopsThePlan::RunTest(const FString& Parameters)
{
	for (const bool bAcceptsNewTarget : { true, false })
	{
		AddInfo(bAcceptsNewTarget ? TEXT("While it walks to a target it may change") : TEXT("While it works on a target it keeps"));
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
		FEcoTestActionCalls Walks;
		FEcoTestActionCalls Meals;
		FEcoTestAction Walk = MakeActionFor(Walks, TAG_TargetTest_KnowsFood, 12, true);
		Walk.bAcceptsNewTarget = bAcceptsNewTarget;
		Walk.PreconditionsTrue.AddTag(TAG_TargetTest_Washed);
		FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_Fed, 1000, false);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
		Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
		const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat }, { TAG_TargetTest_Fed });
		const FEcoFactId Rested = Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested);
		const FEcoFactId Washed = Rabbit.Planning.Registry.Find(TAG_TargetTest_Washed);
		Rabbit.Planning.Facts.Set(Rested, true);
		Rabbit.Planning.Facts.Set(Washed, true);
		RunTargetFrames(Rabbit, Targets, 0, 2);

		Rabbit.Planning.Facts.Set(Washed, false);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("A fact the action under way needed to start no longer matters"), Walks.Starts == 1 && Walks.Ends == 0);

		Rabbit.Planning.Facts.Set(Rested, false);
		RunRescore(Rabbit, Targets);
		TestEqual(TEXT("One a later action needs ends only an action that may change its target"), Walks.Ends, bAcceptsNewTarget ? 1 : 0);

		// The action that keeps its target finishes. Its last tick comes before the re-score.
		for (int32 Tick = 0; Tick < Walk.TicksToFinish && Walks.Ends == 0; ++Tick)
		{
			EcoPlanExecution::Tick(Rabbit, Rabbit.NextEvaluationTime - 0.1, TargetTestFrame, nullptr, &Targets);
		}

		TestTrue(TEXT("Either way it has ended, and the later action never starts"), Walks.Ends == 1 && Meals.Starts == 0);
		TestTrue(TEXT("That is no failure"), HasStoppedWithoutFailing(Rabbit, 0));
		const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
		TestEqual(TEXT("The debugger can say which action the plan was on"), Stopped.Action, bAcceptsNewTarget ? 0 : 1);
		TestTrue(TEXT("And which fact which action needed, and how"), Stopped.LostTargetAction == INDEX_NONE && Stopped.UnmetFact.IsSet()
			&& Stopped.UnmetFact->Action == 1 && Stopped.UnmetFact->Fact == Rested && Stopped.UnmetFact->bNeededValue);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_AGoalsFactTurningFalseDoesNot, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.AGoalsFactTurningFalseDoesNot", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_AGoalsFactTurningFalseDoesNot::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePondAt(FVector(500.0, 0.0, 0.0)));
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Walks;
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_Fed, 1, false);
	Eat.EffectsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoTestAction ToPond = MakeWayTo(Walks, TAG_TargetTest_Water);
	ToPond.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_Washed.GetTag());
	ToPond.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, ToPond }, { TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].RequiredFacts.AddTag(TAG_TargetTest_Washed);
	Rabbit.Planning.Build(Rabbit.Definitions);
	RunTargetFrames(Rabbit, Targets, 0, 4);
	TestTrue(TEXT("Fed, the agent is on its way to the pond"), Meals.Ends == 1 && Walks.Starts == 1);

	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Fed), false);
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Hungry again, it does not turn back for the other half of its goal"), Walks.Ends == 0 && Meals.Starts == 1 && Rabbit.GoalMemory.LastStoppedPlan.Goal == INDEX_NONE);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_ArrivalFactsAreNotAskedForAgain, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.ArrivalFactsAreNotAskedForAgain", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_ArrivalFactsAreNotAskedForAgain::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Pond = Targets.Add(MakePondAt(FVector::ZeroVector));
	FEcoTestActionCalls Sniffs;
	FEcoTestActionCalls Drinks;
	FEcoTestActionCalls Walks;
	FEcoTestAction Drink = MakeActionFor(Drinks, TAG_TargetTest_Fed, 1000, false);
	Drink.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	Drink.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	Drink.bWorksFromAfar = false;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(Sniffs, TAG_TargetTest_KnowsFood, 3, false), Drink, MakeWalkTo(Walks, TAG_TargetTest_Water) }, { TAG_TargetTest_Fed });
	const FEcoFactId AtPond = GetOnlyArrivalFact(Rabbit);
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("At the pond already, the agent plans no walk"), Sniffs.Starts == 1 && Rabbit.RunningPlan.Cursor.GetActions().Num() == 2);

	Targets.SetLocation(Pond, FVector(900.0, 0.0, 0.0));
	RunRescore(Rabbit, Targets);
	TestFalse(TEXT("The pond is moved, and the agent knows it is no longer there"), Rabbit.Planning.Facts.Get(AtPond));
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("It counts as arrived for the rest of the plan, so it drinks where it stands"), Drinks.Starts == 1 && Walks.Starts == 0);

	MoveAgent(Rabbit, *Legs, FVector(0.0, 900.0, 0.0));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Pushed away while it drinks, it goes on"), Drinks.Ends == 0 && Rabbit.RunningPlan.Goal == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCheckUseTest_WhatTheOldActionChangedIsSeen, EcoSimTests::FTestBase, "EcoSim.Targets.StepsLeft.WhatTheOldActionChangedIsSeen", EcoSimTests::TestFlags)

bool FEcoPlanCheckUseTest_WhatTheOldActionChangedIsSeen::RunTest(const FString& Parameters)
{
	// Leaving the first plan's walk undoes a fact that the new plan was made with.
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(500.0, 0.0, 0.0)));
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Rests;
	FEcoTestAction Walk = MakeLongWalk(Walks);
	FEcoTestAction Rest = MakeActionFor(Rests, TAG_TargetTest_Rested, 1000, false);
	Rest.PreconditionsTrue.AddTag(TAG_TargetTest_Hidden);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoFactId Hidden = INDEX_NONE;
	Walk.OnEnd = [&Hidden](FEcoActionContext& Context) { Context.State.Planning.Facts.Set(Hidden, false); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Rest }, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Rested });
	Hidden = Rabbit.Planning.Registry.Find(TAG_TargetTest_Hidden);
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Rabbit.Planning.Facts.Set(Hidden, true);
	Rabbit.Definitions.Goals[1].Weight = 100.f;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The better goal's plan replaces the walk"), Walks.Ends == 1 && Rabbit.RunningPlan.Goal == 1);

	RunRescore(Rabbit, Targets);
	TestEqual(TEXT("Its first action does not start on a fact that is gone"), Rests.Starts, 0);
	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("The debugger can say why"), Stopped.Goal == 1 && Stopped.Action == 1 && Stopped.UnmetFact.IsSet() && Stopped.UnmetFact->Fact == Hidden);
	TestEqual(TEXT("In the same update the agent goes back to the goal it can reach"), Rabbit.RunningPlan.Goal, 0);
	return true;
}

#endif
