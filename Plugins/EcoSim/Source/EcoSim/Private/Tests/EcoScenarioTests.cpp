// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_MoveToTarget.h"
#include "Actions/EcoAction_RelieveNeed.h"
#include "Actions/EcoAction_Wander.h"
#include "Components/CapsuleComponent.h"
#include "EcoAgentComponent.h"
#include "EcoAgentState.h"
#include "EcoGoalSelection.h"
#include "EcoNavMeshTestWorld.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "EcoTestLocomotion.h"
#include "Engine/CollisionProfile.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Locomotion/EcoMoveTypes.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "StructUtils/InstancedStruct.h"
#include "Targets/EcoTargetComponent.h"
#include "Targets/EcoTargetList.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_Thirst, "Need.Test.Scenario.Thirst");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_Hunger, "Need.Test.Scenario.Hunger");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_Fatigue, "Need.Test.Scenario.Fatigue");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_Hydrated, "Fact.Test.Scenario.Hydrated");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_Fed, "Fact.Test.Scenario.Fed");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_Rested, "Fact.Test.Scenario.Rested");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_Explored, "Fact.Test.Scenario.Explored");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_GoalDrink, "Goal.Test.Scenario.Drink");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_GoalEat, "Goal.Test.Scenario.Eat");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_GoalRest, "Goal.Test.Scenario.Rest");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_GoalExplore, "Goal.Test.Scenario.Explore");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_Water, "Target.Test.Scenario.Water");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ScenarioTest_Plant, "Target.Test.Scenario.Plant");

	/**
	 * One rabbit in a test world, which explores, drinks, eats and rests, and a diary of what it does.
	 * It is set up as a designer would, on its component, with every setting not named here at its default.
	 */
	struct FRabbitScenario
	{
		/** The labels of its actions, as the diary writes them. */
		static inline const FName Wander = TEXT("Wander");
		static inline const FName GoToWater = TEXT("Go To Water");
		static inline const FName Drink = TEXT("Drink");
		static inline const FName GoToFood = TEXT("Go To Food");
		static inline const FName Eat = TEXT("Eat");
		static inline const FName Rest = TEXT("Rest");

		/** Every scenario draws the same random numbers each time, so one that fails can be repeated. */
		static constexpr int32 RandomSeed = 1;

		/**
		 * The highest a need may get with water and food in range. A thirsty or hungry rabbit sets off
		 * soon after the need passes 0.5, so one that gets this high was kept from what it needs.
		 */
		static constexpr float HighestNeed = 0.65f;

		/** Builds the world and puts the rabbit at the centre of its ground, with these needs and no fatigue. */
		FRabbitScenario(FAutomationTestBase& Test, const float Thirst, const float Hunger)
			: NavWorld(Test)
		{
			FMath::RandInit(RandomSeed);
			UWorld& World = *NavWorld.TestWorld.World;
			Simulation = World.GetSubsystem<UEcoSimSubsystem>();
			check(Simulation);

			AgentComponent = NewObject<UEcoAgentComponent>(EcoSimTests::SpawnWalker(World, FVector(0.0, 0.0, 100.0))->GetOwner());
			AddNeed(TAG_ScenarioTest_Thirst, TAG_ScenarioTest_Hydrated, 120.f, Thirst);
			AddNeed(TAG_ScenarioTest_Hunger, TAG_ScenarioTest_Fed, 240.f, Hunger);
			AddNeed(TAG_ScenarioTest_Fatigue, TAG_ScenarioTest_Rested, 480.f, 0.f);

			AddGoal(TAG_ScenarioTest_GoalDrink, TAG_ScenarioTest_Hydrated, TAG_ScenarioTest_Thirst, 10.f);
			AddGoal(TAG_ScenarioTest_GoalEat, TAG_ScenarioTest_Fed, TAG_ScenarioTest_Hunger, 10.f);
			AddGoal(TAG_ScenarioTest_GoalRest, TAG_ScenarioTest_Rested, TAG_ScenarioTest_Fatigue, 1.f);
			AddGoal(TAG_ScenarioTest_GoalExplore, TAG_ScenarioTest_Explored, FGameplayTag(), 0.2f);

			FEcoAction_Wander Exploring;
			Exploring.Label = Wander;
			Exploring.EffectsTrue.AddTag(TAG_ScenarioTest_Explored);
			AgentComponent->Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_Wander>(Exploring));
			AddWalk(GoToWater, TAG_ScenarioTest_Water);
			AddRelief(Drink, TAG_ScenarioTest_Thirst, TAG_ScenarioTest_Hydrated, TAG_ScenarioTest_Water);
			AddWalk(GoToFood, TAG_ScenarioTest_Plant);
			AddRelief(Eat, TAG_ScenarioTest_Hunger, TAG_ScenarioTest_Fed, TAG_ScenarioTest_Plant);
			AddRelief(Rest, TAG_ScenarioTest_Fatigue, TAG_ScenarioTest_Rested, FGameplayTag());

			// The rabbit begins play here, so everything above must be set by now.
			AgentComponent->RegisterComponent();
		}

		/** Puts something the rabbit can use on the ground at Location. Destroying the actor takes it away. */
		AActor* AddTarget(const FGameplayTag& Kind, const FVector& Location) const
		{
			AActor* const Actor = NavWorld.TestWorld.World->SpawnActor<ATargetPoint>(Location, FRotator::ZeroRotator);
			UEcoTargetComponent* const Target = NewObject<UEcoTargetComponent>(Actor);
			Target->Kind = Kind;
			Target->RegisterComponent();
			return Actor;
		}

		/**
		 * Puts a pillar that the NavMesh does not show at Location, as a mesh set not to affect navigation is.
		 * A walk to its middle ends stuck; a walk past it slides round it.
		 */
		void AddHiddenPillar(const FVector& Location) const
		{
			AActor* const Actor = NavWorld.TestWorld.World->SpawnActor<ATargetPoint>(Location, FRotator::ZeroRotator);
			UCapsuleComponent* const Pillar = NewObject<UCapsuleComponent>(Actor);
			Pillar->InitCapsuleSize(100.f, 300.f);
			Pillar->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Pillar->SetCanEverAffectNavigation(false);
			Pillar->SetupAttachment(Actor->GetRootComponent());
			Pillar->RegisterComponent();
		}

		/** Runs until the rabbit starts Action, from now on; false if MaxSeconds of simulation time pass first. */
		bool RunUntilItStarts(const FName Action, const double MaxSeconds)
		{
			const int32 EntriesBefore = Diary.Num();
			return NavWorld.TickUntil([this, Action, EntriesBefore]
			{
				WriteDiary();
				return Diary.Num() > EntriesBefore && Diary.Last() == Action;
			}, MaxSeconds);
		}

		/** Runs for this much simulation time. */
		void RunFor(const double Seconds)
		{
			NavWorld.TickUntil([this]
			{
				WriteDiary();
				return false;
			}, Seconds);
		}

		/** What one of the rabbit's needs went through during a run. */
		struct FNeedRecord
		{
			/** The need. */
			FGameplayTag Need;

			/** How often its Satisfied Fact turned true, which only an action that finishes brings about. */
			int32 TimesSatisfied = 0;

			/** Its highest value at any frame. */
			float Highest = 0.f;

			/** Whether its Satisfied Fact was true at the last frame. */
			bool bIsSatisfied = false;
		};

		/** Runs for this much simulation time and returns what each need went through, in the rabbit's order. */
		TArray<FNeedRecord> RunAndWatchNeeds(const double Seconds)
		{
			TArray<FNeedRecord> Records;
			const FEcoAgentState& State = GetState();
			for (int32 Index = 0; Index < State.Needs.Num(); ++Index)
			{
				Records.Add({ .Need = State.Needs[Index].Tag, .bIsSatisfied = IsSatisfied(Index) });
			}

			NavWorld.TickUntil([this, &Records]
			{
				WriteDiary();
				WatchPlace();
				for (int32 Index = 0; Index < Records.Num(); ++Index)
				{
					FNeedRecord& Record = Records[Index];
					const bool bWasSatisfied = Record.bIsSatisfied;
					Record.bIsSatisfied = IsSatisfied(Index);
					Record.TimesSatisfied += Record.bIsSatisfied && !bWasSatisfied ? 1 : 0;
					Record.Highest = FMath::Max(Record.Highest, GetNeed(Record.Need));
				}

				return false;
			}, Seconds);
			return Records;
		}

		/** One of the rabbit's plans that failed. */
		struct FFailureRecord
		{
			/** What failed and why. */
			FEcoPlanFailure Failure;

			/** How many actions the rabbit had started by then, so the next one is at this index of the diary. */
			int32 ActionsBefore = 0;
		};

		/** Every plan of the rabbit that failed since the world began, in order. */
		const TArray<FFailureRecord>& GetFailures() const
		{
			return Failures;
		}

		/** The labels of the actions the rabbit started, in order. */
		const TArray<FName>& GetDiary() const
		{
			return Diary;
		}

		/** The actor of the target that Failure blames; null if it blames none or that one is gone. */
		const AActor* FindBlamed(const FEcoPlanFailure& Failure) const
		{
			const FEcoTarget* const Target = Simulation->FindTarget(Failure.BlamedTargetHandle);
			return Target ? Target->Actor.Get() : nullptr;
		}

		/** Checks what the rabbit did, as the labels of the actions it started, and that none of its plans failed. */
		void TestStory(FAutomationTestBase& Test, const FString& Expected) const
		{
			const FString Story = FString::JoinBy(Diary, TEXT(", "), [](const FName Action) { return Action.ToString(); });
			Test.TestEqual(TEXT("What the rabbit did, in order"), Story, Expected);
			TestNoPlanFailed(Test);
		}

		/** Checks that none of the rabbit's plans failed since the world began; the last failure is never forgotten. */
		void TestNoPlanFailed(FAutomationTestBase& Test) const
		{
			Test.TestEqual(TEXT("The reason of its last failed plan, with none expected"), GetState().GoalMemory.LastPlanFailure.Reason, FName());
		}

		/** Checks that none of the rabbit's plans was stopped on the way since the world began, which is not a failure. */
		void TestNoPlanStopped(FAutomationTestBase& Test) const
		{
			Test.TestEqual(TEXT("The goal of its last stopped plan, with none expected"), GetState().GoalMemory.LastStoppedPlan.Goal, static_cast<int32>(INDEX_NONE));
		}

		/** The longest time the rabbit stayed in one place, in seconds, in the runs that watch its needs. */
		double GetLongestStay() const
		{
			return LongestStay;
		}

		/** How many drinks, meals and rests ended since the world began, whether finished or cut short. */
		int32 CountReliefsEnded() const
		{
			const TArray<FName> Reliefs = { Drink, Eat, Rest };
			const int32 Started = Diary.FilterByPredicate([&Reliefs](const FName Action) { return Reliefs.Contains(Action); }).Num();
			const bool bIsAtOne = LastAction != INDEX_NONE && Reliefs.Contains(GetState().Planning.Actions[LastAction].DebugName);
			return Started - (bIsAtOne ? 1 : 0);
		}

		/** The need's value now. */
		float GetNeed(const FGameplayTag& Need) const
		{
			return GetState().FindNeed(Need)->GetValue(Simulation->GetTimeSeconds());
		}

		/** Sets the need's value now; it goes on changing as it did. */
		void SetNeed(const FGameplayTag& Need, const float Value) const
		{
			GetState().FindNeed(Need)->Reduce(GetNeed(Need) - Value, Simulation->GetTimeSeconds());
		}

		/** Where the rabbit stood at its last update. */
		FVector GetLocation() const
		{
			return GetState().Location.GetValue();
		}

	private:
		void AddNeed(const FGameplayTag& Tag, const FGameplayTag& SatisfiedFact, const float SecondsToDesperate, const float StartingValue) const
		{
			FEcoNeedDefinition& Need = AgentComponent->Needs.AddDefaulted_GetRef();
			Need.Tag = Tag;
			Need.SatisfiedFact = SatisfiedFact;
			Need.SecondsToDesperate = SecondsToDesperate;
			Need.StartingValue = StartingValue;
		}

		void AddGoal(const FGameplayTag& Tag, const FGameplayTag& RequiredFact, const FGameplayTag& Need, const float Weight) const
		{
			FEcoGoalDefinition& Goal = AgentComponent->Goals.AddDefaulted_GetRef();
			Goal.Tag = Tag;
			Goal.RequiredFacts.AddTag(RequiredFact);
			Goal.Need = Need;
			Goal.Weight = Weight;
		}

		void AddWalk(const FName Label, const FGameplayTag& TargetKind) const
		{
			FEcoAction_MoveToTarget Walk;
			Walk.Label = Label;
			Walk.TargetKinds.AddTag(TargetKind);
			AgentComponent->Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(Walk));
		}

		/** An action that lowers Need, at a target of TargetKind, or where the rabbit stands if that is unset. */
		void AddRelief(const FName Label, const FGameplayTag& Need, const FGameplayTag& SatisfiedFact, const FGameplayTag& TargetKind) const
		{
			FEcoAction_RelieveNeed Relief;
			Relief.Label = Label;
			Relief.Need = Need;
			Relief.EffectsTrue.AddTag(SatisfiedFact);
			if (TargetKind.IsValid())
			{
				Relief.TargetKinds.AddTag(TargetKind);
			}

			AgentComponent->Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_RelieveNeed>(Relief));
		}

		/** What the simulation knows about the rabbit. */
		FEcoAgentState& GetState() const
		{
			FEcoAgentState* const State = Simulation->FindAgent(AgentComponent->GetAgentHandle());
			check(State);
			return *State;
		}

		/** Whether the Satisfied Fact of the rabbit's need at Index is true. */
		bool IsSatisfied(const int32 Index) const
		{
			const FEcoAgentPlanning& Planning = GetState().Planning;
			return Planning.Facts.Get(Planning.NeedSatisfiedFacts[Index]);
		}

		/**
		 * Adds the running action if the rabbit started it since the last frame. A plan always waits a frame before its
		 * first action, so an action started again is a new entry; one that ends in the frame it starts leaves none.
		 */
		void WriteDiary()
		{
			const FEcoAgentState& State = GetState();
			const FEcoActionIndex Action = State.RunningPlan.bActionStarted ? State.RunningPlan.Cursor.GetCurrentAction() : INDEX_NONE;
			if (Action != INDEX_NONE && Action != LastAction)
			{
				Diary.Add(State.Planning.Actions[Action].DebugName);
			}

			LastAction = Action;

			// The next plan starts a frame later at the earliest, so the diary does not hold its first action yet.
			const FEcoPlanFailure& Failure = State.GoalMemory.LastPlanFailure;
			if (Failure.Goal != INDEX_NONE && (Failures.IsEmpty() || Failures.Last().Failure.Time < Failure.Time))
			{
				Failures.Add({ .Failure = Failure, .ActionsBefore = Diary.Num() });
			}
		}

		/** Starts a new stay when the rabbit has left its place, and keeps the longest one. */
		void WatchPlace()
		{
			const FVector Location = AgentComponent->GetOwner()->GetActorLocation();
			const double Now = Simulation->GetTimeSeconds();
			if (FVector::Dist2D(Location, Place) > PlaceRadius)
			{
				Place = Location;
				StaySince = Now;
			}

			LongestStay = FMath::Max(LongestStay, Now - StaySince);
		}

		/** The world the rabbit lives in. */
		EcoSimTests::FNavMeshTestWorld NavWorld;

		/** That world's simulation. */
		UEcoSimSubsystem* Simulation = nullptr;

		/** The rabbit's component; its actor lives as long as the world. */
		UEcoAgentComponent* AgentComponent = nullptr;

		/** The label of each action the rabbit started, in order, except those that ended in the frame they started. */
		TArray<FName> Diary;

		/** The rabbit's plans that failed, in order. */
		TArray<FFailureRecord> Failures;

		/** The action that ran at the last frame, an index into the rabbit's actions; INDEX_NONE if none did. */
		FEcoActionIndex LastAction = INDEX_NONE;

		/** How far from its place the rabbit can be and still count as staying there, in centimetres. */
		static constexpr double PlaceRadius = 50.0;

		/** Where the rabbit is staying; it starts at the centre of the ground. */
		FVector Place = FVector::ZeroVector;

		/** When it came to that place. */
		double StaySince = 0.0;

		/** The longest it stayed in one place. */
		double LongestStay = 0.0;
	};
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_DrinksWhenThirsty, EcoSimTests::FTestBase, "EcoSim.Scenarios.DrinksWhenThirsty", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_DrinksWhenThirsty::RunTest(const FString& Parameters)
{
	// Thirst reaches its threshold after 2.4 seconds, too soon for the rabbit to wander out of range of the water.
	FRabbitScenario Rabbit(*this, 0.48f, 0.f);
	const FVector Pond(800.0, 0.0, 0.0);
	Rabbit.AddTarget(TAG_ScenarioTest_Water, Pond);

	TestTrue(TEXT("Once thirsty, the rabbit stops exploring and drinks"), Rabbit.RunUntilItStarts(FRabbitScenario::Drink, 15.0));
	TestTrue(TEXT("At the water"), FVector::Dist2D(Rabbit.GetLocation(), Pond) < 150.0);
	TestTrue(TEXT("Then it explores again"), Rabbit.RunUntilItStarts(FRabbitScenario::Wander, 10.0));
	TestNearlyEqual(TEXT("With its thirst gone"), Rabbit.GetNeed(TAG_ScenarioTest_Thirst), 0.f, 0.01f);
	Rabbit.TestStory(*this, TEXT("Wander, Go To Water, Drink, Wander"));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_FindsWaterThatAppears, EcoSimTests::FTestBase, "EcoSim.Scenarios.FindsWaterThatAppears", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_FindsWaterThatAppears::RunTest(const FString& Parameters)
{
	FRabbitScenario Rabbit(*this, 0.6f, 0.f);

	Rabbit.RunFor(5.0);
	Rabbit.TestStory(*this, TEXT("Wander"));

	// 10 m away, towards the middle of the ground, so it is always on it and within Sense Range.
	const FVector Location = Rabbit.GetLocation();
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(Location.X + (Location.X > 0.0 ? -1000.0 : 1000.0), Location.Y, 0.0));

	TestTrue(TEXT("Thirsty all along, the rabbit drinks soon after water appears"), Rabbit.RunUntilItStarts(FRabbitScenario::Drink, 10.0));
	TestTrue(TEXT("Then it explores again"), Rabbit.RunUntilItStarts(FRabbitScenario::Wander, 10.0));
	Rabbit.TestStory(*this, TEXT("Wander, Go To Water, Drink, Wander"));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_FinishesItsDrinkBeforeItEats, EcoSimTests::FTestBase, "EcoSim.Scenarios.FinishesItsDrinkBeforeItEats", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_FinishesItsDrinkBeforeItEats::RunTest(const FString& Parameters)
{
	FRabbitScenario Rabbit(*this, 0.6f, 0.f);
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(600.0, 0.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(-600.0, 0.0, 0.0));

	TestTrue(TEXT("The thirsty rabbit drinks"), Rabbit.RunUntilItStarts(FRabbitScenario::Drink, 10.0));

	// Past its threshold, and soon above what is left of the thirst.
	Rabbit.SetNeed(TAG_ScenarioTest_Hunger, 0.55f);

	TestTrue(TEXT("Hungry since it began to drink, it goes to the plant"), Rabbit.RunUntilItStarts(FRabbitScenario::GoToFood, 10.0));
	TestNearlyEqual(TEXT("But only with its thirst gone"), Rabbit.GetNeed(TAG_ScenarioTest_Thirst), 0.f, 0.01f);
	TestTrue(TEXT("Then it eats and explores"), Rabbit.RunUntilItStarts(FRabbitScenario::Wander, 15.0));
	TestNearlyEqual(TEXT("With its hunger gone"), Rabbit.GetNeed(TAG_ScenarioTest_Hunger), 0.f, 0.01f);
	Rabbit.TestStory(*this, TEXT("Go To Water, Drink, Go To Food, Eat, Wander"));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_HungryAndThirstyTakesTheNearerFirst, EcoSimTests::FTestBase, "EcoSim.Scenarios.HungryAndThirstyTakesTheNearerFirst", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_HungryAndThirstyTakesTheNearerFirst::RunTest(const FString& Parameters)
{
	// Thirst grows faster and its goal is listed first, so by score alone it would go to the water.
	// It wanders when both appear, 12 m and 4 m away, towards the middle of the ground.
	FRabbitScenario Rabbit(*this, 0.6f, 0.6f);
	Rabbit.RunFor(1.5);
	const FVector Place = Rabbit.GetLocation();
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(Place.X > 0.0 ? Place.X - 1200.0 : Place.X + 1200.0, Place.Y, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(Place.X, Place.Y > 0.0 ? Place.Y - 400.0 : Place.Y + 400.0, 0.0));

	TestTrue(TEXT("About as hungry as thirsty, the rabbit goes to the nearer plant"), Rabbit.RunUntilItStarts(FRabbitScenario::GoToFood, 5.0));
	TestTrue(TEXT("Then it drinks and explores"), Rabbit.RunUntilItStarts(FRabbitScenario::Wander, 30.0));
	Rabbit.TestStory(*this, TEXT("Wander, Go To Food, Eat, Go To Water, Drink, Wander"));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_GoesToAnotherPlantWhenItsOwnIsGone, EcoSimTests::FTestBase, "EcoSim.Scenarios.GoesToAnotherPlantWhenItsOwnIsGone", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_GoesToAnotherPlantWhenItsOwnIsGone::RunTest(const FString& Parameters)
{
	// From the nearest to the farthest, both from where the rabbit starts and from where it turns back.
	FRabbitScenario Rabbit(*this, 0.f, 0.9f);
	const FVector Last(-1200.0, 600.0, 0.0);
	AActor* const First = Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(800.0, 0.0, 0.0));
	AActor* const Second = Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(0.0, 1200.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Plant, Last);

	TestTrue(TEXT("The hungry rabbit sets off for the nearest plant"), Rabbit.RunUntilItStarts(FRabbitScenario::GoToFood, 5.0));
	Rabbit.RunFor(0.5);
	First->Destroy();
	TestTrue(TEXT("That plant gone on the way, it eats at the next one"), Rabbit.RunUntilItStarts(FRabbitScenario::Eat, 10.0));

	Rabbit.RunFor(1.0);
	const float HungerLeft = Rabbit.GetNeed(TAG_ScenarioTest_Hunger);
	Second->Destroy();
	TestTrue(TEXT("That one gone during the meal, it goes on eating at the last one"), Rabbit.RunUntilItStarts(FRabbitScenario::Eat, 10.0));
	TestTrue(TEXT("Where it now stands"), FVector::Dist2D(Rabbit.GetLocation(), Last) < 150.0);
	TestNearlyEqual(TEXT("And keeps what it ate before"), Rabbit.GetNeed(TAG_ScenarioTest_Hunger), HungerLeft, 0.05f);

	TestTrue(TEXT("Its meal finished, it explores"), Rabbit.RunUntilItStarts(FRabbitScenario::Wander, 10.0));
	TestNearlyEqual(TEXT("With its hunger gone"), Rabbit.GetNeed(TAG_ScenarioTest_Hunger), 0.f, 0.01f);
	Rabbit.TestStory(*this, TEXT("Go To Food, Go To Food, Eat, Go To Food, Eat, Wander"));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_LivesForThirtyMinutes, EcoSimTests::FTestBase, "EcoSim.Scenarios.LivesForThirtyMinutes", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_LivesForThirtyMinutes::RunTest(const FString& Parameters)
{
	// Two of each, so that wherever the rabbit wanders, one is within Sense Range or a few steps away.
	FRabbitScenario Rabbit(*this, 0.f, 0.f);
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(1000.0, 0.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(-1000.0, 0.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(0.0, 1000.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(0.0, -1000.0, 0.0));

	// Needs can stay low while every drink is cut short, so each must also be satisfied in every 10 minutes.
	int32 TimesSatisfied = 0;
	for (int32 Minute = 0; Minute < 30; Minute += 10)
	{
		for (const FRabbitScenario::FNeedRecord& Record : Rabbit.RunAndWatchNeeds(600.0))
		{
			TimesSatisfied += Record.TimesSatisfied;
			const FString What = FString::Printf(TEXT("%s, minutes %d to %d: "), *Record.Need.GetTagLeafName().ToString(), Minute, Minute + 10);
			AddInfo(FString::Printf(TEXT("%ssatisfied %d times, highest value %.2f"), *What, Record.TimesSatisfied, Record.Highest));
			TestTrue(What + TEXT("satisfied at least once"), Record.TimesSatisfied > 0);
			TestTrue(What + TEXT("never as high as if the rabbit were kept from what it needs"), Record.Highest < FRabbitScenario::HighestNeed);
		}
	}

	Rabbit.TestNoPlanFailed(*this);
	Rabbit.TestNoPlanStopped(*this);
	TestEqual(TEXT("Every drink, meal and rest that ended had satisfied its need"), TimesSatisfied, Rabbit.CountReliefsEnded());

	// No pause, drink, meal or rest lasts this long, so a rabbit that does is stuck, even with every need met.
	AddInfo(FString::Printf(TEXT("Longest time in one place: %.1f s"), Rabbit.GetLongestStay()));
	TestTrue(TEXT("It never stays 15 seconds in one place"), Rabbit.GetLongestStay() < 15.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_LivesBesideABlockedPlant, EcoSimTests::FTestBase, "EcoSim.Scenarios.LivesBesideABlockedPlant", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_LivesBesideABlockedPlant::RunTest(const FString& Parameters)
{
	// Hungry and nearer the blocked plant, so its first walk to food ends at the pillar, whatever it does later.
	// The other plant is within Sense Range from every side of the pillar.
	FRabbitScenario Rabbit(*this, 0.f, 0.5f);
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(1000.0, 0.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(-1000.0, 0.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(0.0, -700.0, 0.0));
	const FVector Blocked(0.0, 600.0, 0.0);
	const AActor* const BlockedPlant = Rabbit.AddTarget(TAG_ScenarioTest_Plant, Blocked);
	Rabbit.AddHiddenPillar(Blocked);

	for (const FRabbitScenario::FNeedRecord& Record : Rabbit.RunAndWatchNeeds(600.0))
	{
		const FString Need = Record.Need.GetTagLeafName().ToString();
		AddInfo(FString::Printf(TEXT("%s: satisfied %d times, highest value %.2f"), *Need, Record.TimesSatisfied, Record.Highest));
		TestTrue(Need + TEXT(": never as high as if the rabbit were kept from what it needs"), Record.Highest < FRabbitScenario::HighestNeed);
	}

	int32 TimesBlocked = 0;
	for (const FRabbitScenario::FFailureRecord& Record : Rabbit.GetFailures())
	{
		const FString When = FString::Printf(TEXT("The failure at %.1f s"), Record.Failure.Time);
		TestEqual(When + TEXT(" is a walk that got stuck"), Record.Failure.Reason, EcoMoveFailure::Stuck);

		// Of the last failure, the run may end before what follows.
		const TArray<FName>& Diary = Rabbit.GetDiary();
		if (Rabbit.FindBlamed(Record.Failure) == BlockedPlant && Diary.IsValidIndex(Record.ActionsBefore + 1))
		{
			++TimesBlocked;
			TestTrue(When + TEXT(" sends the rabbit to the other plant at once, and it eats there"),
				Diary[Record.ActionsBefore] == FRabbitScenario::GoToFood && Diary[Record.ActionsBefore + 1] == FRabbitScenario::Eat);
		}
	}

	AddInfo(FString::Printf(TEXT("Walks that ended at the pillar: %d"), TimesBlocked));
	TestTrue(TEXT("The pillar stopped it at least once"), TimesBlocked > 0);
	return true;
}

#endif
