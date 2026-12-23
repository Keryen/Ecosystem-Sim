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

	/**
	 * Times the re-score of an agent walking to a plant, with a costlier way to the same goal and NumOthers more
	 * actions that would reach the goal from a fact it never has. bCanLeave: whether its walk can be left for a
	 * cheaper plan. A warm-up call, then 5 repetitions of 1000. Returns the fastest repetition, in microseconds.
	 */
	double MeasureWalkingRescore(FAutomationTestBase& Test, const int32 NumOthers, const bool bCanLeave)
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
		Test.AddInfo(FString::Printf(TEXT("EcoBenchmark CheaperPlan: %d actions, %s, %.4g to %.4g us per re-score"),
			Agent.Definitions.Actions.Num(), bCanLeave ? TEXT("compared with a cheaper plan") : TEXT("not compared"), MinMicroseconds, MaxMicroseconds));
		return MinMicroseconds;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAgentBenchmark_CheaperPlan, EcoSimTests::FTestBase, "EcoSim.Benchmark.Agent.CheaperPlan", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

bool FEcoAgentBenchmark_CheaperPlan::RunTest(const FString& Parameters)
{
	for (const int32 NumOthers : { 6, 46 })
	{
		const double Without = MeasureWalkingRescore(*this, NumOthers, false);
		const double With = MeasureWalkingRescore(*this, NumOthers, true);
		AddInfo(FString::Printf(TEXT("EcoBenchmark CheaperPlan: the comparison adds %.4g us to a re-score"), With - Without));
	}

	return true;
}

#endif
