// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoAgentState.h"
#include "EcoAgentUpdate.h"
#include "EcoFakeLocomotion.h"
#include "EcoPlanTypes.h"
#include "EcoTestAction.h"
#include "NativeGameplayTags.h"
#include "Targets/EcoTargetList.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Tags of the target tests, defined in EcoTargetTests.cpp. */
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_Plant);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_Clover);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_Water);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_Stone);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_Wanted);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_Never);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_Fed);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_Hidden);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_KnowsFood);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_Rested);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_TargetTest_Washed);

/** Helpers shared by the target tests; one that a single file uses stays in that file. */
namespace EcoSimTests
{
	/** An agent standing at the origin, for the selector tests. */
	inline TStrongObjectPtr<UEcoFakeLocomotion> MakeCreatureAtOrigin()
	{
		TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
		Legs->Location = FVector::ZeroVector;
		return Legs;
	}

	/** The selector tests' Sense Range, in centimetres. */
	inline constexpr float TestRange = 2000.f;

	/**
	 * Adds a goal that can use every action already in Definitions but never has a plan,
	 * so each re-score looks for the targets of them all and nothing runs.
	 */
	inline void GiveGoalWithoutPlan(FEcoAgentDefinitions& Definitions)
	{
		Definitions.Goals.AddDefaulted_GetRef().RequiredFacts.AddTag(TAG_TargetTest_Wanted);
		for (TInstancedStruct<FEcoAction>& Action : Definitions.Actions)
		{
			Action.GetMutable().PreconditionsTrue.AddTag(TAG_TargetTest_Never);
			Action.GetMutable().EffectsTrue.AddTag(TAG_TargetTest_Wanted);
		}
	}

	/**
	 * An agent with one test action per kind, built for planning; an empty kind gives an action with no target.
	 * Each re-score looks for every kind and nothing runs, as GiveGoalWithoutPlan.
	 */
	inline FEcoAgentState MakeCreatureWithKinds(const TArray<FGameplayTag>& Kinds)
	{
		FEcoAgentState State;
		for (const FGameplayTag& Kind : Kinds)
		{
			FEcoTestAction Action;
			Action.TargetKinds = FGameplayTagContainer(Kind);
			State.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
		}

		GiveGoalWithoutPlan(State.Definitions);
		State.Planning.Build(State.Definitions);
		return State;
	}

	/** Simulation seconds between two frames in the agent tests. */
	inline constexpr float TargetTestFrame = 0.1f;

	/** An action that makes Fact true after TicksToFinish ticks, working on a plant if bOnPlant. */
	inline FEcoTestAction MakeActionFor(FEcoTestActionCalls& Calls, const FGameplayTag Fact, const int32 TicksToFinish, const bool bOnPlant)
	{
		FEcoTestAction Action;
		Action.Calls = &Calls;
		Action.TicksToFinish = TicksToFinish;
		Action.EffectsTrue.AddTag(Fact);
		if (bOnPlant)
		{
			Action.TargetKinds = FGameplayTagContainer(TAG_TargetTest_Plant.GetTag());
		}

		return Action;
	}

	/** Puts the agent and its fake locomotion, which answers whether it is at a place, at Location. */
	inline void MoveAgent(FEcoAgentState& State, UEcoFakeLocomotion& Legs, const FVector& Location)
	{
		State.Location = Location;
		Legs.Location = Location;
	}

