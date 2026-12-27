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
 * Makes its actor an agent. The agent's state lives in the world's EcoSim subsystem,
 * and this component only holds its handle. Does not tick.
 * The actor's locomotion and Ability System Component are found when it begins play,
 * so add them before that and keep them while the agent plays.
 */
UCLASS(ClassGroup = "EcoSim", AutoExpandCategories = ("EcoSim|Needs", "EcoSim|Goals", "EcoSim|Actions", "EcoSim|Targets"), meta = (BlueprintSpawnableComponent))
class ECOSIM_API UEcoAgentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEcoAgentComponent();

	/** Returns the agent's handle in the world's EcoSim subsystem; unset before BeginPlay and after EndPlay. */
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
	 * What the agent can do. The facts of each action tell the planner
	 * when it can run and what it achieves. Read once, when the agent starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Actions")
	TArray<TInstancedStruct<FEcoAction>> Actions;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * Groups of facts of which only one can be true at a time. Each tag here names a group:
	 * the facts under it exclude each other, and the tag itself is not a fact. All the facts of a group can be false.
	 * An action that makes one of them true also makes the others false, without listing them.
	 * Places need no group: going to one target counts as leaving the others. Read once, when the agent starts playing.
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
	 * How far the agent senses targets, in a straight line in any direction. 0 senses nothing.
	 * Before it plans a goal, the agent chooses a target for the Target Kinds of each action that can help:
	 * one closer than this that it can reach. Read once, when the agent starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Targets", meta = (ClampMin = "0", Units = "Centimeters"))
	float SenseRange = 2000.f;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * How long the agent remembers what failed and tries it last, in seconds of simulation time.
	 * If an action failed because of its target, the agent tries
	 * that target after any other target and any other way to its goal.
	 * If an action failed for any other reason, the agent tries it
	 * after any way to a goal that uses nothing that failed. This applies to every goal,
	 * and ends as soon as the action succeeds. A target that failed comes after an action that did.
	 * While the agent follows a plan for a goal, it forgets nothing that goal can use, however long the way takes.
	 * While its locomotion cannot tell what is within reach, a goal that keeps failing is held back after this long.
	 * 0 forgets a failure at once, so every failure holds its goal back. Read once, when the agent starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Targets", meta = (ClampMin = "0", Units = "Seconds"))
	float FailureMemorySeconds = 60.f;

protected:
	/** Adds the agent to the world's EcoSim subsystem. */
	virtual void BeginPlay() override;

	/** Removes the agent from the world's EcoSim subsystem. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** The agent's handle while it is in the subsystem. */
	FEcoAgentHandle AgentHandle;
};
