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
 * Makes an actor a creature in the ecosystem. Its state lives in the world's EcoSim subsystem, not here, so it
 * outlives the actor; the component only holds the handle. Does not tick. The actor's locomotion and Ability System
 * Component are found when it begins play, so add them before that and keep them while the creature plays.
 */
UCLASS(ClassGroup = "EcoSim", meta = (BlueprintSpawnableComponent))
class ECOSIM_API UEcoAgentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEcoAgentComponent();

	/** This creature's handle in the world's EcoSim subsystem; unset before BeginPlay and after EndPlay. */
	const FEcoAgentHandle& GetAgentHandle() const;

	// TODO(Enrique) - moves to the species asset when the species-as-data task (M4) adds it.
	/**
	 * The creature's needs: what each is called, how fast it grows and how urgent it feels.
	 * Read once, when the creature starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "Needs")
	TArray<FEcoNeedDefinition> Needs;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * The creature's goals: what each wants, which need drives it and how much it matters.
	 * Read once, when the creature starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "Goals")
	TArray<FEcoGoalDefinition> Goals;

	// TODO(Enrique) - moves to the species asset with Needs.
	/** How the creature chooses between its goals and how often it re-scores them. */
	UPROPERTY(EditAnywhere, Category = "Goals")
	FEcoGoalSelectionSettings GoalSelection;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * What the creature can do. Each action's facts tell the planner when it can
	 * run and what it achieves. Read once, when the creature starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "Actions")
	TArray<TInstancedStruct<FEcoAction>> Actions;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * Facts that exclude each other. Each tag here names a group:
	 * an action that makes one of the facts under it true also makes the others false, without listing them.
	 * Two Arrival Facts are both true while the creature stands at both their targets.
	 * Read once, when the creature starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "Actions", meta = (Categories = "Fact"))
	FGameplayTagContainer ExclusiveFactGroups;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * Facts that are true when the creature starts playing; every other fact starts false.
	 * A fact that none of the creature's actions or goals mentions is ignored.
	 * A need's satisfied fact starts true on its own when the need starts below its threshold.
	 */
	UPROPERTY(EditAnywhere, Category = "Actions", meta = (Categories = "Fact"))
	FGameplayTagContainer StartingFacts;

	// TODO(Enrique) - moves to the species asset with Needs.
	/**
	 * How far the creature senses targets, in a straight line in any direction. At each goal re-score it chooses,
	 * for each action's Target Kinds, the nearest target of those kinds closer than this that it can reach.
	 * 0 senses nothing. Read once, when the creature starts playing.
	 */
	UPROPERTY(EditAnywhere, Category = "Targets", meta = (ClampMin = "0", Units = "Centimeters"))
	float SenseRange = 2000.f;

protected:
	/** Adds the creature to the world's EcoSim subsystem. */
	virtual void BeginPlay() override;

	/** Removes the creature from the world's EcoSim subsystem. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Set while the creature is in the subsystem. */
	FEcoAgentHandle AgentHandle;
};
