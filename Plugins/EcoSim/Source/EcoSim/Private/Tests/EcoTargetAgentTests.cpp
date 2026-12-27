// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentComponent.h"
#include "EcoAgentState.h"
#include "EcoAgentUpdate.h"
#include "EcoFakeLocomotion.h"
#include "EcoPlanExecution.h"
#include "EcoPlanTypes.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "EcoTargetTestHelpers.h"
#include "EcoTestAction.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Targets/EcoTargetComponent.h"
#include "Targets/EcoTargetList.h"
#include "Tests/EnsureScope.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	using EcoSimTests::GetHeldTarget;
	using EcoSimTests::GetOnlyArrivalFact;
	using EcoSimTests::GetOutcome;
	using EcoSimTests::GiveGoalWithoutPlan;
	using EcoSimTests::MakeActionFor;
	using EcoSimTests::MakeAgentWithFallback;
	using EcoSimTests::MakeCreatureAtOrigin;
	using EcoSimTests::MakeCreatureWithKinds;
	using EcoSimTests::MakeEatAtFood;
	using EcoSimTests::MakePlanningCreature;
	using EcoSimTests::MakePlantAt;
	using EcoSimTests::MakePondAt;
	using EcoSimTests::MakeUseOf;
	using EcoSimTests::MakeWalkTo;
	using EcoSimTests::MoveAgent;
	using EcoSimTests::RunRescore;
	using EcoSimTests::RunTargetFrames;
	using EcoSimTests::TargetTestFrame;

	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TargetTest_JumpDone, "Fact.Test.Targets.JumpDone");

	/** A walk to the nearest plant that takes one tick. */
	FEcoTestAction MakeGoToFood(FEcoTestActionCalls& Calls, const FEcoTargetList& Targets, UEcoFakeLocomotion& Legs)
	{
		FEcoTestAction GoToFood;
		GoToFood.Calls = &Calls;
		GoToFood.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
		GoToFood.bGoesToTarget = true;
		GoToFood.OnTick = [&Targets, &Legs](FEcoActionContext& Context)
		{
			if (const FEcoTarget* const Plant = Targets.Find(Context.TargetHandle))
			{
				MoveAgent(Context.State, Legs, Plant->Location);
			}
		};
		return GoToFood;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_KindsComeFromTheActions, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.KindsComeFromTheActions", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_KindsComeFromTheActions::RunTest(const FString& Parameters)
{
	const FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Water, FGameplayTag(), TAG_TargetTest_Plant, TAG_TargetTest_Water, TAG_TargetTest_Clover });

	const TArray<FGameplayTagContainer> Expected{ FGameplayTagContainer(TAG_TargetTest_Water.GetTag()), FGameplayTagContainer(TAG_TargetTest_Plant.GetTag()),
		FGameplayTagContainer(TAG_TargetTest_Clover.GetTag()) };
	TestTrue(TEXT("Each kind the actions name, once, first mention first; a kind under another is a kind of its own"), Rabbit.Planning.TargetKinds == Expected);
	const TArray<int32> ExpectedActionKinds{ 0, INDEX_NONE, 1, 0, 2 };
	TestTrue(TEXT("Each action knows its kind's place in that list; an action with no kind has none"), Rabbit.Planning.ActionTargetKinds == ExpectedActionKinds);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_SameSetInAnyOrderIsOneSelection, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.SameSetInAnyOrderIsOneSelection", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_SameSetInAnyOrderIsOneSelection::RunTest(const FString& Parameters)
{
	FGameplayTagContainer WaterThenPlant(TAG_TargetTest_Water.GetTag());
	WaterThenPlant.AddTag(TAG_TargetTest_Plant);
	FGameplayTagContainer PlantThenWater(TAG_TargetTest_Plant.GetTag());
	PlantThenWater.AddTag(TAG_TargetTest_Water);
	const FGameplayTagContainer OnlyPlant(TAG_TargetTest_Plant.GetTag());

	FEcoAgentState Rabbit;
	for (const FGameplayTagContainer& Kinds : { WaterThenPlant, PlantThenWater, OnlyPlant })
	{
		FEcoTestAction Action;
		Action.TargetKinds = Kinds;
		Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
	}

	Rabbit.Planning.Build(Rabbit.Definitions);

	TestEqual(TEXT("Two sets holding the same kinds in another order are one selection; a set inside another is its own"), Rabbit.Planning.TargetKinds.Num(), 2);
	const TArray<int32> ExpectedActionKinds{ 0, 0, 1 };
	TestTrue(TEXT("Both actions naming the same set share its selection"), Rabbit.Planning.ActionTargetKinds == ExpectedActionKinds);

	FEcoAgentState Fox;
	for (const FGameplayTagContainer& Kinds : { OnlyPlant, WaterThenPlant })
	{
		FEcoTestAction Action;
		Action.TargetKinds = Kinds;
		Fox.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
	}

	Fox.Planning.Build(Fox.Definitions);
	const TArray<int32> SmallerFirst{ 0, 1 };
	TestTrue(TEXT("A set named after one it contains is still its own selection"), Fox.Planning.ActionTargetKinds == SmallerFirst);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_RepeatedOrEmptyTagsDoNotChangeASet, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.RepeatedOrEmptyTagsDoNotChangeASet", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_RepeatedOrEmptyTagsDoNotChangeASet::RunTest(const FString& Parameters)
{
	FGameplayTagContainer WaterOrPlant(TAG_TargetTest_Water.GetTag());
	WaterOrPlant.AddTag(TAG_TargetTest_Plant);
	// Containers made from arrays keep repeated and empty tags.
	const FGameplayTagContainer WaterTwice = FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{ TAG_TargetTest_Water, TAG_TargetTest_Water });
	const FGameplayTagContainer OnlyEmpty = FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{ FGameplayTag() });

	FEcoAgentState Rabbit;
	for (const FGameplayTagContainer& Kinds : { WaterOrPlant, WaterTwice, OnlyEmpty })
	{
		FEcoTestAction Action;
		Action.TargetKinds = Kinds;
		Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
	}

	Rabbit.Planning.Build(Rabbit.Definitions);

	const TArray<int32> ExpectedActionKinds{ 0, 1, INDEX_NONE };
	TestTrue(TEXT("A repeated tag counts once, so water twice is water alone and not water or plant; a set of empty tags needs no target"),
		Rabbit.Planning.ActionTargetKinds == ExpectedActionKinds);
	TestTrue(TEXT("The creature's second set is water alone"), Rabbit.Planning.TargetKinds.Num() == 2 && Rabbit.Planning.TargetKinds[1] == FGameplayTagContainer(TAG_TargetTest_Water.GetTag()));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_CreatureSelectsWithTheWholeSet, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.CreatureSelectsWithTheWholeSet", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_CreatureSelectsWithTheWholeSet::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FGameplayTagContainer WaterOrPlant(TAG_TargetTest_Water.GetTag());
	WaterOrPlant.AddTag(TAG_TargetTest_Plant);

	FEcoAgentState Rabbit;
	FEcoTestAction Action;
	Action.TargetKinds = WaterOrPlant;
	Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
	GiveGoalWithoutPlan(Rabbit.Definitions);
	Rabbit.Planning.Build(Rabbit.Definitions);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The creature selects with every kind of the set, so the clover under its second kind is chosen"),
		Rabbit.TargetSelections.Num() == 1 && Rabbit.TargetSelections[0].TargetHandle == Clover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_UnknownKindReadsNoneOfKind, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.UnknownKindReadsNoneOfKind", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_UnknownKindReadsNoneOfKind::RunTest(const FString& Parameters)
{
	// What an action holds after its kind was deleted from the project's tags: the old name, loaded as it is.
	FGameplayTag Deleted;
	Deleted.FromExportString(TEXT("(TagName=\"Target.Test.Deleted\")"), PPF_SerializedAsImportText);

	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ Deleted });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	// An unexpected warning or ensure would fail the test. MatchesTag raises one if it is called on an unknown tag.
	// It is called on each target's kind, which always exists, and the unknown kind is only its argument.
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("A kind the project no longer has finds no target, as a kind with none placed"), Rabbit.TargetSelections.Num() == 1 && Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::NoneOfKind);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_SelectsEachKindAtARescore, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.SelectsEachKindAtARescore", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_SelectsEachKindAtARescore::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 500.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant, TAG_TargetTest_Water });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	Rabbit.NextEvaluationTime = 1.0;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.9, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("Nothing is selected before the first re-score"), Rabbit.TargetSelections.Num(), 0);

	EcoAgentUpdate::Tick(Rabbit, Scratch, 1.0, TargetTestFrame, nullptr, &Targets);
	if (!TestEqual(TEXT("At the re-score, one selection per kind"), Rabbit.TargetSelections.Num(), 2))
	{
		return false;
	}

	TestTrue(TEXT("The plant kind finds the clover under it"), Rabbit.TargetSelections[0].TargetHandle == Clover);
	TestEqual(TEXT("At its distance"), Rabbit.TargetSelections[0].Distance, 300.0);
	TestTrue(TEXT("The water kind finds the pond"), Rabbit.TargetSelections[1].TargetHandle == Pond);

	// Nothing is selected between re-scores, so a nearer plant has to wait for the next one.
	const FEcoTargetHandle Nearer = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const int32 TestsBefore = Legs->ReachQueries.Num();
	EcoAgentUpdate::Tick(Rabbit, Scratch, 1.1, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("No reach test between re-scores"), Legs->ReachQueries.Num(), TestsBefore);
	TestTrue(TEXT("The selection stays until the next re-score"), Rabbit.TargetSelections[0].TargetHandle == Clover);

	EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The next re-score finds the nearer plant"), Rabbit.TargetSelections[0].TargetHandle == Nearer);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_SenseRangeLimitsSelection, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.SenseRangeLimitsSelection", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_SenseRangeLimitsSelection::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Sense Range is 20 m unless set"), FEcoAgentDefinitions().SenseRange, 2000.f);
	TestEqual(TEXT("On the agent component too"), GetDefault<UEcoAgentComponent>()->SenseRange, 2000.f);

	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(1000.0, 0.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	Rabbit.Definitions.SenseRange = 500.f;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("A plant 10 m away is out of a 5 m Sense Range"), Rabbit.TargetSelections.Num() == 1 && Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::NoneInRange);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_NoLocomotionSelectsNothing, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.NoLocomotionSelectsNothing", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_NoLocomotionSelectsNothing::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	if (!TestEqual(TEXT("One selection per kind"), Rabbit.TargetSelections.Num(), 1))
	{
		return false;
	}

	TestTrue(TEXT("An agent with no locomotion can go to no target"), Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::NoLocomotion);
	TestEqual(TEXT("And says so"), Rabbit.TargetSelections[0].FailureReason, EcoMoveFailure::NoLocomotion);
	TestFalse(TEXT("It is not asked again before the next re-score"), EcoAgentUpdate::IsRetryingSelection(Rabbit));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_NoLocationSelectsNothing, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.NoLocationSelectsNothing", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_NoLocationSelectsNothing::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	if (!TestEqual(TEXT("One selection per kind"), Rabbit.TargetSelections.Num(), 1))
	{
		return false;
	}

	TestTrue(TEXT("An agent that is nowhere chooses nothing"), Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::NoLocation);
	TestEqual(TEXT("And says so"), Rabbit.TargetSelections[0].FailureReason, EcoTargetFailure::NoLocation);
	TestEqual(TEXT("Without testing any target"), Legs->ReachQueries.Num(), 0);

	Rabbit.Location = FVector::ZeroVector;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("An agent with no actor selects from the location its state holds"), Rabbit.TargetSelections[0].TargetHandle == Plant);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_SelectsFromWhereTheActionMovedIt, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.SelectsFromWhereTheActionMovedIt", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_SelectsFromWhereTheActionMovedIt::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	ACharacter* const Body = TestWorld.World->SpawnActor<ACharacter>();
	const FVector FromFeet = Body->GetActorLocation() - Body->GetNavAgentLocation();
	Body->SetActorLocation(FromFeet);
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(1000.0, 0.0, 0.0) });

	FEcoTestActionCalls Calls;
	FEcoTestAction Jump;
	Jump.Calls = &Calls;
	Jump.TicksToFinish = 10;
	Jump.EffectsTrue.AddTag(TAG_TargetTest_JumpDone);
	Jump.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
	Jump.OnTick = [Body, &FromFeet](FEcoActionContext&) { Body->SetActorLocation(FVector(700.0, 0.0, 0.0) + FromFeet); };
	FEcoAgentState Rabbit;
	Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Jump));
	Rabbit.Definitions.Goals.AddDefaulted_GetRef().RequiredFacts.AddTag(TAG_TargetTest_JumpDone);
	Rabbit.Planning.Build(Rabbit.Definitions);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Actor = Body;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The first selection measures from the actor's feet"), Rabbit.TargetSelections.Num() == 1 && FMath::IsNearlyEqual(Rabbit.TargetSelections[0].Distance, 1000.0));
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The action starts, and moves nothing yet"), Calls.Starts == 1 && Calls.Ticks == 0);
	Rabbit.NextEvaluationTime = 0.2;
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("A selection in the update whose action moved the agent measures from where it is now"),
		Calls.Ticks == 1 && Rabbit.TargetSelections[0].TargetHandle == Plant && FMath::IsNearlyEqual(Rabbit.TargetSelections[0].Distance, 300.0));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_CannotTellIsRetriedAtEveryUpdate, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.CannotTellIsRetriedAtEveryUpdate", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_CannotTellIsRetriedAtEveryUpdate::RunTest(const FString& Parameters)
{
	const FVector PlantLocation(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle Plant = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = PlantLocation });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PlantLocation, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("OffNavMesh") });
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	const double Interval = Rabbit.Definitions.GoalSelection.EvaluationSeconds;
	FEcoPlanScratch Scratch;

	// An agent that is still falling after it spawned stands off its NavMesh.
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	if (!TestEqual(TEXT("One selection per kind"), Rabbit.TargetSelections.Num(), 1))
	{
		return false;
	}

	TestTrue(TEXT("The re-score's selection cannot tell"), Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::CannotTell);
	TestEqual(TEXT("One reach test"), Legs->ReachQueries.Num(), 1);

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("The next update selects again, before the next re-score"), Legs->ReachQueries.Num(), 2);
	TestEqual(TEXT("Without re-scoring, since nothing changed"), Rabbit.NextEvaluationTime, Interval);

	EcoAgentUpdate::Tick(Rabbit, Scratch, Interval, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("A re-score due while it still cannot tell selects once, not twice"), Legs->ReachQueries.Num(), 3);
	TestEqual(TEXT("And the re-score happens on its schedule"), Rabbit.NextEvaluationTime, 2.0 * Interval);

	// The agent lands.
	Legs->ReachAnswers.Empty();
	const double Landing = Interval + 0.1;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Landing, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("Once it can tell, the plant is chosen"), Rabbit.TargetSelections[0].TargetHandle == Plant);
	TestEqual(TEXT("The changed outcome re-scores at once"), Rabbit.NextEvaluationTime, Landing + Interval);
	TestEqual(TEXT("Reusing that selection rather than testing again"), Legs->ReachQueries.Num(), 4);

	EcoAgentUpdate::Tick(Rabbit, Scratch, Landing + 0.1, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("With a target chosen, updates between re-scores test nothing"), Legs->ReachQueries.Num(), 4);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_OtherOutcomesWaitForTheRescore, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.OtherOutcomesWaitForTheRescore", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_OtherOutcomesWaitForTheRescore::RunTest(const FString& Parameters)
{
	const FVector PlantLocation(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = PlantLocation });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PlantLocation, { .Result = EEcoReach::Unreachable, .FailureReason = TEXT("NoPath") });
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The plant is out of reach"), Rabbit.TargetSelections.Num() == 1 && Rabbit.TargetSelections[0].Outcome == EEcoTargetSelectionOutcome::NoneReachable);

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("Only CannotTell is retried: none reachable waits for the next re-score"), Legs->ReachQueries.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_MissingReasonIsNotRetried, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.MissingReasonIsNotRetried", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_MissingReasonIsNotRetried::RunTest(const FString& Parameters)
{
	const FVector PlantLocation(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = PlantLocation });
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ TAG_TargetTest_Plant });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	// The default answer: CannotTell without a reason.
	Legs->ReachAnswers.Add(PlantLocation, FEcoReachTest());
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	// Silences only this ensure, so any other still fails the test. It fires once per session, so it is not counted.
	const FEnsureScope MissingReason([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("answered a reach test without a reason")) != nullptr; });
	AddExpectedMessagePlain(TEXT("answered a reach test without a reason"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);

	TestEqual(TEXT("A CannotTell without a reason is not retried, so its warning is not repeated every frame"), Legs->ReachQueries.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_RootKindIsAnyTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.RootKindIsAnyTarget", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_RootKindIsAnyTarget::RunTest(const FString& Parameters)
{
	const FGameplayTag Root = FGameplayTag::RequestGameplayTag(TEXT("Target"), false);
	if (!TestTrue(TEXT("The root Target tag exists, as the parent of the test kinds"), Root.IsValid()))
	{
		return true;
	}

	FEcoTargetList Targets;
	const FEcoTargetHandle Pond = Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(500.0, 0.0, 0.0) });

	// An unexpected warning would fail the test.
	FEcoAgentState Rabbit = MakeCreatureWithKinds({ Root });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The root kind is accepted silently and chooses the nearest target of any kind"), Rabbit.TargetSelections.Num() == 1 && Rabbit.TargetSelections[0].TargetHandle == Pond);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_NegativeSenseRangeIsWarnedAbout, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.NegativeSenseRangeIsWarnedAbout", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_NegativeSenseRangeIsWarnedAbout::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Definitions;
	Definitions.SenseRange = -1.f;
	AddExpectedMessagePlain(TEXT("Sense Range is -1 cm, below 0, so the creature senses nothing"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Definitions);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_ActionsOfASetRankItsTargetsTogether, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.ActionsOfASetRankItsTargetsTogether", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_ActionsOfASetRankItsTargetsTogether::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Grass = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	constexpr double Now = 5.0;

	const auto ChooseWithCloverWorth = [&](const float CloverWorth)
	{
		FEcoTestAction Walk;
		Walk.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
		Walk.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return static_cast<float>(1.0 / Context.Distance); };
		FEcoTestAction Eat;
		Eat.TargetKinds = Walk.TargetKinds;
		Eat.TargetPriority = [CloverWorth](const FEcoTargetPriorityContext& Context) { return Context.Target.Kind == TAG_TargetTest_Clover.GetTag() ? CloverWorth : 1.f; };

		// This action works on other kinds, so its high priority for the grass must not count.
		FEcoTestAction Hide;
		Hide.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Stone.GetTag());
		Hide.TargetPriority = [Grass](const FEcoTargetPriorityContext& Context) { return Context.TargetHandle == Grass ? 1000.f : 1.f; };

		FEcoAgentState Rabbit;
		// This action gives no priorities, so the others decide as if it were not there.
		FEcoTestAction Rest;
		Rest.TargetKinds = Walk.TargetKinds;
		Rabbit.Definitions.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Hide), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Walk), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Rest) };
		GiveGoalWithoutPlan(Rabbit.Definitions);
		Rabbit.Planning.Build(Rabbit.Definitions);
		Rabbit.Locomotion = Legs.Get();
		Rabbit.Location = Legs->Location;
		FEcoPlanScratch Scratch;
		EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, nullptr, &Targets);
		return Rabbit.TargetSelections[1].TargetHandle;
	};

	TestTrue(TEXT("Clover three times as far and worth twice as much loses to the grass"), ChooseWithCloverWorth(2.f) == Grass);
	TestTrue(TEXT("Worth four times as much, it wins"), ChooseWithCloverWorth(4.f) == Clover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_PriorityIsAskedAboutTheTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.PriorityIsAskedAboutTheTarget", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_PriorityIsAskedAboutTheTarget::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(0.0, 300.0, 400.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(FVector(0.0, 300.0, 400.0), { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("OffNavMesh") });

	FEcoAgentState Rabbit;
	int32 Asked = 0;
	double Now = 5.0;
	FEcoTestAction Eat;
	Eat.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
	Eat.TargetPriority = [this, &Rabbit, &Asked, &Now, Clover, Simulation](const FEcoTargetPriorityContext& Context)
	{
		++Asked;
		TestTrue(TEXT("The action sees the creature choosing"), &Context.State == &Rabbit);
		TestTrue(TEXT("The target's handle"), Context.TargetHandle == Clover);
		TestEqual(TEXT("The target itself"), Context.Target.Kind, TAG_TargetTest_Clover.GetTag());
		TestEqual(TEXT("Its distance, height included"), Context.Distance, 500.0);
		TestTrue(TEXT("The subsystem"), Context.Simulation == Simulation);
		TestEqual(TEXT("And the time"), Context.Now, Now);
		return 1.f;
	};
	Rabbit.Definitions.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat) };
	GiveGoalWithoutPlan(Rabbit.Definitions);
	Rabbit.Planning.Build(Rabbit.Definitions);
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, Simulation, &Targets);
	TestEqual(TEXT("It is asked once for the only target"), Asked, 1);

	Now = 5.1;
	EcoAgentUpdate::Tick(Rabbit, Scratch, Now, TargetTestFrame, Simulation, &Targets);
	TestEqual(TEXT("And again, about the same, when the selection is retried between re-scores"), Asked, 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_AnActionNoPlanCanUseRanksNothing, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.AnActionNoPlanCanUseRanksNothing", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_AnActionNoPlanCanUseRanksNothing::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Grass = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	FEcoTestAction Eat;
	Eat.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
	FEcoTestAction Free = Eat;
	Free.Label = TEXT("Free");
	Free.Cost = 0.f;
	Free.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return Context.Target.Kind == TAG_TargetTest_Clover.GetTag() ? 10.f : 1.f; };
	FEcoAgentState Rabbit;
	Rabbit.Definitions.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Free) };
	AddExpectedMessagePlain(TEXT("action Free costs 0.00, so the planner never uses it"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("action Free costs 0 (its own cost), so this search never uses it"), ELogVerbosity::Warning);
	const FEnsureScope Guard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("so this search never uses it")) != nullptr; });
	GiveGoalWithoutPlan(Rabbit.Definitions);
	Rabbit.Planning.Build(Rabbit.Definitions);
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("Its wish for clover does not count, so the nearest plant is chosen"), Rabbit.TargetSelections[0].TargetHandle == Grass);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_PriorityBelowZeroCountsAsZero, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.PriorityBelowZeroCountsAsZero", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_PriorityBelowZeroCountsAsZero::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Clover.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();

	// Multiplied together, two priorities below 0 would give the highest one.
	FEcoTestAction Eat;
	Eat.Label = TEXT("Eat");
	Eat.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
	Eat.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return Context.Target.Kind == TAG_TargetTest_Clover.GetTag() ? 1.f : -2.f; };
	FEcoAgentState Rabbit;
	Rabbit.Definitions.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat), TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Eat) };
	GiveGoalWithoutPlan(Rabbit.Definitions);
	Rabbit.Planning.Build(Rabbit.Definitions);
	Rabbit.Locomotion = Legs.Get();
	Rabbit.Location = Legs->Location;
	FEcoPlanScratch Scratch;

	AddExpectedMessagePlain(TEXT("action Eat gave a target a priority of -2, which counts as 0; a priority cannot be below 0"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	const FEnsureScope Guard([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("a priority cannot be below 0")) != nullptr; });
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The target ranked below 0 comes last"), Rabbit.TargetSelections[0].TargetHandle == Clover);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_LostTargetReplansInTheSameUpdate, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.LostTargetReplansInTheSameUpdate", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_LostTargetReplansInTheSameUpdate::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	const FEcoTargetHandle Far = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	FEcoTestActionCalls Calls;
	FEcoTargetHandle StartRead;
	FEcoTargetHandle EndRead;
	FEcoTestAction EatPlant = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
	EatPlant.OnStart = [&StartRead](FEcoActionContext& Context) { StartRead = Context.TargetHandle; };
	EatPlant.OnEnd = [&EndRead](FEcoActionContext& Context) { EndRead = Context.TargetHandle; };
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { EatPlant }, { TAG_TargetTest_Fed });
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The creature eats the near plant, and goes on while it exists"), StartRead == Near && Calls.Ticks == 1 && Calls.Ends == 0);

	Targets.Remove(Near);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.3, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("The action is not ticked once its target is gone"), Calls.Ticks, 1);
	TestTrue(TEXT("It ends once, as aborted"), Calls.Ends == 1 && Calls.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("Its End still reads the handle it worked with"), EndRead == Near);
	TestTrue(TEXT("In the same update, before its re-score was due, a new plan holds the far plant"), Rabbit.RunningPlan.TargetHandles.Num() == 1 && Rabbit.RunningPlan.TargetHandles[0] == Far);
	TestEqual(TEXT("The goal is not discouraged"), Rabbit.GoalMemory.GetDiscouragement(0, 0.3, Rabbit.Definitions.GoalSelection), 1.f);
	TestEqual(TEXT("Nothing counts as failed"), Rabbit.GoalMemory.LastPlanFailure.Goal, static_cast<int32>(INDEX_NONE));
	const FEcoStoppedPlan& Stopped = Rabbit.GoalMemory.LastStoppedPlan;
	TestTrue(TEXT("The debugger can say which goal and action lost their target, and when"), Stopped.Goal == 0 && Stopped.LostTargetAction == 0 && Stopped.Time == 0.3);

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.4, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("The next update starts eating the far plant"), Calls.Starts == 2 && StartRead == Far);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_LostTargetWithNoOtherLeavesTheGoalReady, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.LostTargetWithNoOtherLeavesTheGoalReady", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_LostTargetWithNoOtherLeavesTheGoalReady::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Only = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoTestActionCalls Eat;
	FEcoTestActionCalls Rest;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeActionFor(Eat, TAG_TargetTest_Fed, 10, true), MakeActionFor(Rest, TAG_TargetTest_Rested, 100, false) },
		{ TAG_TargetTest_Fed, TAG_TargetTest_Rested });
	Rabbit.Definitions.Goals[0].Weight = 5.f;
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	Targets.Remove(Only);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("With no plant left, the next goal with a plan is followed at once"), Rabbit.RunningPlan.Goal == 1 && Rabbit.GoalMemory.CurrentGoal == 1);

	const FEcoTargetHandle Grown = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(200.0, 0.0, 0.0) });
	EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime, TargetTestFrame, nullptr, &Targets);
	TestTrue(TEXT("Once a plant grows, eating interrupts at the next re-score, as a goal that failed could not"),
		Rabbit.RunningPlan.Goal == 0 && Rabbit.RunningPlan.TargetHandles.Num() == 1 && Rabbit.RunningPlan.TargetHandles[0] == Grown);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_AbortWhileLosingATargetDropsTheGoal, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.AbortWhileLosingATargetDropsTheGoal", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_AbortWhileLosingATargetDropsTheGoal::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
	FEcoTestActionCalls Calls;
	FEcoTestAction EatPlant = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
	EatPlant.OnEnd = [](FEcoActionContext& Context) { EcoPlanExecution::Abort(Context.State, Context.Now, nullptr); };
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { EatPlant }, { TAG_TargetTest_Fed });
	FEcoPlanScratch Scratch;

	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
	EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
	const double NextEvaluationTime = Rabbit.NextEvaluationTime;
	Targets.Remove(Near);
	EcoPlanExecution::Tick(Rabbit, 0.2, TargetTestFrame, nullptr, &Targets);
	TestEqual(TEXT("The action ends once, though its End aborts its creature"), Calls.Ends, 1);
	TestTrue(TEXT("The abort drops the plan and the goal, as any abort of the creature"), Rabbit.RunningPlan.Goal == INDEX_NONE && Rabbit.GoalMemory.CurrentGoal == INDEX_NONE);
	TestEqual(TEXT("And no re-score is asked for"), Rabbit.NextEvaluationTime, NextEvaluationTime);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_ActionMayUseUpItsTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.ActionMayUseUpItsTarget", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_ActionMayUseUpItsTarget::RunTest(const FString& Parameters)
{
	const auto RemoveOwnTarget = [](FEcoTargetList& Targets)
	{
		return [&Targets](FEcoActionContext& Context) { Targets.Remove(Context.TargetHandle); };
	};
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoPlanScratch Scratch;

	{
		FEcoTargetList Targets;
		Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
		FEcoTestActionCalls Calls;
		FEcoTestAction EatWhole = MakeActionFor(Calls, TAG_TargetTest_Fed, 1, true);
		EatWhole.OnTick = RemoveOwnTarget(Targets);
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { EatWhole }, { TAG_TargetTest_Fed });
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
		TestTrue(TEXT("An action that uses up its target and succeeds in that call has succeeded"), Calls.Ends == 1 && Calls.LastEnd == EEcoActionEnd::Succeeded);
		TestTrue(TEXT("Its effect holds"), Rabbit.Planning.Facts.Get(Rabbit.Planning.Registry.Find(TAG_TargetTest_Fed)));
		TestTrue(TEXT("Nothing was lost and nothing failed"), Rabbit.GoalMemory.LastStoppedPlan.Goal == INDEX_NONE && Rabbit.GoalMemory.LastPlanFailure.Goal == INDEX_NONE);
	}

	{
		FEcoTargetList Targets;
		Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(100.0, 0.0, 0.0) });
		const FEcoTargetHandle Next = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
		FEcoTestActionCalls Calls;
		FEcoTestAction EatPart = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
		EatPart.OnStart = RemoveOwnTarget(Targets);
		FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { EatPart }, { TAG_TargetTest_Fed });
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.0, TargetTestFrame, nullptr, &Targets);
		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.1, TargetTestFrame, nullptr, &Targets);
		TestTrue(TEXT("One that uses it up and is not done keeps running"), Calls.Starts == 1 && Calls.Ends == 0);

		EcoAgentUpdate::Tick(Rabbit, Scratch, 0.2, TargetTestFrame, nullptr, &Targets);
		TestTrue(TEXT("At the next update it is aborted, without another tick"), Calls.Ticks == 0 && Calls.Ends == 1 && Calls.LastEnd == EEcoActionEnd::Aborted);
		TestTrue(TEXT("And the creature goes for the next plant, its goal not held back"), Rabbit.RunningPlan.TargetHandles.Num() == 1 && Rabbit.RunningPlan.TargetHandles[0] == Next
			&& !Rabbit.GoalMemory.IsDiscouraged(0, 0.2, Rabbit.Definitions.GoalSelection));
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_DestroyedActorIsALostTarget, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.DestroyedActorIsALostTarget", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_DestroyedActorIsALostTarget::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	AActor* const Clover = TestWorld.World->SpawnActor<AActor>();
	UEcoTargetComponent* const CloverTarget = NewObject<UEcoTargetComponent>(Clover);
	CloverTarget->Kind = TAG_TargetTest_Plant.GetTag();
	CloverTarget->RegisterComponent();
	const FEcoTargetHandle Other = Simulation->AddTarget({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });

	FEcoTestActionCalls Calls;
	const UEcoSimSubsystem* SimulationAtEnd = nullptr;
	FEcoTestAction EatPlant = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
	EatPlant.OnEnd = [&SimulationAtEnd](FEcoActionContext& Context) { SimulationAtEnd = Context.Simulation; };
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const FEcoAgentHandle Rabbit = Simulation->AddAgent(MakePlanningCreature(*Legs, { EatPlant }, { TAG_TargetTest_Fed }).Definitions, Legs.Get());
	FEcoAgentState* const State = Simulation->FindAgent(Rabbit);
	if (!TestNotNull(TEXT("The creature was added"), State))
	{
		return true;
	}

	State->Location = Legs->Location;
	State->NextEvaluationTime = 0.0;
	TestWorld.World->Tick(LEVELTICK_All, 0.1f);
	TestWorld.World->Tick(LEVELTICK_All, 0.1f);
	TestTrue(TEXT("The creature eats the nearer plant"), Calls.Starts == 1 && State->RunningPlan.TargetHandles.Num() == 1 && State->RunningPlan.TargetHandles[0] == CloverTarget->GetTargetHandle());

	Clover->Destroy();
	TestWorld.World->Tick(LEVELTICK_All, 0.1f);
	TestTrue(TEXT("Once its actor is destroyed, the action ends once, as aborted"), Calls.Ends == 1 && Calls.LastEnd == EEcoActionEnd::Aborted);
	TestTrue(TEXT("Its End gets the subsystem, to release what it holds"), SimulationAtEnd == Simulation);
	TestTrue(TEXT("The new plan holds the other plant"), State->RunningPlan.TargetHandles.Num() == 1 && State->RunningPlan.TargetHandles[0] == Other);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_ArrivalFactFollowsTheCreature, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.ArrivalFactFollowsTheCreature", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_ArrivalFactFollowsTheCreature::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	const FEcoTargetHandle Clover = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(500.0, 0.0, 0.0) });
	FEcoTestActionCalls Calls;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestAction Eat = MakeEatAtFood(Calls);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Never);

	// The goal needs to know whether the agent is at the food, but it never has a plan, so nothing runs.
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeGoToFood(Calls, Targets, *Legs), Eat }, { TAG_TargetTest_Fed });
	const FEcoFactId AtFood = GetOnlyArrivalFact(Rabbit);
	FEcoPlanScratch Scratch;
	const auto IsAtFoodAfterRescore = [&]
	{
		EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime, TargetTestFrame, nullptr, &Targets);
		return Rabbit.Planning.Facts.Get(AtFood);
	};

	TestFalse(TEXT("Away from the plant, the fact is false"), IsAtFoodAfterRescore());
	MoveAgent(Rabbit, *Legs, FVector(470.0, 0.0, 0.0));
	EcoAgentUpdate::Tick(Rabbit, Scratch, Rabbit.NextEvaluationTime - 0.1, TargetTestFrame, nullptr, &Targets);
	TestFalse(TEXT("Between re-scores it does not change"), Rabbit.Planning.Facts.Get(AtFood));
	TestTrue(TEXT("Standing at the plant, it is true from the next re-score, with no action run"), IsAtFoodAfterRescore() && Calls.Starts == 0);
	MoveAgent(Rabbit, *Legs, FVector::ZeroVector);
	TestFalse(TEXT("After walking away, it is false again"), IsAtFoodAfterRescore());

	MoveAgent(Rabbit, *Legs, FVector(500.0, 0.0, 0.0));
	TestTrue(TEXT("Back at the plant, it is true"), IsAtFoodAfterRescore());
	Targets.Remove(Clover);
	TestFalse(TEXT("With the plant gone and no other, it is false"), IsAtFoodAfterRescore());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_GoesToItsTargetWithNoFactNamed, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.GoesToItsTargetWithNoFactNamed", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_GoesToItsTargetWithNoFactNamed::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(500.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	const FEcoTestAction GoToFood = MakeGoToFood(Walks, Targets, *Legs);
	FEcoTestAction Eat = MakeEatAtFood(Meals);
	FVector AteAt = FVector::ZeroVector;
	Eat.OnStart = [&AteAt](FEcoActionContext& Context) { AteAt = *Context.State.Location; };

	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, GoToFood }, { TAG_TargetTest_Fed });
	RunTargetFrames(Rabbit, Targets, 0, 10);
	TestTrue(TEXT("Away from the plant, it walks there and then eats"), Walks.Starts == 1 && Meals.Starts == 1);
	TestEqual(TEXT("At the plant"), AteAt, FVector(500.0, 0.0, 0.0));

	FEcoAgentState Settled = MakePlanningCreature(*Legs, { Eat, GoToFood }, { TAG_TargetTest_Fed });
	RunTargetFrames(Settled, Targets, 0, 10);
	TestTrue(TEXT("Already at the plant, it eats without a walk"), Walks.Starts == 1 && Meals.Starts == 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_AMetGoalHoldsNoOtherBack, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.AMetGoalHoldsNoOtherBack", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_AMetGoalHoldsNoOtherBack::RunTest(const FString& Parameters)
{
	const FEcoTargetList Targets;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Rests;
	FEcoTestActionCalls Fallback;
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_KnowsFood, 1, false);
	Eat.bFails = true;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, MakeActionFor(Rests, TAG_TargetTest_Rested, 1000, false), MakeActionFor(Fallback, TAG_TargetTest_Fed, 1000000, false) }, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Rested, TAG_TargetTest_Fed, TAG_TargetTest_Washed });
	Rabbit.Definitions.Goals[0].Weight = 10.f;
	Rabbit.Definitions.Goals[2].Weight = 0.2f;

	// The last goal is met all along. That says nothing about the plan, which is for another goal.
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Washed), true);

	RunTargetFrames(Rabbit, Targets, 0, 15);
	TestTrue(TEXT("The failed goal does not interrupt the rest"), Meals.Starts == 1 && Rests.Starts == 1 && Rests.Ends == 0);

	// Something else meets the goal of the rest before the rest ends.
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested), true);
	Rabbit.NextEvaluationTime = 1.5;
	RunTargetFrames(Rabbit, Targets, 15, 17);
	TestTrue(TEXT("Once the rest's goal is met, the rest ends and the failed goal takes its turn"), Rests.Ends == 1 && Meals.Starts == 2);
	TestEqual(TEXT("Before the fallback"), Fallback.Starts, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_AnotherGoalMetChangesNothing, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.AnotherGoalMetChangesNothing", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_AnotherGoalMetChangesNothing::RunTest(const FString& Parameters)
{
	const FEcoTargetList Targets;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Rest;
	FEcoTestAction Eat = MakeActionFor(Meals, TAG_TargetTest_KnowsFood, 1, false);
	Eat.bFails = true;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Eat, MakeActionFor(Rest, TAG_TargetTest_Fed, 1000000, false) }, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Fed, TAG_TargetTest_Rested });
	Rabbit.Definitions.Goals[0].Weight = 20.f;
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Rested), true);

	RunTargetFrames(Rabbit, Targets, 0, 30);
	TestTrue(TEXT("With a third goal met, the running action goes on"), Rest.Starts == 1 && Rest.Ends == 0);
	TestTrue(TEXT("And the failed goal is still held back"), Meals.Starts == 1 && Rabbit.LastEvaluation.Ranked[0].Goal == 0 && Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::HeldBackWhileBusy);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetAgentTest_TargetLostAfterArrivingSendsItToTheNext, EcoSimTests::FTestBase, "EcoSim.Targets.Agent.TargetLostAfterArrivingSendsItToTheNext", EcoSimTests::TestFlags)

