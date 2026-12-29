// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_MoveToTarget.h"
#include "Actions/EcoAction_RelieveNeed.h"
#include "Actions/EcoAction_Wander.h"
#include "AIController.h"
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
#include "GameFramework/Pawn.h"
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
	 * A rabbit in a test world, which explores, drinks, eats and rests, and a diary of what it does.
	 * It is set up on its component, as a designer would do it. Every setting not named here has its default value.
	 */
	struct FRabbitScenario
	{
		/** The labels of its actions, as they appear in the diary. */
		static inline const FName Wander = TEXT("Wander");
		static inline const FName GoToWater = TEXT("Go To Water");
		static inline const FName Drink = TEXT("Drink");
		static inline const FName GoToFood = TEXT("Go To Food");
		static inline const FName Eat = TEXT("Eat");
		static inline const FName Rest = TEXT("Rest");

		/** Every scenario uses the same random numbers each time, so a failure can be repeated. */
		static constexpr int32 RandomSeed = 1;

		/**
		 * The highest a need may get when there is water and food in range. The rabbit sets off soon
		 * after a need passes 0.5, so if one gets this high, something kept the rabbit from it.
		 */
		static constexpr float HighestNeed = 0.65f;

		/** Builds the world and puts the rabbit at the centre of its ground, with these needs. */
		FRabbitScenario(FAutomationTestBase& Test, const float Thirst, const float Hunger, const float Fatigue = 0.f)
			: NavWorld(Test)
		{
			FMath::RandInit(RandomSeed);
			UWorld& World = *NavWorld.TestWorld.World;
			Simulation = World.GetSubsystem<UEcoSimSubsystem>();
			check(Simulation);

			AgentComponent = NewObject<UEcoAgentComponent>(EcoSimTests::SpawnWalker(World, FVector(0.0, 0.0, 100.0))->GetOwner());
			AddNeed(TAG_ScenarioTest_Thirst, TAG_ScenarioTest_Hydrated, 120.f, Thirst);
			AddNeed(TAG_ScenarioTest_Hunger, TAG_ScenarioTest_Fed, 240.f, Hunger);
			AddNeed(TAG_ScenarioTest_Fatigue, TAG_ScenarioTest_Rested, 480.f, Fatigue);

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

			// The rabbit begins play here, so everything above must already be set.
			AgentComponent->RegisterComponent();
		}

		/** Adds a target of Kind on the ground at Location. Destroying the returned actor removes it. */
		AActor* AddTarget(const FGameplayTag& Kind, const FVector& Location) const
		{
			AActor* const Actor = NavWorld.TestWorld.World->SpawnActor<ATargetPoint>(Location, FRotator::ZeroRotator);
			UEcoTargetComponent* const Target = NewObject<UEcoTargetComponent>(Actor);
			Target->Kind = Kind;
			Target->RegisterComponent();
			return Actor;
		}

		/**
		 * Adds a pillar at Location that the NavMesh ignores, like a mesh that does not affect navigation.
		 * A walk to its middle gets stuck, and a walk past it slides around it.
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

		/** Runs until the rabbit next starts Action. Returns false if MaxSeconds of simulation time pass first. */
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

		/** What happened to one of the rabbit's needs during a run. */
		struct FNeedRecord
		{
			/** The need. */
			FGameplayTag Need;

			/** How many times its Satisfied Fact turned true, which only happens when an action finishes. */
			int32 TimesSatisfied = 0;

			/** Its highest value in any frame. */
			float Highest = 0.f;

			/** True if its Satisfied Fact was true in the last frame. */
			bool bIsSatisfied = false;
		};

		/** Runs for this much simulation time and returns a record for each need, in the rabbit's order. */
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

			/** How many actions the rabbit had started by then. This is also the diary index of the next one. */
			int32 ActionsBefore = 0;
		};

		/** Every plan of the rabbit that has failed since the world began, in order. */
		const TArray<FFailureRecord>& GetFailures() const
		{
			return Failures;
		}

		/** The labels of the actions that the rabbit started, in order. */
		const TArray<FName>& GetDiary() const
		{
			return Diary;
		}

		/** The actor of the target that Failure blames; null if it blames none or the target is gone. */
		const AActor* FindBlamed(const FEcoPlanFailure& Failure) const
		{
			const FEcoTarget* const Target = Simulation->FindTarget(Failure.BlamedTargetHandle);
			return Target ? Target->Actor.Get() : nullptr;
		}

		/** Checks the labels of the actions that the rabbit started, in order, and that none of its plans failed. */
		void TestStory(FAutomationTestBase& Test, const FString& Expected) const
		{
			const FString Story = FString::JoinBy(Diary, TEXT(", "), [](const FName Action) { return Action.ToString(); });
			Test.TestEqual(TEXT("What the rabbit did, in order"), Story, Expected);
			TestNoPlanFailed(Test);
		}

		/** Checks that no plan of the rabbit has failed since the world began. The last failure is never cleared. */
		void TestNoPlanFailed(FAutomationTestBase& Test) const
		{
			Test.TestEqual(TEXT("The reason of its last failed plan, with none expected"), GetState().GoalMemory.LastPlanFailure.Reason, FName());
		}

		/** Checks that no plan of the rabbit was stopped on the way, which is not a failure, since the world began. */
		void TestNoPlanStopped(FAutomationTestBase& Test) const
		{
			Test.TestEqual(TEXT("The goal of its last stopped plan, with none expected"), GetState().GoalMemory.LastStoppedPlan.Goal, static_cast<int32>(INDEX_NONE));
		}

		/** The longest time the rabbit stayed in one place, in seconds. Only RunAndWatchNeeds measures it. */
		double GetLongestStay() const
		{
			return LongestStay;
		}

		/** How many drinks, meals and rests have ended since the world began, finished or not. */
		int32 CountReliefsEnded() const
		{
			const TArray<FName> Reliefs = { Drink, Eat, Rest };
			const int32 Started = Diary.FilterByPredicate([&Reliefs](const FName Action) { return Reliefs.Contains(Action); }).Num();
			const bool bIsAtOne = LastAction != INDEX_NONE && Reliefs.Contains(GetState().Planning.Actions[LastAction].DebugName);
			return Started - (bIsAtOne ? 1 : 0);
		}

		/** The need's current value. */
		float GetNeed(const FGameplayTag& Need) const
		{
			return GetState().FindNeed(Need)->GetValue(Simulation->GetTimeSeconds());
		}

		/** Sets the need's current value. It goes on changing at the same rate. */
		void SetNeed(const FGameplayTag& Need, const float Value) const
		{
			GetState().FindNeed(Need)->Reduce(GetNeed(Need) - Value, Simulation->GetTimeSeconds());
		}

		/** Stops the walk through the rabbit's controller, as another system of the game would. */
		void StopWalkFromOutside() const
		{
			CastChecked<AAIController>(CastChecked<APawn>(AgentComponent->GetOwner())->GetController())->StopMovement();
		}

		/** Where the rabbit was at its last update. */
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

		/** Adds an action that lowers Need at a target of TargetKind, or where the rabbit stands if that is unset. */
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

		/** The rabbit's state in the simulation. */
		FEcoAgentState& GetState() const
		{
			FEcoAgentState* const State = Simulation->FindAgent(AgentComponent->GetAgentHandle());
			check(State);
			return *State;
		}

		/** True if the Satisfied Fact of the rabbit's need at Index is true. */
		bool IsSatisfied(const int32 Index) const
		{
			const FEcoAgentPlanning& Planning = GetState().Planning;
			return Planning.Facts.Get(Planning.NeedSatisfiedFacts[Index]);
		}

		/**
		 * Adds the running action to the diary if the rabbit started it since the last frame.
		 * A plan always waits a frame before its first action, so an action that starts again gets a new entry.
		 * An action that ends in the frame in which it starts gets none.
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

			// The next plan starts at least a frame later, so its first action is not in the diary yet.
			const FEcoPlanFailure& Failure = State.GoalMemory.LastPlanFailure;
			if (Failure.Goal != INDEX_NONE && (Failures.IsEmpty() || Failures.Last().Failure.Time < Failure.Time))
			{
				Failures.Add({ .Failure = Failure, .ActionsBefore = Diary.Num() });
			}
		}

		/** Starts a new stay if the rabbit has left its place, and keeps the longest one. */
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

		/** The simulation of that world. */
		UEcoSimSubsystem* Simulation = nullptr;

		/** The rabbit's component. Its actor lives as long as the world. */
		UEcoAgentComponent* AgentComponent = nullptr;

		/** The label of each action the rabbit started, in order, except those that ended in the frame they started. */
		TArray<FName> Diary;

		/** The rabbit's failed plans, in order. */
		TArray<FFailureRecord> Failures;

		/** The action that was running in the last frame, by action index; INDEX_NONE if there was none. */
		FEcoActionIndex LastAction = INDEX_NONE;

		/** How far from its place the rabbit can be and still count as there, in centimetres. */
		static constexpr double PlaceRadius = 50.0;

		/** Where the rabbit is staying. It starts at the centre of the ground. */
		FVector Place = FVector::ZeroVector;

		/** Simulation time when it came to that place. */
		double StaySince = 0.0;

		/** The longest it has stayed in one place, in seconds. */
		double LongestStay = 0.0;
	};
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_DrinksWhenThirsty, EcoSimTests::FTestBase, "EcoSim.Scenarios.DrinksWhenThirsty", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_DrinksWhenThirsty::RunTest(const FString& Parameters)
{
	// Thirst reaches its threshold after 2.4 seconds, before the rabbit can wander out of range of the water.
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

	// 10 m away, towards the middle of the ground, so it is always on the ground and within Sense Range.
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

	// Above its threshold, and soon above what is left of the thirst.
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
	// Thirst grows faster and its goal is first in the list, so by score alone the rabbit would go to the water.
	// It is wandering when both appear, 12 m and 4 m away, towards the middle of the ground.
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
	// From nearest to farthest, both from where the rabbit starts and from where it turns back.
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

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_GoesOnAfterItsWalkIsInterrupted, EcoSimTests::FTestBase, "EcoSim.Scenarios.GoesOnAfterItsWalkIsInterrupted", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_GoesOnAfterItsWalkIsInterrupted::RunTest(const FString& Parameters)
{
	FRabbitScenario Rabbit(*this, 0.6f, 0.f);
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(800.0, 0.0, 0.0));
	TestTrue(TEXT("The thirsty rabbit sets off for the water"), Rabbit.RunUntilItStarts(FRabbitScenario::GoToWater, 5.0));

	Rabbit.RunFor(0.5);
	AddExpectedMessagePlain(TEXT("move was interrupted by something else using its AI controller"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Rabbit.StopWalkFromOutside();
	TestTrue(TEXT("Stopped on the way, it sets off again at once"), Rabbit.RunUntilItStarts(FRabbitScenario::GoToWater, 0.2));
	TestTrue(TEXT("Then it drinks and explores"), Rabbit.RunUntilItStarts(FRabbitScenario::Wander, 15.0));
	Rabbit.TestStory(*this, TEXT("Go To Water, Go To Water, Drink, Wander"));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_TheGuidesFirstAgentDoesWhatItsPageSays, EcoSimTests::FTestBase, "EcoSim.Scenarios.TheGuidesFirstAgentDoesWhatItsPageSays", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_TheGuidesFirstAgentDoesWhatItsPageSays::RunTest(const FString& Parameters)
{
	// The Starting Values and the layout of docs/guide/designer/first-agent.md. The page says that the rabbit
	// drinks after about 12 s, eats after 24 s and rests after 48 s, or later if its exploring took it far away.
	FRabbitScenario Rabbit(*this, 0.4f, 0.4f, 0.4f);
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(1000.0, 0.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(-1000.0, 0.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(0.0, 1000.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(0.0, -1000.0, 0.0));

	TestTrue(TEXT("It explores at once"), Rabbit.RunUntilItStarts(FRabbitScenario::Wander, 1.0));
	Rabbit.RunFor(9.0);
	TestFalse(TEXT("It does not drink before about 12 s"), Rabbit.GetDiary().Contains(FRabbitScenario::Drink));
	TestTrue(TEXT("Then it drinks"), Rabbit.RunUntilItStarts(FRabbitScenario::Drink, 15.0));
	TestFalse(TEXT("Before it eats"), Rabbit.GetDiary().Contains(FRabbitScenario::Eat));
	TestTrue(TEXT("Then it eats"), Rabbit.RunUntilItStarts(FRabbitScenario::Eat, 15.0));
	TestFalse(TEXT("Before it rests"), Rabbit.GetDiary().Contains(FRabbitScenario::Rest));
	TestTrue(TEXT("Then it rests, all within about a minute"), Rabbit.RunUntilItStarts(FRabbitScenario::Rest, 25.0));
	Rabbit.TestNoPlanFailed(*this);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_LivesForThirtyMinutes, EcoSimTests::FTestBase, "EcoSim.Scenarios.LivesForThirtyMinutes", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_LivesForThirtyMinutes::RunTest(const FString& Parameters)
{
	// Two of each, so one is always within Sense Range, or a few steps from it, wherever the rabbit wanders.
	FRabbitScenario Rabbit(*this, 0.f, 0.f);
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(1000.0, 0.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Water, FVector(-1000.0, 0.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(0.0, 1000.0, 0.0));
	Rabbit.AddTarget(TAG_ScenarioTest_Plant, FVector(0.0, -1000.0, 0.0));

	// A need could stay low even if every drink were cut short, so each one must also be satisfied in every 10 minutes.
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

	// No pause, drink, meal or rest lasts this long, so a rabbit that stays is stuck, even with every need met.
	AddInfo(FString::Printf(TEXT("Longest time in one place: %.1f s"), Rabbit.GetLongestStay()));
	TestTrue(TEXT("It never stays 15 seconds in one place"), Rabbit.GetLongestStay() < 15.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoScenarioTest_LivesBesideABlockedPlant, EcoSimTests::FTestBase, "EcoSim.Scenarios.LivesBesideABlockedPlant", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoScenarioTest_LivesBesideABlockedPlant::RunTest(const FString& Parameters)
{
	// The rabbit is hungry and nearer to the blocked plant, so its first walk to food ends at the pillar.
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

		// The run may end before the rabbit does anything after the last failure.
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
