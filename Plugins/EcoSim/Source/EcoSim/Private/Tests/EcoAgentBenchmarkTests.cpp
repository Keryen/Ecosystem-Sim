// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_MoveToTarget.h"
#include "EcoAgentState.h"
#include "EcoAgentUpdate.h"
#include "EcoFakeLocomotion.h"
#include "EcoNavMeshTestWorld.h"
#include "EcoPlanSearch.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "EcoTestLocomotion.h"
#include "GameFramework/Pawn.h"
#include "HAL/PlatformTime.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Math/NumericLimits.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Targets/EcoTargetList.h"
#include "Templates/Function.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Plant, "Target.Test.Benchmark.Plant");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Water, "Target.Test.Benchmark.Water");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Fed, "Fact.Test.Benchmark.Fed");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_AtPlant, "Fact.Test.Benchmark.AtPlant");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_AtWater, "Fact.Test.Benchmark.AtWater");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Never, "Fact.Test.Benchmark.Never");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Part1, "Fact.Test.Benchmark.Part1");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Part2, "Fact.Test.Benchmark.Part2");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Part3, "Fact.Test.Benchmark.Part3");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Part4, "Fact.Test.Benchmark.Part4");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Part5, "Fact.Test.Benchmark.Part5");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Part6, "Fact.Test.Benchmark.Part6");

	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Nest, "Target.Test.Benchmark.Nest");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Shade, "Target.Test.Benchmark.Shade");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Watered, "Fact.Test.Benchmark.Watered");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Rested, "Fact.Test.Benchmark.Rested");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_AgentBenchmark_Cool, "Fact.Test.Benchmark.Cool");

	/** Times 5 repetitions of 1000 calls, after a warm-up call. Returns the fastest, in microseconds per call. */
	double MeasureFastest(const TFunctionRef<void()> Call)
	{
		constexpr int32 Repetitions = 5;
		constexpr int32 CallsPerRepetition = 1000;
		Call();
		double MinMicroseconds = TNumericLimits<double>::Max();
		for (int32 Repetition = 0; Repetition < Repetitions; ++Repetition)
		{
			const double StartSeconds = FPlatformTime::Seconds();
			for (int32 Index = 0; Index < CallsPerRepetition; ++Index)
			{
				Call();
			}

			MinMicroseconds = FMath::Min(MinMicroseconds, (FPlatformTime::Seconds() - StartSeconds) * 1.0e6 / CallsPerRepetition);
		}

		return MinMicroseconds;
	}

	/**
	 * Times the re-score of an agent on a NavMesh that looks for a target for each of its NumSets goals
	 * and follows a fallback. Returns the fastest repetition, in microseconds.
	 * Each goal has a walk to its own set of target kinds and an action that uses that target.
	 * The action needs a fact that is never true, so every re-score looks for the targets and no plan starts a walk.
	 * NumTargets targets, shared between the sets, stand around the agent.
	 * If bSelects is false, the agent gets no target list and selects nothing.
	 */
	double MeasureLookingRescore(FAutomationTestBase& Test, UEcoNavMeshLocomotionComponent& Legs, const int32 NumSets, const int32 NumTargets, const bool bSelects)
	{
		struct FSet
		{
			FGameplayTag Kind;
			FGameplayTag Satisfied;
		};
		const FSet Sets[] = {
			{ TAG_AgentBenchmark_Plant, TAG_AgentBenchmark_Fed },
			{ TAG_AgentBenchmark_Water, TAG_AgentBenchmark_Watered },
			{ TAG_AgentBenchmark_Nest, TAG_AgentBenchmark_Rested },
			{ TAG_AgentBenchmark_Shade, TAG_AgentBenchmark_Cool },
		};

		FEcoAgentState Agent;
		for (const FSet& Set : MakeArrayView(Sets, NumSets))
		{
			FEcoAction_MoveToTarget Walk;
			Walk.TargetKinds = FGameplayTagContainer(Set.Kind);
			Agent.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(Walk));

			FEcoTestAction Use;
			Use.TargetKinds = FGameplayTagContainer(Set.Kind);
			Use.bWorksFromAfar = false;
			Use.PreconditionsTrue.AddTag(TAG_AgentBenchmark_Never);
			Use.EffectsTrue.AddTag(Set.Satisfied);
			Agent.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Use));

			FEcoGoalDefinition Goal;
			Goal.RequiredFacts.AddTag(Set.Satisfied);
			Agent.Definitions.Goals.Add(Goal);
		}

		// Scores below the others even with its inertia, or a re-score would stop at it and look for nothing.
		FEcoGoalDefinition Fallback;
		Fallback.Weight = 0.1f;
		Agent.Definitions.Goals.Add(Fallback);
		Agent.Planning.Build(Agent.Definitions);
		Agent.Locomotion = &Legs;
		Agent.Location = CastChecked<APawn>(Legs.GetOwner())->GetNavAgentLocation();

		// A square grid over the ground, so there are targets at every distance and some are beyond the Sense Range.
		FEcoTargetList Targets;
		constexpr double GridHalfSize = EcoSimTests::FNavMeshTestWorld::GroundHalfSize - 200.0;
		const int32 PerRow = FMath::CeilToInt32(FMath::Sqrt(static_cast<double>(NumTargets)));
		for (int32 Index = 0; Index < NumTargets; ++Index)
		{
			const double X = GridHalfSize * (2.0 * (Index % PerRow) / (PerRow - 1) - 1.0);
			const double Y = GridHalfSize * (2.0 * (Index / PerRow) / (PerRow - 1) - 1.0);
			Targets.Add({ .Kind = Sets[Index % NumSets].Kind, .Location = FVector(X, Y, 0.0) });
		}

		constexpr float FrameSeconds = 0.1f;
		FEcoPlanScratch Scratch;
		const double Microseconds = MeasureFastest([&]()
		{
			EcoAgentUpdate::Tick(Agent, Scratch, Agent.NextEvaluationTime, FrameSeconds, nullptr, bSelects ? &Targets : nullptr);
		});
		Test.TestTrue(TEXT("It pursued the fallback, the only goal with a plan"), Agent.GoalMemory.CurrentGoal == NumSets);
		const int32 NumLookedFor = Agent.TargetSelections.FilterByPredicate([](const FEcoTargetSelection& Selection) { return Selection.Outcome != EEcoTargetSelectionOutcome::NotLookedFor; }).Num();
		Test.TestEqual(TEXT("Each set was looked for, or none without the target list"), NumLookedFor, bSelects ? NumSets : 0);
		return Microseconds;
	}

	/**
	 * Times the re-score of an agent that walks to a plant and has a more expensive way to the same goal.
	 * Makes a warm-up call and then 5 repetitions of 1000, and returns the fastest one, in microseconds.
	 * NumOthers more actions would reach the goal from a fact that is never true.
	 * bWide adds seven cheap actions: one per part, and one that needs the six parts and that same fact.
	 * The search then tries every set of parts before it finds the plan.
	 * bCanLeave sets whether the agent can leave its walk for a cheaper plan.
	 */
	double MeasureWalkingRescore(FAutomationTestBase& Test, const int32 NumOthers, const bool bWide, const bool bCanLeave)
	{
		constexpr int32 Repetitions = 5;
		constexpr int32 CallsPerRepetition = 1000;
		constexpr float FrameSeconds = 0.1f;

		FEcoTargetList Targets;
		Targets.Add({ .Kind = TAG_AgentBenchmark_Plant.GetTag(), .Location = FVector(1000.0, 0.0, 0.0) });
		Targets.Add({ .Kind = TAG_AgentBenchmark_Water.GetTag(), .Location = FVector(0.0, 1500.0, 0.0) });
		const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
		Legs->Location = FVector::ZeroVector;

		FEcoTestActionCalls Calls;
		FEcoAgentState Agent;
		const auto AddAction = [&Agent](const FEcoTestAction& Action)
		{
			Agent.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
		};
		const auto AddWay = [&](const FGameplayTag Kind, const FGameplayTag AtTarget)
		{
			FEcoTestAction Walk;
			Walk.Calls = &Calls;
			Walk.TicksToFinish = TNumericLimits<int32>::Max();
			Walk.TargetKinds = FGameplayTagContainer(Kind);
			Walk.EffectsTrue.AddTag(AtTarget);
			Walk.bAcceptsNewTarget = bCanLeave;
			Walk.ExtraCost = [](const FEcoActionCostContext& Context) { return static_cast<float>(0.001 * Context.TargetDistance); };
			AddAction(Walk);

			FEcoTestAction Eat;
			Eat.Calls = &Calls;
			Eat.TargetKinds = FGameplayTagContainer(Kind);
			Eat.PreconditionsTrue.AddTag(AtTarget);
			Eat.EffectsTrue.AddTag(TAG_AgentBenchmark_Fed);
			AddAction(Eat);
		};
		AddWay(TAG_AgentBenchmark_Plant, TAG_AgentBenchmark_AtPlant);
		AddWay(TAG_AgentBenchmark_Water, TAG_AgentBenchmark_AtWater);
		for (int32 Index = 0; Index < NumOthers; ++Index)
		{
			FEcoTestAction Other;
			Other.Calls = &Calls;
			Other.PreconditionsTrue.AddTag(TAG_AgentBenchmark_Never);
			Other.EffectsTrue.AddTag(TAG_AgentBenchmark_Fed);
			AddAction(Other);
		}

		if (bWide)
		{
			FEcoTestAction Assemble;
			Assemble.Calls = &Calls;
			Assemble.Cost = 0.1f;
			Assemble.PreconditionsTrue.AddTag(TAG_AgentBenchmark_Never);
			Assemble.EffectsTrue.AddTag(TAG_AgentBenchmark_Fed);
			for (const FGameplayTag Part : { TAG_AgentBenchmark_Part1.GetTag(), TAG_AgentBenchmark_Part2.GetTag(), TAG_AgentBenchmark_Part3.GetTag(),
				TAG_AgentBenchmark_Part4.GetTag(), TAG_AgentBenchmark_Part5.GetTag(), TAG_AgentBenchmark_Part6.GetTag() })
			{
				Assemble.PreconditionsTrue.AddTag(Part);
				FEcoTestAction MakePart;
				MakePart.Calls = &Calls;
				MakePart.Cost = 0.1f;
				MakePart.EffectsTrue.AddTag(Part);
				AddAction(MakePart);
			}

			AddAction(Assemble);
		}

		FEcoGoalDefinition Goal;
		Goal.RequiredFacts.AddTag(TAG_AgentBenchmark_Fed);
		Agent.Definitions.Goals = { Goal };
		Agent.Planning.Build(Agent.Definitions);
		Agent.Locomotion = Legs.Get();
		Agent.Location = Legs->Location;

		FEcoPlanScratch Scratch;
		const auto Rescore = [&]()
		{
			EcoAgentUpdate::Tick(Agent, Scratch, Agent.NextEvaluationTime, FrameSeconds, nullptr, &Targets);
		};
		Rescore();
		Rescore();

		double MinMicroseconds = TNumericLimits<double>::Max();
		double MaxMicroseconds = 0.0;
		for (int32 Repetition = 0; Repetition < Repetitions; ++Repetition)
		{
			const double StartSeconds = FPlatformTime::Seconds();
			for (int32 Call = 0; Call < CallsPerRepetition; ++Call)
			{
				Rescore();
			}

			const double Microseconds = (FPlatformTime::Seconds() - StartSeconds) * 1.0e6 / CallsPerRepetition;
			MinMicroseconds = FMath::Min(MinMicroseconds, Microseconds);
			MaxMicroseconds = FMath::Max(MaxMicroseconds, Microseconds);
		}

		Test.TestTrue(TEXT("It walked to the plant all along"), Calls.Starts == 1 && Calls.Ends == 0 && Agent.RunningPlan.Cursor.GetCurrentAction() == 0);
		Test.AddInfo(FString::Printf(TEXT("EcoBenchmark CheaperPlan: %d actions, %s, %.4g to %.4g us per re-score, %d nodes in the last search"),
			Agent.Definitions.Actions.Num(), bCanLeave ? TEXT("compared with the other way") : TEXT("not compared"), MinMicroseconds, MaxMicroseconds, Scratch.GetNodesUsed()));
		return MinMicroseconds;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentBenchmark_CheaperPlan, EcoSimTests::FTestBase, "EcoSim.Benchmark.Agent.CheaperPlan", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

bool FEcoAgentBenchmark_CheaperPlan::RunTest(const FString& Parameters)
{
	struct FCase
	{
		int32 NumOthers;
		bool bWide;
	};
	for (const FCase& Case : { FCase{ 6, false }, FCase{ 46, false }, FCase{ 39, true } })
	{
		const double Without = MeasureWalkingRescore(*this, Case.NumOthers, Case.bWide, false);
		const double With = MeasureWalkingRescore(*this, Case.NumOthers, Case.bWide, true);
		AddInfo(FString::Printf(TEXT("EcoBenchmark CheaperPlan: the comparison adds %.4g us to a re-score"), With - Without));
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentBenchmark_TargetSelection, EcoSimTests::FTestBase, "EcoSim.Benchmark.Agent.TargetSelection", EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FEcoAgentBenchmark_TargetSelection::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UEcoNavMeshLocomotionComponent* const Legs = EcoSimTests::SpawnWalker(*NavWorld.TestWorld.World, FVector(0.0, 0.0, 100.0));
	const FVector Near(300.0, 0.0, 0.0);
	const FVector Far(1700.0, 1000.0, 0.0);
	TestTrue(TEXT("Both points are within reach"), Legs->CanReach(Near).Result == EEcoReach::Reachable && Legs->CanReach(Far).Result == EEcoReach::Reachable);
	AddInfo(FString::Printf(TEXT("EcoBenchmark TargetSelection: one reach test %.4g us near, %.4g us far; one arrival test %.4g us"),
		MeasureFastest([&] { Legs->CanReach(Near); }), MeasureFastest([&] { Legs->CanReach(Far); }), MeasureFastest([&] { Legs->IsAt(Near); })));

	struct FCase
	{
		int32 NumSets;
		int32 NumTargets;
	};
	for (const FCase& Case : { FCase{ 2, 20 }, FCase{ 2, 200 }, FCase{ 4, 20 }, FCase{ 4, 200 }, FCase{ 4, 1000 } })
	{
		const double Without = MeasureLookingRescore(*this, *Legs, Case.NumSets, Case.NumTargets, false);
		const double With = MeasureLookingRescore(*this, *Legs, Case.NumSets, Case.NumTargets, true);
		AddInfo(FString::Printf(TEXT("EcoBenchmark TargetSelection: %d sets, %d targets: a re-score that looks for every set takes %.4g us, %.4g us without selecting targets"),
			Case.NumSets, Case.NumTargets, With, Without));
	}

	return true;
}

#endif
