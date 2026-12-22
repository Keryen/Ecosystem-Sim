// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanAction.h"
#include "EcoPlannerTests.h"
#include "EcoPlanSearch.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "HAL/PlatformTime.h"
#include "Math/NumericLimits.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** Benchmarks are slow by design: flagged as performance tests, named outside the fast EcoSim.Planner suite. */
	constexpr EAutomationTestFlags BenchmarkFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter;

	/**
	 * Times Plan on one reused scratch: a warm-up call, then 5 repetitions of 1000 calls.
	 * Logs one "EcoBenchmark" line with 4 significant digits.
	 */
	void MeasurePlan(FAutomationTestBase& Test, const TCHAR* const Label, const FEcoPlanRequest& Request)
	{
		constexpr int32 Repetitions = 5;
		constexpr int32 CallsPerRepetition = 1000;

		FEcoPlanScratch Scratch;
		EcoPlanner::Plan(Request, Scratch);

		double MinMicroseconds = TNumericLimits<double>::Max();
		double MaxMicroseconds = 0.0;
		for (int32 Repetition = 0; Repetition < Repetitions; ++Repetition)
		{
			const double StartSeconds = FPlatformTime::Seconds();
			for (int32 Call = 0; Call < CallsPerRepetition; ++Call)
			{
				EcoPlanner::Plan(Request, Scratch);
			}

			const double Microseconds = (FPlatformTime::Seconds() - StartSeconds) * 1.0e6 / CallsPerRepetition;
			MinMicroseconds = FMath::Min(MinMicroseconds, Microseconds);
			MaxMicroseconds = FMath::Max(MaxMicroseconds, Microseconds);
		}

		Test.AddInfo(FString::Printf(TEXT("EcoBenchmark %s: %d actions, %.4g to %.4g us per plan, %.4g plans per second, %d nodes"),
			Label, Request.Actions.Num(), MinMicroseconds, MaxMicroseconds, 1.0e6 / MinMicroseconds, Scratch.GetNodesUsed()));
	}

	/**
	 * A seeded random domain over facts 0-15: each random action has one effect and 0-2 other preconditions, cost 1-4,
	 * then the chain {15} -> {7} -> {3} -> {0} guarantees a plan from {15} to {0}. NumActions counts the chain.
	 */
	TArray<FEcoPlanAction> MakeBenchmarkActions(const int32 NumActions)
	{
		constexpr int32 ChainLength = 3;
		FRandomStream Stream(1234);

		TArray<FEcoPlanAction> Actions;
		for (int32 Index = 0; Index < NumActions - ChainLength; ++Index)
		{
			FEcoPlanAction Action;
			const FEcoFactId Effect = Stream.RandRange(0, 15);
			Action.EffectsTrue.Add(Effect);
			const int32 NumPreconditions = Stream.RandRange(0, 2);
			for (int32 Precondition = 0; Precondition < NumPreconditions; ++Precondition)
			{
				FEcoFactId Fact = Stream.RandRange(1, 15);
				while (Fact == Effect)
				{
					Fact = Stream.RandRange(1, 15);
				}

				Action.PreconditionsTrue.Add(Fact);
			}

			Action.Cost = static_cast<float>(Stream.RandRange(1, 4));
			Actions.Add(Action);
		}

		Actions.Add({ .PreconditionsTrue = { 15 }, .EffectsTrue = { 7 }, .Cost = 1.f });
		Actions.Add({ .PreconditionsTrue = { 7 }, .EffectsTrue = { 3 }, .Cost = 1.f });
		Actions.Add({ .PreconditionsTrue = { 3 }, .EffectsTrue = { 0 }, .Cost = 1.f });
		return Actions;
	}

	/** Plans the random domain of NumActions from {15} to {0}, checks a plan exists, then measures it. */
	void MeasureRandomDomain(FAutomationTestBase& Test, const TCHAR* const Label, const int32 NumActions)
	{
		const TArray<FEcoPlanAction> Actions = MakeBenchmarkActions(NumActions);
		FEcoWorldState Current;
		Current.Set(15, true);
		const FEcoPlanRequest Request{ Current, FEcoPlanGoal{ { 0 } }, Actions, FEcoPlanBudget() };

		if (Test.TestTrue(TEXT("The random domain has a plan within the default budget"), EcoPlanner::Plan(Request).Status == EEcoPlanSearchStatus::Found))
		{
			MeasurePlan(Test, Label, Request);
		}
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanBenchmark_Actions20, EcoPlannerTests::FTestBase, "EcoSim.Benchmark.Search.Actions20", BenchmarkFlags)

bool FEcoPlanBenchmark_Actions20::RunTest(const FString& Parameters)
{
	MeasureRandomDomain(*this, TEXT("Actions20"), 20);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanBenchmark_Actions50, EcoPlannerTests::FTestBase, "EcoSim.Benchmark.Search.Actions50", BenchmarkFlags)

bool FEcoPlanBenchmark_Actions50::RunTest(const FString& Parameters)
{
	MeasureRandomDomain(*this, TEXT("Actions50"), 50);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanBenchmark_Actions100, EcoPlannerTests::FTestBase, "EcoSim.Benchmark.Search.Actions100", BenchmarkFlags)

