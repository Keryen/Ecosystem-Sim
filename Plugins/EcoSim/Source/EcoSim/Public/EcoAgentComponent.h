// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Components/ActorComponent.h"
#include "EcoAction.h"
#include "EcoAgentStore.h"
#include "EcoGoalDefinition.h"
#include "EcoGoalSelection.h"
#include "EcoNeedDefinition.h"
#include "StructUtils/InstancedStruct.h"
#include "EcoAgentComponent.generated.h"

/**
 * Makes an actor an agent in the ecosystem. Its state lives in the world's EcoSim subsystem, not here, so it
 * outlives the actor; the component only holds the handle. Does not tick. The actor's locomotion and Ability System
 * Component are found when it begins play, so add them before that and keep them while the agent plays.
 */
UCLASS(ClassGroup = "EcoSim", AutoExpandCategories = ("EcoSim|Needs", "EcoSim|Goals", "EcoSim|Actions", "EcoSim|Targets"), meta = (BlueprintSpawnableComponent))
class ECOSIM_API UEcoAgentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEcoAgentComponent();

	/** This agent's handle in the world's EcoSim subsystem; unset before BeginPlay and after EndPlay. */
	const FEcoAgentHandle& GetAgentHandle() const;

	// TODO(Enrique) - moves to the species asset when the species-as-data task (M4) adds it.
	/**
	 * The agent's needs: what each is called, how fast it grows and how urgent it feels.
	 * Read once, when the agent starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Needs")
	TArray<FEcoNeedDefinition> Needs;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * The agent's goals: what each wants, which need drives it and how much it matters.
	 * Read once, when the agent starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goals")
	TArray<FEcoGoalDefinition> Goals;

	// TODO(Enrique) - moves to the species asset with Needs.
	/** How the agent chooses between its goals and how often it re-scores them. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goals")
	FEcoGoalSelectionSettings GoalSelection;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * What the agent can do. Each action's facts tell the planner when it can
	 * run and what it achieves. Read once, when the agent starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Actions")
	TArray<TInstancedStruct<FEcoAction>> Actions;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * Facts that exclude each other. Each tag here names a group, like an enum: the tag is a question, the facts under
	 * it are its answers, and the tag itself is not a fact. Unlike in an enum, all of them can be false.
	 * An action that makes one of the facts under it true also makes the others false, without listing them.
	 * Places need no group: going to one target counts as leaving the others.
	 * Read once, when the agent starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Actions", meta = (Categories = "Fact"))
	FGameplayTagContainer ExclusiveFactGroups;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * Facts that are true when the agent starts playing; every other fact starts false.
	 * A fact that none of the agent's actions or goals mentions is ignored.
	 * A need's satisfied fact starts true on its own when the need starts below its threshold.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Actions", meta = (Categories = "Fact"))
	FGameplayTagContainer StartingFacts;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * How far the agent senses targets, in a straight line in any direction. When it is about to plan a goal, it
	 * chooses, for the Target Kinds of each action that can help, a target closer than this that it can reach.
	 * 0 senses nothing. Read once, when the agent starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Targets", meta = (ClampMin = "0", Units = "Centimeters"))
	float SenseRange = 2000.f;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * Seconds of simulation time the agent remembers what failed and tries it last. An action that failed because of
	 * its target: that target, after any other target and any other way to its goal. An action that failed for any
	 * other reason: the action, after any way to its goal that uses nothing that failed, for every goal and until it
	 * succeeds. A target that failed comes after an action that did.
	 * Keep it longer than trying several targets takes: once a goal has been failing for this long, it is held back
	 * even with something left to try. That time starts again when the goal is met, when another goal takes over
	 * while this one has a way left, when a target it was using is gone, or with the first failure after a hold-back.
	 * 0 forgets a failure at once. Read once, when the agent starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Targets", meta = (ClampMin = "0", Units = "Seconds"))
	float FailureMemorySeconds = 60.f;

protected:
	/** Adds the agent to the world's EcoSim subsystem. */
	virtual void BeginPlay() override;

	/** Removes the agent from the world's EcoSim subsystem. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Set while the agent is in the subsystem. */
	FEcoAgentHandle AgentHandle;
};
