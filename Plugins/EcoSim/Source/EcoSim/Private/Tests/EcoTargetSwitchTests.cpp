// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoAgentUpdate.h"
#include "EcoFakeLocomotion.h"
#include "EcoPlanExecution.h"
#include "EcoPlanTypes.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "EcoTargetTestHelpers.h"
#include "EcoTestAction.h"
#include "Misc/AutomationTest.h"
#include "Targets/EcoTargetList.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	using EcoSimTests::GetHeldTarget;
	using EcoSimTests::MakeActionFor;
	using EcoSimTests::MakeCreatureAtOrigin;
	using EcoSimTests::MakeLongWalk;
	using EcoSimTests::MakePlanningCreature;
	using EcoSimTests::MakePlantAt;
	using EcoSimTests::MoveAgent;
	using EcoSimTests::RunRescore;
	using EcoSimTests::RunTargetFrames;
	using EcoSimTests::TargetTestFrame;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_OnlyToAClearlyBetterTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.OnlyToAClearlyBetterTarget", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_OnlyToAClearlyBetterTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTargetHandle TickRead;
	FEcoTestAction Walk = MakeLongWalk(Calls);
	Walk.OnTick = [&TickRead](FEcoActionContext& Context) { TickRead = Context.TargetHandle; };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk }, { TAG_TargetTest_KnowsFood });
	Rabbit.Definitions.Goals[0].TargetInertia = 2.f;
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("The creature sets off for the only plant"), Calls.Starts == 1 && GetHeldTarget(Rabbit, 0) == First);

	const FEcoTargetHandle TwiceAsNear = Targets.Add(MakePlantAt(FVector(0.0, 500.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A plant exactly as many times better as the inertia is selected"), Rabbit.TargetSelections[0].TargetHandle == TwiceAsNear);
	TestTrue(TEXT("But the creature keeps going to the first"), GetHeldTarget(Rabbit, 0) == First);
	TestFalse(TEXT("Which is no switch"), Rabbit.LastTargetSwitches[0].OldTargetHandle.IsSet());

	const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(0.0, 400.0, 0.0)));
	const double RescoreTime = Rabbit.NextEvaluationTime;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("It changes to one that beats the inertia"), GetHeldTarget(Rabbit, 0) == Nearer);
	const FEcoTargetSwitch& Switch = Rabbit.LastTargetSwitches[0];
	TestTrue(TEXT("The switch is kept with both targets"), Switch.OldTargetHandle == First && Switch.NewTargetHandle == Nearer);
	TestTrue(TEXT("And both priorities"), FMath::IsNearlyEqual(Switch.OldPriority, 0.001f) && FMath::IsNearlyEqual(Switch.NewPriority, 0.0025f));
	TestTrue(TEXT("And why, with the inertia it beat"), Switch.Reason == EEcoTargetSwitchReason::Better && Switch.Inertia == 2.f);
	TestTrue(TEXT("And when"), RescoreTime > 0.0 && Switch.Time == RescoreTime);
	RunTargetFrames(Rabbit, Targets, 1000, 1001);
	TestTrue(TEXT("The action reads the new target at its next tick"), TickRead == Nearer);
	TestTrue(TEXT("In the same run of the same plan"), Calls.Starts == 1 && Calls.Ends == 0 && Rabbit.RunningPlan.Goal == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_MeasuresTheOldTargetFromWhereTheCreatureIsNow, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.MeasuresTheOldTargetFromWhereTheCreatureIsNow", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_MeasuresTheOldTargetFromWhereTheCreatureIsNow::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// The new plant is 80 cm away and the first one 100 cm, though the first was much farther away at the start.
	MoveAgent(Rabbit, *Legs, FVector(900.0, 0.0, 0.0));
	const FEcoTargetHandle Beside = Targets.Add(MakePlantAt(FVector(900.0, 80.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The new plant is a little better, so it is selected"), Rabbit.TargetSelections[0].TargetHandle == Beside);
	TestTrue(TEXT("Almost there, the creature does not turn away for it"), GetHeldTarget(Rabbit, 0) == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_AFailedTargetLosesToAnyOther, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.AFailedTargetLosesToAnyOther", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_AFailedTargetLosesToAnyOther::RunTest(const FString& Parameters)
{
	const FVector FirstPlace(1000.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FirstPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// The failed one is ten times as near, and the one the agent goes to is beyond its Sense Range.
	const FEcoTargetHandle Failed = Targets.Add(MakePlantAt(FVector(0.0, 100.0, 0.0)));
	Rabbit.RecordFailedTarget(Failed, 0, EcoMoveFailure::NoPath, 0.1);
	Rabbit.Definitions.SenseRange = 500.f;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The failed target is the only one left to select"), Rabbit.TargetSelections[0].TargetHandle == Failed && Rabbit.TargetSelections[0].bFailedRecently);
	TestTrue(TEXT("It does not draw the agent away, however good"), GetHeldTarget(Rabbit, 0) == First);

	Legs->ReachAnswers.Add(FirstPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Unless the agent can no longer reach its own"), GetHeldTarget(Rabbit, 0) == Failed);
	TestTrue(TEXT("Which is why it switched"), Rabbit.LastTargetSwitches[0].Reason == EEcoTargetSwitchReason::OldOutOfReach);

	const FEcoTargetHandle Other = Targets.Add(MakePlantAt(FVector(0.0, 0.0, 450.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("An agent retrying a failed target leaves it for any other, though not as good"), GetHeldTarget(Rabbit, 0) == Other);
	TestTrue(TEXT("Because the old one failed, with the priorities no reason"), Rabbit.LastTargetSwitches[0].Reason == EEcoTargetSwitchReason::OldFailedRecently && Rabbit.LastTargetSwitches[0].Inertia == 0.f);
	TestTrue(TEXT("In the same walk"), Calls.Starts == 1 && Calls.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_AWalkNotStartedKeepsOffFailedTargets, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.AWalkNotStartedKeepsOffFailedTargets", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_AWalkNotStartedKeepsOffFailedTargets::RunTest(const FString& Parameters)
{
	const FVector FirstPlace(1000.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FirstPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Rests;
	FEcoTestActionCalls Walks;
	FEcoTestAction Walk = MakeLongWalk(Walks);
	Walk.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(Rests, TAG_TargetTest_Rested, 1000, false), Walk }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// The planned target is beyond the agent's Sense Range, so only the failed one can be selected.
	const FEcoTargetHandle Failed = Targets.Add(MakePlantAt(FVector(0.0, 400.0, 0.0)));
	Rabbit.RecordFailedTarget(Failed, 0, EcoMoveFailure::NoPath, 0.1);
	Rabbit.Definitions.SenseRange = 500.f;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The failed target is selected"), Rests.Starts == 1 && Walks.Starts == 0 && Rabbit.TargetSelections[0].TargetHandle == Failed);
	TestTrue(TEXT("The walk to come keeps the target it can still reach"), GetHeldTarget(Rabbit, 0) == First);

	Legs->ReachAnswers.Add(FirstPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once that is out of reach, it takes the failed one"), GetHeldTarget(Rabbit, 0) == Failed);
	TestTrue(TEXT("As the walk has not started"), Rabbit.LastTargetSwitches[0].OldTargetHandle == First && Rabbit.LastTargetSwitches[0].Reason == EEcoTargetSwitchReason::NotStarted);
	TestTrue(TEXT("With both priorities there too"), FMath::IsNearlyEqual(Rabbit.LastTargetSwitches[0].OldPriority, 0.001f) && FMath::IsNearlyEqual(Rabbit.LastTargetSwitches[0].NewPriority, 0.0025f));

	const FEcoTargetHandle AlsoFailed = Targets.Add(MakePlantAt(FVector(0.0, 390.0, 0.0)));
	Rabbit.RecordFailedTarget(AlsoFailed, 0, EcoMoveFailure::NoPath, 0.1);
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Between two failed ones it follows the selection freely"), GetHeldTarget(Rabbit, 0) == AlsoFailed);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_EveryActionOfTheSetRanksBothTargets, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.EveryActionOfTheSetRanksBothTargets", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_EveryActionOfTheSetRanksBothTargets::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_Fed, 1, true);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	Eat.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return Context.Target.Kind == TAG_TargetTest_Clover.GetTag() ? 2.f : 1.f; };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Walks), Eat }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(0.0, 900.0, 0.0) });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Clover hardly nearer but worth twice as much to eat makes the walk change"), GetHeldTarget(Rabbit, 0) == Clover);

	// Grass more than twice as near is selected, but clover is worth twice as much, so the agent keeps the clover.
	const FEcoTargetHandle Grass = Targets.Add(MakePlantAt(FVector(0.0, 0.0, 400.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Grass much nearer is selected"), Rabbit.TargetSelections[0].TargetHandle == Grass);
	TestTrue(TEXT("But the clover's worth counts for the clover the creature goes to"), GetHeldTarget(Rabbit, 0) == Clover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_EachSetKeepsItsLastSwitch, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.EachSetKeepsItsLastSwitch", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_EachSetKeepsItsLastSwitch::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle FarPlant = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const FEcoTargetHandle FarPond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(1500.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Drinks;
	FEcoTestAction WalkToWater = MakeLongWalk(Drinks);
	WalkToWater.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	WalkToWater.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	WalkToWater.EffectsTrue = FGameplayTagContainer(TAG_TargetTest_Fed.GetTag());
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Walks), WalkToWater }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle NearPlant = Targets.Add(MakePlantAt(FVector(0.0, 400.0, 0.0)));
	RunRescore(Rabbit, Targets);
	const FEcoTargetHandle NearPond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, -500.0, 0.0) });
	RunRescore(Rabbit, Targets);
	const TArray<FEcoTargetSwitch>& Switches = Rabbit.LastTargetSwitches;
	if (!TestTrue(TEXT("One per set, with the first walk under way"), Switches.Num() == 2 && Walks.Starts == 1 && Drinks.Starts == 0))
	{
		return true;
	}

	TestEqual(TEXT("Only the change of the walk under way makes the next one harder"), Rabbit.RunningPlan.TargetChanges, 1);
	TestTrue(TEXT("The walk to come changed its pond"), Switches[1].OldTargetHandle == FarPond && Switches[1].NewTargetHandle == NearPond && Switches[1].Reason == EEcoTargetSwitchReason::NotStarted);
	TestTrue(TEXT("Which leaves the switch of the walk under way"), Switches[0].OldTargetHandle == FarPlant && Switches[0].NewTargetHandle == NearPlant && Switches[0].Reason == EEcoTargetSwitchReason::Better);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_TheInertiaIsThePlansGoals, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.TheInertiaIsThePlansGoals", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_TheInertiaIsThePlansGoals::RunTest(const FString& Parameters)
{
	ExpectGoalNoPlanCanReach();
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const auto Changes = [&](const float OtherGoalsInertia, const float PlansGoalsInertia)
	{
		FEcoTargetList Targets;
		Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
		FEcoTestActionCalls Calls;

		// Nothing makes the first goal's fact true, so the plan is for the second.
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_Rested, TAG_TargetTest_KnowsFood });
		Rabbit.Definitions.Goals[0].TargetInertia = OtherGoalsInertia;
		Rabbit.Definitions.Goals[1].TargetInertia = PlansGoalsInertia;
		RunTargetFrames(Rabbit, Targets, 0, 2);
		const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(0.0, 800.0, 0.0)));
		RunRescore(Rabbit, Targets);
		return GetHeldTarget(Rabbit, 0) == Nearer;
	};

	TestTrue(TEXT("With an inertia of 1, any better target will do"), Changes(100.f, 1.f));
	TestFalse(TEXT("With a high one, the creature keeps its target, whatever the other goal's"), Changes(1.f, 100.f));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_AnActionThatDoesNotAcceptKeepsItsTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.AnActionThatDoesNotAcceptKeepsItsTarget", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_AnActionThatDoesNotAcceptKeepsItsTarget::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Eat = MakeLongWalk(Calls);
	Eat.bAcceptsNewTarget = false;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	Targets.Add(MakePlantAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A creature eating a plant does not change to another"), GetHeldTarget(Rabbit, 0) == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_ATargetTheCreatureWentToStays, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.ATargetTheCreatureWentToStays", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_ATargetTheCreatureWentToStays::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoTestAction Walk = MakeLongWalk(Walks);
	Walk.TicksToFinish = 1;

	// It accepts new targets too, but only the first action that uses the plant decides.
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_Fed, 1000, true);
	Eat.bAcceptsNewTarget = true;
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_KnowsFood);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 4);
	TestTrue(TEXT("The walk is over and the creature eats"), Walks.Ends == 1 && Meals.Starts == 1 && Meals.Ends == 0);
	Targets.Add(MakePlantAt(FVector(0.0, 100.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once the walk is over, the plan keeps the plant it led to"), GetHeldTarget(Rabbit, 0) == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_AWalkNotStartedFollowsTheSelection, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.AWalkNotStartedFollowsTheSelection", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_AWalkNotStartedFollowsTheSelection::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 500.0, 0.0) });
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Drinks;
	FEcoTestActionCalls Walks;
	FEcoTestAction Drink = MakeActionFor(Drinks, TAG_TargetTest_Rested, 1000, false);
	Drink.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Water.GetTag());
	FEcoTestAction Walk = MakeLongWalk(Walks);
	Walk.PreconditionsTrue.AddTag(TAG_TargetTest_Rested);
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Drink, Walk }, { TAG_TargetTest_KnowsFood });
	Rabbit.Definitions.Goals[0].TargetInertia = 100.f;
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("The creature drinks before its walk"), Drinks.Starts == 1 && Walks.Starts == 0);

	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 100.0, 0.0) });
	const FEcoTargetHandle Nearer = Targets.Add(MakePlantAt(FVector(990.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The walk to come takes any better plant, whatever the inertia"), GetHeldTarget(Rabbit, 1) == Nearer);
	TestTrue(TEXT("The drink that runs keeps its pond"), GetHeldTarget(Rabbit, 0) == Pond);

	Targets.Remove(Nearer);
	const FEcoTargetHandle Farther = Targets.Add(MakePlantAt(FVector(995.0, 0.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A plant that is gone before its walk is replaced, without ending the plan"), GetHeldTarget(Rabbit, 1) == Farther && Drinks.Ends == 0);

	Rabbit.Definitions.SenseRange = 600.f;
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With none in range any more, the plan keeps the last one"), GetHeldTarget(Rabbit, 1) == Farther);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_ATargetOutOfRangeStillCounts, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.ATargetOutOfRangeStillCounts", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_ATargetOutOfRangeStillCounts::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// As when the path to it goes around something and leads out of range.
	Rabbit.Definitions.SenseRange = 900.f;
	const FEcoTargetHandle InRange = Targets.Add(MakePlantAt(FVector(0.0, 800.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Only the plant in range is selected"), Rabbit.TargetSelections[0].TargetHandle == InRange);
	TestTrue(TEXT("Not clearly better, it does not replace the one out of range"), GetHeldTarget(Rabbit, 0) == First);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_ATargetTheActionRemovedIsReplaced, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.ATargetTheActionRemovedIsReplaced", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_ATargetTheActionRemovedIsReplaced::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(100.0, 0.0, 0.0)));
	const FEcoTargetHandle Far = Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoTestAction Walk = MakeLongWalk(Calls);
	Walk.OnTick = [&Targets, First](FEcoActionContext&) { Targets.Remove(First); };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("The creature goes to the near plant"), Calls.Ticks == 0 && GetHeldTarget(Rabbit, 0) == First);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Removed in the update of a re-score, it is replaced at once"), Calls.Ticks == 1 && GetHeldTarget(Rabbit, 0) == Far);
	TestEqual(TEXT("Without ending the action"), Calls.Ends, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_BothPrioritiesAreAskedTheSameWay, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.BothPrioritiesAreAskedTheSameWay", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_BothPrioritiesAreAskedTheSameWay::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FVector(600.0, 0.0, 800.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit;
	double Now = 0.0;
	int32 AskedAboutFirst = 0;
	FEcoTestAction Walk = MakeLongWalk(Calls);
	Walk.TargetPriority = [this, &Rabbit, &Now, &AskedAboutFirst, First, Simulation](const FEcoTargetPriorityContext& Context)
	{
		TestTrue(TEXT("Every ask gives the creature, the subsystem and the time"), &Context.State == &Rabbit && Context.Simulation == Simulation && Context.Now == Now);
		if (Context.TargetHandle == First)
		{
			++AskedAboutFirst;
			TestEqual(TEXT("And the distance, height included"), Context.Distance, 1000.0);
		}

		return static_cast<float>(1.0 / Context.Distance);
	};
	Rabbit = MakePlanningCreature(*Legs, { Walk }, { TAG_TargetTest_KnowsFood });
	FEcoPlanScratch Scratch;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, Simulation, &Targets);
	Now = 0.1;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, Simulation, &Targets);
	TestEqual(TEXT("The first selection asks once"), AskedAboutFirst, 1);

	Targets.Add(MakePlantAt(FVector(900.0, 0.0, 0.0)));
	Now = Rabbit.NextEvaluationTime;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, Simulation, &Targets);
	TestEqual(TEXT("With another target selected, one more ask compares the one the plan holds"), AskedAboutFirst, 3);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_EachChangeMakesTheNextHarder, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.EachChangeMakesTheNextHarder", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_EachChangeMakesTheNextHarder::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(1000.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	Rabbit.Definitions.Goals[0].TargetInertia = 1.5f;
	RunTargetFrames(Rabbit, Targets, 0, 2);

	const FEcoTargetHandle TwiceAsGood = Targets.Add(MakePlantAt(FVector(0.0, 500.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The first change takes the goal's inertia"), GetHeldTarget(Rabbit, 0) == TwiceAsGood);

	const FEcoTargetHandle TwiceAsGoodAgain = Targets.Add(MakePlantAt(FVector(0.0, 250.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The second takes twice that, so the same gain is not enough"), Rabbit.TargetSelections[0].TargetHandle == TwiceAsGoodAgain && GetHeldTarget(Rabbit, 0) == TwiceAsGood);

	const FEcoTargetHandle FourTimesAsGood = Targets.Add(MakePlantAt(FVector(0.0, 125.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A larger one is"), GetHeldTarget(Rabbit, 0) == FourTimesAsGood);
	TestEqual(TEXT("The switch is kept with the inertia it beat, not the goal's"), Rabbit.LastTargetSwitches[0].Inertia, 3.f);

	// The same walk in a new plan, from a place where even the nearest plant is far.
	EcoPlanExecution::Abort(Rabbit, Rabbit.NextEvaluationTime, nullptr);
	MoveAgent(Rabbit, *Legs, FVector(0.0, 2000.0, 0.0));
	RunRescore(Rabbit, Targets);
	RunRescore(Rabbit, Targets);
	const FEcoTargetHandle Close = Targets.Add(MakePlantAt(FVector(0.0, 1200.0, 0.0)));
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A new walk starts from the goal's inertia again"), Calls.Starts == 2 && GetHeldTarget(Rabbit, 0) == Close);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_WhichChangesCount, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.WhichChangesCount", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_WhichChangesCount::RunTest(const FString& Parameters)
{
	const FVector FirstPlace(500.0, 0.0, 0.0);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const auto CountChanges = [&](const TFunctionRef<void(FEcoAgentState&, const FEcoTargetHandle&)> GiveUpFirst)
	{
		FEcoTargetList Targets;
		const FEcoTargetHandle First = Targets.Add(MakePlantAt(FirstPlace));
		FEcoTestActionCalls Calls;
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
		RunTargetFrames(Rabbit, Targets, 0, 2);
		const FEcoTargetHandle Second = Targets.Add(MakePlantAt(FVector(0.0, 900.0, 0.0)));
		GiveUpFirst(Rabbit, First);
		RunRescore(Rabbit, Targets);
		TestTrue(TEXT("The walk changes to the second target"), GetHeldTarget(Rabbit, 0) == Second && Calls.Starts == 1);
		return Rabbit.RunningPlan.TargetChanges;
	};

	TestEqual(TEXT("Leaving a target that failed makes the next change harder"),
		CountChanges([](FEcoAgentState& State, const FEcoTargetHandle& First) { State.RecordFailedTarget(First, 0, EcoMoveFailure::Stuck, 0.1); }), 1);
	TestEqual(TEXT("Leaving one out of reach does not"),
		CountChanges([&](FEcoAgentState&, const FEcoTargetHandle&) { Legs->ReachAnswers.Add(FirstPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath }); }), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_TurningBackAndForthEnds, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.TurningBackAndForthEnds", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_TurningBackAndForthEnds::RunTest(const FString& Parameters)
{
	const FVector LeftPlace(-1000.0, 0.0, 0.0);
	const FVector RightPlace(1000.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle Left = Targets.Add(MakePlantAt(LeftPlace));
	Targets.Add(MakePlantAt(RightPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);

	// The path to each plant goes past the other one, which is then more than twice as near.
	int32 Changes = 0;
	int32 LastChange = 0;
	for (int32 Rescore = 1; Rescore <= 20; ++Rescore)
	{
		const FEcoTargetHandle Before = GetHeldTarget(Rabbit, 0);
		MoveAgent(Rabbit, *Legs, (Before == Left ? RightPlace : LeftPlace) * 0.4);
		RunRescore(Rabbit, Targets);
		if (GetHeldTarget(Rabbit, 0) != Before)
		{
			++Changes;
			LastChange = Rescore;
		}
	}

	TestTrue(TEXT("The agent changes its mind, then settles"), Changes == 1 && LastChange == 1);
	TestTrue(TEXT("In the same walk"), Calls.Starts == 1 && Calls.Ends == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetSwitchTest_ATargetOutOfReachIsGivenUp, EcoSimTests::FTestBase, "EcoSim.Targets.Switch.ATargetOutOfReachIsGivenUp", EcoSimTests::TestFlags)

bool FEcoTargetSwitchTest_ATargetOutOfReachIsGivenUp::RunTest(const FString& Parameters)
{
	const FVector FirstPlace(1000.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle First = Targets.Add(MakePlantAt(FirstPlace));
	const FEcoTargetHandle Worse = Targets.Add(MakePlantAt(FVector(0.0, 1200.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeLongWalk(Calls) }, { TAG_TargetTest_KnowsFood });
	RunTargetFrames(Rabbit, Targets, 0, 2);
	const int32 TestsBefore = Legs->ReachQueries.Num();
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("While its own target is selected, it is not tested again"), GetHeldTarget(Rabbit, 0) == First && Legs->ReachQueries.Num() == TestsBefore + 1);

	Legs->ReachAnswers.Add(FirstPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once out of reach, it is left for one that is worse"), GetHeldTarget(Rabbit, 0) == Worse);
	TestTrue(TEXT("In the same walk"), Calls.Starts == 1 && Calls.Ends == 0);

	// Within reach again and a little better than the new one, about which the locomotion now cannot tell.
	Legs->ReachAnswers.Reset();
	Legs->ReachAnswers.Add(FVector(0.0, 1200.0, 0.0), { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("OffNavMesh") });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Not knowing whether it can be reached is no reason to leave it"), Rabbit.TargetSelections[0].TargetHandle == First && GetHeldTarget(Rabbit, 0) == Worse);
	return true;
}

#endif