bool FEcoTargetAgentTest_TargetLostAfterArrivingSendsItToTheNext::RunTest(const FString& Parameters)
{
	const FVector FarPlace(-900.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FVector(500.0, 0.0, 0.0) });
	Targets.Add({ .Kind = TAG_TargetTest_Plant.GetTag(), .Location = FarPlace });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	TOptional<FVector> AteAt;
	FEcoTestAction Eat = MakeEatAtFood(Meals);
	Eat.OnStart = [&AteAt, &Legs](FEcoActionContext&) { AteAt = Legs->Location; };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeGoToFood(Walks, Targets, *Legs), Eat }, { TAG_TargetTest_Fed });

	RunTargetFrames(Rabbit, Targets, 0, 5);
	if (!TestTrue(TEXT("The creature walks to the near plant and starts eating it"), Walks.Starts == 1 && Meals.Starts == 1 && Meals.Ends == 0))
	{
		return true;
	}

	Targets.Remove(Near);
	RunTargetFrames(Rabbit, Targets, 5, 10);
	TestEqual(TEXT("When that plant is gone, it walks again"), Walks.Starts, 2);
	TestEqual(TEXT("And eats again"), Meals.Starts, 2);
	TestEqual(TEXT("At the far plant, not from where the near one stood"), AteAt.Get(FVector::ZeroVector), FarPlace);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_OnlyForTheGoalsItGetsTo, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.OnlyForTheGoalsItGetsTo", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_OnlyForTheGoalsItGetsTo::RunTest(const FString& Parameters)
{
	const FVector PlantPlace(300.0, 0.0, 0.0);
	const FVector PondPlace(0.0, 300.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(PlantPlace));
	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = PondPlace });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Drinks;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeUseOf(Meals, TAG_TargetTest_Plant, TAG_TargetTest_Fed), MakeUseOf(Drinks, TAG_TargetTest_Water, TAG_TargetTest_Washed) },
		{ TAG_TargetTest_Fed, TAG_TargetTest_Washed });
	Rabbit.Definitions.Goals[0].Weight = 2.f;
	const FEcoFactId Fed = Rabbit.Planning.Registry.Find(TAG_TargetTest_Fed);
	const FEcoFactId Washed = Rabbit.Planning.Registry.Find(TAG_TargetTest_Washed);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The best goal has a plan, so only its targets are looked for"), Rabbit.RunningPlan.Goal == 0 && Legs->ReachQueries == TArray<FVector>{ PlantPlace });
	TestTrue(TEXT("Nothing is known about the other's"), GetOutcome(Rabbit, 1) == EEcoTargetSelectionOutcome::NotLookedFor);

	Legs->ReachQueries.Reset();
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("A plan that goes on looks for its goal's targets again"), Meals.Starts == 1 && Legs->ReachQueries == TArray<FVector>{ PlantPlace });

	Rabbit.Planning.Facts.Set(Fed, true);
	Legs->ReachQueries.Reset();
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Once that goal is met, only the next one's are looked for"), Rabbit.RunningPlan.Goal == 1 && Legs->ReachQueries == TArray<FVector>{ PondPlace });
	TestTrue(TEXT("The plant found before is forgotten"), GetOutcome(Rabbit, 0) == EEcoTargetSelectionOutcome::NotLookedFor && !Rabbit.TargetSelections[0].TargetHandle.IsSet());

	Rabbit.Planning.Facts.Set(Washed, true);
	Legs->ReachQueries.Reset();
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("With every goal met, nothing is looked for"), Rabbit.RunningPlan.Goal == INDEX_NONE && Legs->ReachQueries.IsEmpty());

	Rabbit.Planning.Facts.Set(Fed, false);
	Rabbit.Planning.Facts.Set(Washed, false);
	Legs->ReachAnswers.Add(PlantPlace, { .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath });
	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("When the best goal has no target, the next one's are looked for too"), Rabbit.RunningPlan.Goal == 1 && Legs->ReachQueries == TArray<FVector>{ PlantPlace, PondPlace });
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_AGoalThatMustWaitLooksForNothing, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.AGoalThatMustWaitLooksForNothing", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_AGoalThatMustWaitLooksForNothing::RunTest(const FString& Parameters)
{
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Meals;
	FEcoTestActionCalls Fallback;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeUseOf(Meals, TAG_TargetTest_Plant, TAG_TargetTest_KnowsFood) }, Fallback);
	Rabbit.GoalMemory.RecordFailure(0, 0.0);

	RunTargetFrames(Rabbit, Targets, 0, 1);
	TestTrue(TEXT("The goal that just failed waits, so the fallback runs"), Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::WaitingToRetry && Rabbit.RunningPlan.Goal == 1);
	TestTrue(TEXT("Nothing is looked for on its behalf"), Legs->ReachQueries.IsEmpty() && GetOutcome(Rabbit, 0) == EEcoTargetSelectionOutcome::NotLookedFor);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("Nor while it is held back by the plan that runs"), Rabbit.LastEvaluation.Ranked[0].Skip == EEcoGoalSkip::HeldBackWhileBusy && Legs->ReachQueries.IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_GoalsThatShareASetAskOnce, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.GoalsThatShareASetAskOnce", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_GoalsThatShareASetAskOnce::RunTest(const FString& Parameters)
{
	// Both goals can use the walk. Neither has a plan, because each also needs a fact that is never true.
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector(300.0, 0.0, 0.0)));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	int32 WalkCosts = 0;
	int32 LastCosts = 0;
	FEcoTestAction Walk = MakeActionFor(Calls, TAG_TargetTest_Hidden, 1, true);
	Walk.ExtraCost = [&WalkCosts](const FEcoActionCostContext&) { ++WalkCosts; return 1.f; };
	FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 1, false);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Hidden);
	Eat.PreconditionsTrue.AddTag(TAG_TargetTest_Never);
	FEcoTestAction Wash = MakeActionFor(Calls, TAG_TargetTest_Washed, 1, false);
	Wash.PreconditionsTrue = Eat.PreconditionsTrue;
	FEcoTestAction Rest = MakeActionFor(Calls, TAG_TargetTest_Rested, 1000000, false);
	FEcoTestAction Last = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1, false);
	Last.ExtraCost = [&LastCosts](const FEcoActionCostContext&) { ++LastCosts; return 1.f; };
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { Walk, Eat, Wash, Rest, Last }, { TAG_TargetTest_Fed, TAG_TargetTest_Washed, TAG_TargetTest_Rested, TAG_TargetTest_KnowsFood });
	Rabbit.Definitions.Goals[0].Weight = 4.f;
	Rabbit.Definitions.Goals[1].Weight = 3.f;
	Rabbit.Definitions.Goals[2].Weight = 2.f;

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The first two goals have no plan, the third has one"), Rabbit.RunningPlan.Goal == 2);
	TestEqual(TEXT("Their shared kinds are looked for once"), Legs->ReachQueries.Num(), 1);
	TestEqual(TEXT("And the action they share is asked its cost once"), WalkCosts, 1);
	TestEqual(TEXT("An action only a goal further down can use is not asked"), LastCosts, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_TheArrivalFactOfKindsNotLookedForIsFalse, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.TheArrivalFactOfKindsNotLookedForIsFalse", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_TheArrivalFactOfKindsNotLookedForIsFalse::RunTest(const FString& Parameters)
{
	// The only goal is already met, so nothing is looked for, although the agent is at the plant.
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(FVector::ZeroVector));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeGoToFood(Calls, Targets, *Legs), MakeEatAtFood(Calls) }, { TAG_TargetTest_Fed });
	Rabbit.Planning.Facts.Set(Rabbit.Planning.Registry.Find(TAG_TargetTest_Fed), true);
	const FEcoFactId AtFood = GetOnlyArrivalFact(Rabbit);
	Rabbit.Planning.Facts.Set(AtFood, true);

	RunRescore(Rabbit, Targets);
	TestTrue(TEXT("The plant is not looked for"), Legs->ReachQueries.IsEmpty());
	TestFalse(TEXT("So the agent does not count as being there"), Rabbit.Planning.Facts.Get(AtFood));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_ARetryLooksOnlyForWhatWasLookedFor, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.ARetryLooksOnlyForWhatWasLookedFor", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_ARetryLooksOnlyForWhatWasLookedFor::RunTest(const FString& Parameters)
{
	const FVector PlantPlace(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(PlantPlace));
	Targets.Add({ .Kind = TAG_TargetTest_Water.GetTag(), .Location = FVector(0.0, 300.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PlantPlace, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") });
	FEcoTestActionCalls Calls;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeUseOf(Calls, TAG_TargetTest_Plant, TAG_TargetTest_Fed), MakeActionFor(Calls, TAG_TargetTest_Rested, 1000000, false), MakeUseOf(Calls, TAG_TargetTest_Water, TAG_TargetTest_Washed) },
		{ TAG_TargetTest_Fed, TAG_TargetTest_Rested, TAG_TargetTest_Washed });
	Rabbit.Definitions.Goals[0].Weight = 3.f;
	Rabbit.Definitions.Goals[1].Weight = 2.f;

	RunTargetFrames(Rabbit, Targets, 0, 3);
	TestTrue(TEXT("It cannot tell about the plant, so the next goal runs and the plant is tried at each update"), Rabbit.RunningPlan.Goal == 1 && Legs->ReachQueries == TArray<FVector>{ PlantPlace, PlantPlace, PlantPlace });
	TestTrue(TEXT("The water, which no goal got to, is not looked for"), GetOutcome(Rabbit, 1) == EEcoTargetSelectionOutcome::NotLookedFor);

	Legs->ReachAnswers.Reset();
	RunTargetFrames(Rabbit, Targets, 3, 4);
	TestTrue(TEXT("Once it can tell, the better goal takes over at once"), Rabbit.RunningPlan.Goal == 0 && Legs->ReachQueries.Num() == 4);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_ARetryNoticesAnySetThatChanged, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.ARetryNoticesAnySetThatChanged", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_ARetryNoticesAnySetThatChanged::RunTest(const FString& Parameters)
{
	// The best goal can use a plant or water. There is no water, so the set looked for last never changes.
	const FVector PlantPlace(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(PlantPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PlantPlace, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") });
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeUseOf(Calls, TAG_TargetTest_Plant, TAG_TargetTest_KnowsFood), MakeUseOf(Calls, TAG_TargetTest_Water, TAG_TargetTest_KnowsFood) }, Fallback);

	RunTargetFrames(Rabbit, Targets, 0, 3);
	TestTrue(TEXT("Both sets are looked for, and only the plant's cannot be told about"), GetOutcome(Rabbit, 0) == EEcoTargetSelectionOutcome::CannotTell
		&& GetOutcome(Rabbit, 1) != EEcoTargetSelectionOutcome::CannotTell && GetOutcome(Rabbit, 1) != EEcoTargetSelectionOutcome::NotLookedFor);
	TestEqual(TEXT("So the fallback runs"), Rabbit.RunningPlan.Goal, 1);

	Legs->ReachAnswers.Reset();
	RunTargetFrames(Rabbit, Targets, 3, 4);
	TestEqual(TEXT("Once it can tell about the plant, the better goal takes over at once"), Rabbit.RunningPlan.Goal, 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_ARetryUpdatesTheArrivalFacts, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.ARetryUpdatesTheArrivalFacts", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_ARetryUpdatesTheArrivalFacts::RunTest(const FString& Parameters)
{
	// The locomotion cannot tell about the best goal's water, so the agent looks again as it goes to eat.
	const FVector PlantPlace(300.0, 0.0, 0.0);
	const FVector PondPlace(0.0, 300.0, 0.0);
	FEcoTargetList Targets;
	Targets.Add(MakePlantAt(PlantPlace));
	Targets.Add(MakePondAt(PondPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	Legs->ReachAnswers.Add(PondPlace, { .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") });
	FEcoTestActionCalls Drinks;
	FEcoTestActionCalls Walks;
	FEcoTestActionCalls Meals;
	FEcoAgentState Rabbit = MakePlanningCreature(*Legs, { MakeUseOf(Drinks, TAG_TargetTest_Water, TAG_TargetTest_Washed), MakeWalkTo(Walks, TAG_TargetTest_Plant), MakeEatAtFood(Meals) }, { TAG_TargetTest_Washed, TAG_TargetTest_Fed });
	Rabbit.Definitions.Goals[0].Weight = 10.f;
	const FEcoFactId AtFood = GetOnlyArrivalFact(Rabbit);

	RunTargetFrames(Rabbit, Targets, 0, 2);
	TestTrue(TEXT("It walks to the plant, and is not there yet"), Walks.Starts == 1 && !Rabbit.Planning.Facts.Get(AtFood));

	// No outcome changes, so no re-score comes early.
	MoveAgent(Rabbit, *Legs, PlantPlace);
	const double NextEvaluationTime = Rabbit.NextEvaluationTime;
	RunTargetFrames(Rabbit, Targets, 2, 3);
	TestTrue(TEXT("At the plant, the retry says so without a re-score"), Rabbit.Planning.Facts.Get(AtFood) && Rabbit.NextEvaluationTime == NextEvaluationTime);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoTargetLookupTest_ARetryForgetsOldFailures, EcoSimTests::FTestBase, "EcoSim.Targets.Lookup.ARetryForgetsOldFailures", EcoSimTests::TestFlags)

bool FEcoTargetLookupTest_ARetryForgetsOldFailures::RunTest(const FString& Parameters)
{
	const FVector NearPlace(100.0, 0.0, 0.0);
	const FVector FarPlace(300.0, 0.0, 0.0);
	FEcoTargetList Targets;
	const FEcoTargetHandle Near = Targets.Add(MakePlantAt(NearPlace));
	Targets.Add(MakePlantAt(FarPlace));
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs = MakeCreatureAtOrigin();
	const FEcoReachTest CannotTell{ .Result = EEcoReach::CannotTell, .FailureReason = TEXT("TestOffNavMesh") };
	Legs->ReachAnswers.Add(NearPlace, CannotTell);
	Legs->ReachAnswers.Add(FarPlace, CannotTell);
	FEcoTestActionCalls Calls;
	FEcoTestActionCalls Fallback;
	FEcoAgentState Rabbit = MakeAgentWithFallback(*Legs, { MakeUseOf(Calls, TAG_TargetTest_Plant, TAG_TargetTest_KnowsFood) }, Fallback);
	Rabbit.Definitions.FailureMemorySeconds = 0.25f;
	Rabbit.RecordFailedTarget(Near, 0, EcoMoveFailure::NoPath, 0.0);

	RunTargetFrames(Rabbit, Targets, 0, 3);
	TestTrue(TEXT("While it cannot tell, the failure is still remembered and the fallback runs"), Rabbit.HasFailedRecently(Near) && Rabbit.RunningPlan.Goal == 1);

	// The failure is forgotten in the same update, between two re-scores.
	Legs->ReachAnswers.Reset();
	RunTargetFrames(Rabbit, Targets, 3, 4);
	TestTrue(TEXT("The nearest plant is as good as before, so the agent goes for it"), Rabbit.RunningPlan.Goal == 0 && GetHeldTarget(Rabbit, 0) == Near);
	return true;
}

#endif