bool FEcoPlanBenchmark_Actions100::RunTest(const FString& Parameters)
{
	MeasureRandomDomain(*this, TEXT("Actions100"), 100);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanBenchmark_Scaling, EcoPlannerTests::FTestBase, "EcoSim.Benchmark.Search.Scaling", BenchmarkFlags)

bool FEcoPlanBenchmark_Scaling::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId KnowsWater = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId Hydrated = 2;
	constexpr FEcoActionIndex GoToWaterIndex = 1;
	constexpr FEcoActionIndex DrinkIndex = 2;

	// More dead ends of one kind, the same solution (Jacopin's scaling test).
	for (const int32 NumDeadEnds : { 10, 30, 60 })
	{
		TArray<FEcoPlanAction> Actions = {
			{ .EffectsTrue = { KnowsWater }, .Cost = 5.f },
			{ .PreconditionsTrue = { KnowsWater }, .EffectsTrue = { AtWater }, .Cost = 2.f },
			{ .PreconditionsTrue = { AtWater }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		};
		for (int32 Index = 0; Index < NumDeadEnds; ++Index)
		{
			const FEcoFactId DeadEnd = Hydrated + 1 + Index;
			Actions.Add({ .PreconditionsTrue = { DeadEnd }, .EffectsTrue = { Hydrated }, .Cost = 1.f });
		}

		FEcoWorldState WaterKnown;
		WaterKnown.Set(KnowsWater, true);
		const FEcoPlanRequest Request{ WaterKnown, FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };

		const FEcoPlanResult Result = EcoPlanner::Plan(Request);
		const bool bSameSolution = Result.ActionIndices.Num() == 2 && Result.ActionIndices[0] == GoToWaterIndex && Result.ActionIndices[1] == DrinkIndex;
		if (TestTrue(*FString::Printf(TEXT("With %d dead ends the plan is still GoToWater, Drink"), NumDeadEnds), bSameSolution))
		{
			MeasurePlan(*this, *FString::Printf(TEXT("Scaling%d"), NumDeadEnds), Request);
		}
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanBenchmark_Competition, EcoPlannerTests::FTestBase, "EcoSim.Benchmark.Search.Competition", BenchmarkFlags)

bool FEcoPlanBenchmark_Competition::RunTest(const FString& Parameters)
{
	constexpr int32 NumGoalFacts = 4;
	constexpr int32 ProducersPerFact = 5;

	// Many equal-cost solutions (Jacopin's competition test): any producer of each goal fact will do.
	TArray<FEcoPlanAction> Actions;
	TArray<FEcoFactId> GoalFacts;
	for (FEcoFactId Fact = 0; Fact < NumGoalFacts; ++Fact)
	{
		GoalFacts.Add(Fact);
		for (int32 Producer = 0; Producer < ProducersPerFact; ++Producer)
		{
			Actions.Add({ .EffectsTrue = { Fact }, .Cost = 1.f });
		}
	}

	const FEcoPlanRequest Request{ FEcoWorldState(), FEcoPlanGoal{ GoalFacts }, Actions, FEcoPlanBudget() };

	const FEcoPlanResult Result = EcoPlanner::Plan(Request);
	if (TestTrue(TEXT("A plan is found"), Result.Status == EEcoPlanSearchStatus::Found) && TestEqual(TEXT("One action per goal fact"), Result.TotalCost, 4.f))
	{
		MeasurePlan(*this, TEXT("Competition"), Request);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanBenchmark_Species, EcoPlannerTests::FTestBase, "EcoSim.Benchmark.Search.Species", BenchmarkFlags)

bool FEcoPlanBenchmark_Species::RunTest(const FString& Parameters)
{
	constexpr FEcoFactId AtBurrow = 0;
	constexpr FEcoFactId AtWater = 1;
	constexpr FEcoFactId AtFood = 2;
	constexpr FEcoFactId AtShade = 3;
	constexpr FEcoFactId Outside = 4;
	constexpr FEcoFactId Inside = 5;
	constexpr FEcoFactId KnowsWater = 6;
	constexpr FEcoFactId KnowsFood = 7;
	constexpr FEcoFactId Hydrated = 8;
	constexpr FEcoFactId Fed = 9;
	constexpr FEcoFactId Rested = 10;
	constexpr FEcoFactId Alert = 11;
	constexpr FEcoFactId Groomed = 12;

	// Shaped like a creature: exclusive locations, a burrow to enter and leave, and one action much cheaper than
	// the rest, which weakens the heuristic. Each action that moves makes the other locations false.
	const TArray<FEcoPlanAction> Actions = {
		{ .PreconditionsTrue = { KnowsWater, Outside }, .EffectsTrue = { AtWater }, .EffectsFalse = { AtBurrow, AtFood, AtShade }, .Cost = 5.f },
		{ .PreconditionsTrue = { KnowsFood, Outside }, .EffectsTrue = { AtFood }, .EffectsFalse = { AtBurrow, AtWater, AtShade }, .Cost = 4.f },
		{ .PreconditionsTrue = { Outside }, .EffectsTrue = { AtShade }, .EffectsFalse = { AtBurrow, AtWater, AtFood }, .Cost = 3.f },
		{ .PreconditionsTrue = { Outside }, .EffectsTrue = { AtBurrow }, .EffectsFalse = { AtWater, AtFood, AtShade }, .Cost = 3.f },
		{ .PreconditionsTrue = { AtBurrow, Outside }, .EffectsTrue = { Inside }, .EffectsFalse = { Outside }, .Cost = 1.f },
		{ .PreconditionsTrue = { Inside }, .EffectsTrue = { Outside }, .EffectsFalse = { Inside }, .Cost = 1.f },
		{ .PreconditionsTrue = { Outside }, .EffectsTrue = { KnowsWater }, .Cost = 6.f },
		{ .PreconditionsTrue = { Outside }, .EffectsTrue = { KnowsFood }, .Cost = 6.f },
		{ .PreconditionsTrue = { AtWater, Outside }, .EffectsTrue = { Hydrated }, .Cost = 1.f },
		{ .PreconditionsTrue = { AtFood, Outside }, .EffectsTrue = { Fed }, .Cost = 2.f },
		{ .PreconditionsTrue = { Inside }, .EffectsTrue = { Rested }, .Cost = 3.f },
		{ .PreconditionsTrue = { AtShade, Outside }, .EffectsTrue = { Rested }, .Cost = 5.f },
		{ .PreconditionsTrue = { Outside }, .EffectsTrue = { Alert }, .Cost = 0.5f },
		{ .PreconditionsTrue = { Alert }, .EffectsTrue = { Groomed }, .Cost = 0.5f },
	};
	constexpr FEcoActionIndex GoToWaterIndex = 0;
	FEcoWorldState InBurrow;
	for (const FEcoFactId Fact : { AtBurrow, Inside, KnowsWater, KnowsFood })
	{
		InBurrow.Set(Fact, true);
	}

	const auto Measure = [this](const TCHAR* const Label, const FEcoPlanRequest& Request)
	{
		const FEcoPlanResult Result = EcoPlanner::Plan(Request);
		AddInfo(FString::Printf(TEXT("EcoBenchmark %s: status %d, %d actions in the plan, %d nodes expanded"), Label, static_cast<int32>(Result.Status), Result.ActionIndices.Num(), Result.NodesExpanded));
		MeasurePlan(*this, Label, Request);
		return Result.Status;
	};

	const FEcoPlanRequest OneNeed{ InBurrow, FEcoPlanGoal{ { Hydrated } }, Actions, FEcoPlanBudget() };
	TestTrue(TEXT("One need has a plan"), Measure(TEXT("SpeciesOneNeed"), OneNeed) == EEcoPlanSearchStatus::Found);

	FEcoPlanRequest NoWater = OneNeed;
	TArray<bool> LeftOut;
	LeftOut.Init(false, Actions.Num());
	LeftOut[GoToWaterIndex] = true;
	NoWater.LeftOutActions = LeftOut;
	TestTrue(TEXT("With no water to go to, it has none"), Measure(TEXT("SpeciesNoWater"), NoWater) == EEcoPlanSearchStatus::NoPlan);

	const FEcoPlanRequest TwoNeeds{ InBurrow, FEcoPlanGoal{ { Hydrated, Fed } }, Actions, FEcoPlanBudget() };
	TestTrue(TEXT("Two needs at once have a plan"), Measure(TEXT("SpeciesTwoNeeds"), TwoNeeds) == EEcoPlanSearchStatus::Found);

	const FEcoPlanRequest ThreeNeeds{ InBurrow, FEcoPlanGoal{ { Hydrated, Fed, Rested } }, Actions, FEcoPlanBudget() };
	TestTrue(TEXT("Three needs at once have a plan"), Measure(TEXT("SpeciesThreeNeeds"), ThreeNeeds) == EEcoPlanSearchStatus::Found);

	// Far targets: the four walks, the first actions, cost 8 more. The cheap actions weaken the heuristic more then.
	TArray<float> FarCosts;
	for (FEcoActionIndex Action = 0; Action < Actions.Num(); ++Action)
	{
		FarCosts.Add(Actions[Action].Cost + (Action < 4 ? 8.f : 0.f));
	}

	FEcoPlanRequest ThreeNeedsFar = ThreeNeeds;
	ThreeNeedsFar.Costs = FarCosts;
	TestTrue(TEXT("Three needs with far targets still have a plan within the node limit"), Measure(TEXT("SpeciesThreeNeedsFar"), ThreeNeedsFar) == EEcoPlanSearchStatus::Found);

	FEcoPlanRequest ThreeNeedsNoWater = ThreeNeeds;
	ThreeNeedsNoWater.LeftOutActions = LeftOut;
	TestTrue(TEXT("Three needs with no water to go to have none, however long"), Measure(TEXT("SpeciesThreeNeedsNoWater"), ThreeNeedsNoWater) == EEcoPlanSearchStatus::NoPlan);
	return true;
}

#endif
