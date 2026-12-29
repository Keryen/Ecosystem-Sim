// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoAgentState.h"
#include "EcoGoalSelection.h"
#include "EcoPlanTypes.h"
#include "EcoTestAction.h"
#include "NativeGameplayTags.h"
#include "Targets/EcoTargetList.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Tags of the plan execution tests, defined in EcoPlanExecutionTests.cpp. */
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ExecutionTest_Plant);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ExecutionTest_Water);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ExecutionTest_Hydrated);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ExecutionTest_Never);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ExecutionTest_Thirsty);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ExecutionTest_Fed);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ExecutionTest_KnowsFood);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ExecutionTest_Hunger);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ExecutionTest_Thirst);

/** Helpers shared by the plan execution tests. A helper that only one file uses stays in that file. */
namespace EcoSimTests
{
	/** Handles of the targets in GetTestTargets, for tests that set the agent's selections themselves. */
	inline const FEcoTargetHandle TestPond{ .Index = 0, .Generation = 1 };
	inline const FEcoTargetHandle TestClover{ .Index = 1, .Generation = 1 };
	inline const FEcoTargetHandle TestNearerClover{ .Index = 2, .Generation = 1 };
	inline const FEcoTargetHandle TestOtherPond{ .Index = 3, .Generation = 1 };

	/** A target list in which each of the handles above names a target. */
	inline const FEcoTargetList& GetTestTargets()
	{
		static const FEcoTargetList Targets = []
		{
			// A new list gives out its handles in order.
			FEcoTargetList List;
			for (const FGameplayTag Kind : { TAG_ExecutionTest_Water.GetTag(), TAG_ExecutionTest_Plant.GetTag(), TAG_ExecutionTest_Plant.GetTag(), TAG_ExecutionTest_Water.GetTag() })
			{
				List.Add({ .Kind = Kind, .Location = FVector::ZeroVector });
			}

			check(List.Find(TestPond) && List.Find(TestOtherPond));
			return List;
		}();
		return Targets;
	}

	/** A test action that finishes after TicksToFinish ticks and records its calls in Calls. With bFails, it fails. */
	inline TInstancedStruct<FEcoAction> MakeTestAction(FEcoTestActionCalls& Calls, const int32 TicksToFinish, const bool bFails = false)
	{
		FEcoTestAction Action;
		Action.TicksToFinish = TicksToFinish;
		Action.bFails = bFails;
		Action.Calls = &Calls;
		// The type must be named: with a non-const argument, Make(Action) would slice it to FEcoAction.
		return TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action);
	}

	/** A goal that requires Fact, with this Weight. It has no need, so its urgency is 1. */
	inline FEcoGoalDefinition MakeGoal(const FGameplayTag Fact, const float Weight)
	{
		FEcoGoalDefinition Goal;
		Goal.RequiredFacts.AddTag(Fact);
		Goal.Weight = Weight;
		return Goal;
	}

	/** A test action that makes Fact true after TicksToFinish ticks. With bFails, it fails instead. */
	inline TInstancedStruct<FEcoAction> MakeActionMaking(FEcoTestActionCalls& Calls, const FGameplayTag Fact, const int32 TicksToFinish, const bool bFails = false)
	{
		TInstancedStruct<FEcoAction> Action = MakeTestAction(Calls, TicksToFinish, bFails);
		Action.GetMutable().EffectsTrue.AddTag(Fact);
		return Action;
	}

	/** An action that makes Fact true and costs Cost. */
	inline TInstancedStruct<FEcoAction> MakeActionCosting(FEcoTestActionCalls& Calls, const FGameplayTag Fact, const float Cost)
	{
		TInstancedStruct<FEcoAction> Action = MakeActionMaking(Calls, Fact, 1);
		Action.GetMutable().Cost = Cost;
		return Action;
	}

	/** An agent with Goals and Actions, whose goals are scored and ranked at time 0. */
	inline FEcoAgentState MakeCreatureChoosingGoal(TArray<FEcoGoalDefinition> Goals, TArray<TInstancedStruct<FEcoAction>> Actions, const FGameplayTagContainer& StartingFacts = FGameplayTagContainer())
	{
		FEcoAgentState Rabbit;
		Rabbit.Definitions.Actions = MoveTemp(Actions);
		Rabbit.Definitions.Goals = MoveTemp(Goals);
		Rabbit.Definitions.StartingFacts = StartingFacts;
		Rabbit.Planning.Build(Rabbit.Definitions);
		Rabbit.TargetSelections.SetNum(Rabbit.Planning.TargetKinds.Num());
		EcoGoals::UpdateIfDue(Rabbit, 0.0);
		return Rabbit;
	}

	/** How planning for Goal ended at the agent's last re-score; unset if it was not planned. */
	inline TOptional<EEcoPlanSearchStatus> GetPlanStatus(const FEcoAgentState& State, const int32 Goal)
	{
		const FEcoGoalScore* const Score = State.LastEvaluation.Ranked.FindByPredicate([Goal](const FEcoGoalScore& Entry) { return Entry.Goal == Goal; });
		return Score ? Score->PlanStatus : TOptional<EEcoPlanSearchStatus>();
	}
}

#endif