	/** An agent where Legs is, moved by it, with Actions and one goal per fact in GoalFacts, with no need. */
	inline FEcoAgentState MakePlanningCreature(UEcoFakeLocomotion& Legs, const TArray<FEcoTestAction>& Actions, const TArray<FGameplayTag>& GoalFacts)
	{
		FEcoAgentState Rabbit;
		for (const FEcoTestAction& Action : Actions)
		{
			Rabbit.Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Action));
		}

		for (const FGameplayTag Fact : GoalFacts)
		{
			Rabbit.Definitions.Goals.AddDefaulted_GetRef().RequiredFacts.AddTag(Fact);
		}

		Rabbit.Planning.Build(Rabbit.Definitions);
		Rabbit.Locomotion = &Legs;
		Rabbit.Location = Legs.Location;
		return Rabbit;
	}

	/** Eats a plant for 10 ticks, where the plant is. */
	inline FEcoTestAction MakeEatAtFood(FEcoTestActionCalls& Calls)
	{
		FEcoTestAction Eat = MakeActionFor(Calls, TAG_TargetTest_Fed, 10, true);
		Eat.bWorksFromAfar = false;
		return Eat;
	}

	/** The fact that says the agent is at its target, of an agent with one set of target kinds something is done at. */
	inline FEcoFactId GetOnlyArrivalFact(const FEcoAgentState& State)
	{
		return State.Planning.ArrivalFacts.Num() == 1 ? State.Planning.ArrivalFacts[0].Fact : INDEX_NONE;
	}

	/** Updates the agent every 0.1 s from frame First up to but not including frame Last. */
	inline void RunTargetFrames(FEcoAgentState& State, const FEcoTargetList& Targets, const int32 First, const int32 Last)
	{
		FEcoPlanScratch Scratch;
		for (int32 Frame = First; Frame < Last; ++Frame)
		{
			EcoAgentUpdate::Tick(State, Scratch, Frame * 0.1, TargetTestFrame, nullptr, &Targets);
		}
	}

	/** A plant at Location. */
	inline FEcoTarget MakePlantAt(const FVector& Location)
	{
		return { .Kind = TAG_TargetTest_Plant.GetTag(), .Location = Location };
	}

	/** A long walk to a plant that accepts a new one, ranks plants by 1 / distance and makes KnowsFood true. */
	inline FEcoTestAction MakeLongWalk(FEcoTestActionCalls& Calls)
	{
		FEcoTestAction Walk = MakeActionFor(Calls, TAG_TargetTest_KnowsFood, 1000, true);
		Walk.bAcceptsNewTarget = true;
		Walk.TargetPriority = [](const FEcoTargetPriorityContext& Context) { return static_cast<float>(1.0 / Context.Distance); };
		return Walk;
	}

	/** Runs one update at the time of the agent's next re-score. */
	inline void RunRescore(FEcoAgentState& State, const FEcoTargetList& Targets)
	{
		FEcoPlanScratch Scratch;
		EcoAgentUpdate::Tick(State, Scratch, State.NextEvaluationTime, TargetTestFrame, nullptr, &Targets);
	}

	/** The target the agent's plan holds for the set of target kinds at Set; a default handle with none. */
	inline FEcoTargetHandle GetHeldTarget(const FEcoAgentState& State, const int32 Set)
	{
		return State.RunningPlan.TargetHandles.IsValidIndex(Set) ? State.RunningPlan.TargetHandles[Set] : FEcoTargetHandle();
	}

	/** An agent whose heavy first goal needs one of Ways, and whose fallback goal has an action that never ends. */
	inline FEcoAgentState MakeAgentWithFallback(UEcoFakeLocomotion& Legs, const TArray<FEcoTestAction>& Ways, FEcoTestActionCalls& Fallback)
	{
		TArray<FEcoTestAction> Actions = Ways;
		Actions.Add(MakeActionFor(Fallback, TAG_TargetTest_Fed, 1000000, false));
		FEcoAgentState Agent = MakePlanningCreature(Legs, Actions, { TAG_TargetTest_KnowsFood, TAG_TargetTest_Fed });
		Agent.Definitions.Goals[0].Weight = 10.f;
		Agent.Definitions.Goals[1].Weight = 0.2f;
		return Agent;
	}

	/** A long walk to a target of Kind that feeds the agent there. Costs 1, plus 1 for each 10 m to the target. */
	inline FEcoTestAction MakeWayTo(FEcoTestActionCalls& Calls, const FGameplayTag Kind)
	{
		FEcoTestAction Way = MakeActionFor(Calls, TAG_TargetTest_Fed, 1000, false);
		Way.TargetKinds = FGameplayTagContainer(Kind);
		Way.bAcceptsNewTarget = true;
		Way.ExtraCost = [](const FEcoActionCostContext& Context) { return static_cast<float>(0.001 * Context.TargetDistance); };
		return Way;
	}

	/** A pond at Location. */
	inline FEcoTarget MakePondAt(const FVector& Location)
	{
		return { .Kind = TAG_TargetTest_Water.GetTag(), .Location = Location };
	}

	/** A way to Kind that ends with the agent at its target, instead of feeding it. */
	inline FEcoTestAction MakeWalkTo(FEcoTestActionCalls& Calls, const FGameplayTag Kind)
	{
		FEcoTestAction Walk = MakeWayTo(Calls, Kind);
		Walk.EffectsTrue.Reset();
		Walk.bGoesToTarget = true;
		return Walk;
	}

	/** An action that makes Fact true, works on a target of Kind and never ends. */
	inline FEcoTestAction MakeUseOf(FEcoTestActionCalls& Calls, const FGameplayTag Kind, const FGameplayTag Fact)
	{
		FEcoTestAction Use = MakeActionFor(Calls, Fact, 1000000, false);
		Use.TargetKinds = FGameplayTagContainer(Kind);
		return Use;
	}

	/** How the agent's last selection ended for the set at Set. */
	inline EEcoTargetSelectionOutcome GetOutcome(const FEcoAgentState& State, const int32 Set)
	{
		return State.TargetSelections[Set].Outcome;
	}
}

#endif
