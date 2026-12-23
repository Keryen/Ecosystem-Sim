// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "EcoAgentUpdate.h"
#include "EcoFakeLocomotion.h"
#include "EcoPlanSearch.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "HAL/PlatformTime.h"
#include "Math/NumericLimits.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Targets/EcoTargetList.h"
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

	/**
	 * Times the re-score of an agent walking to a plant, with a costlier way to the same goal and NumOthers more
	 * actions that would reach the goal from a fact it never has. bWide: seven more cheap actions, one that needs six
	 * parts and that fact and one per part, so a search tries every set of parts before the plan it finds.
	 * bCanLeave: whether its walk can be left for a cheaper plan.
	 * A warm-up call, then 5 repetitions of 1000. Returns the fastest repetition, in microseconds.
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

#endif
