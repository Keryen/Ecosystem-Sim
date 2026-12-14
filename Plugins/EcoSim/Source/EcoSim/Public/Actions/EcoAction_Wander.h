// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoAction.h"
#include "GameplayTagContainer.h"
#include "Locomotion/EcoGaitTags.h"
#include "Locomotion/EcoMoveTypes.h"
#include "EcoAction_Wander.generated.h"

/** What one creature's Wander remembers while it runs. */
USTRUCT()
struct ECOSIM_API FEcoWanderInstanceData
{
	GENERATED_BODY()

	/** The latest move it ordered; default before the first. */
	FEcoMoveId Move;

	/** True while it rests between moves, until PauseEndTime. */
	bool bPausing = false;

	/** Simulation time the current pause ends. */
	double PauseEndTime = 0.0;

	/** Point queries and moves that failed since the last arrival. */
	int32 FailuresInRow = 0;
};

/**
 * Walks to a random point nearby, pauses, and repeats. Never succeeds, so the creature wanders until a better goal takes
 * over: give it to a fallback goal, listing a fact that goal requires (such as Fact.Explored) in its Effects True. When
 * no point is found, or a move finds no path or gets stuck, it pauses and tries another point; three of those in a row
 * without an arrival fail it. Any other failure fails it at once.
 */
USTRUCT(meta = (DisplayName = "Wander"))
struct ECOSIM_API FEcoAction_Wander : public FEcoAction
{
	GENERATED_BODY()

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual FEcoActionResult Start(FEcoActionContext& Context) const override;
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;
	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const override;

	/** How many failed points or moves in a row, without an arrival between them, fail the action. */
	static constexpr int32 MaxFailuresInRow = 3;

	/**
	 * How far from where the creature stands each point may be, measured flat. Points the creature would reach without a
	 * step are never picked, so a radius within its arrival distance (its locomotion's Default Acceptance Radius, plus 1.1
	 * times its capsule radius with Use Agent Radius on) finds none, and the log says so; one just above it almost never
	 * finds one, and small radii also often miss on large open ground (below about 300 cm).
	 * Each time no point is found counts as a failure.
	 */
	UPROPERTY(EditAnywhere, Category = "Wander", meta = (ClampMin = "0", Units = "Centimeters"))
	float Radius = 1000.f;

	/** How the creature moves between points; its animation reads it. */
	UPROPERTY(EditAnywhere, Category = "Wander", meta = (Categories = "Gait"))
	FGameplayTag Gait = TAG_Gait_Walk;

	/**
	 * Shortest rest, in simulation seconds, after each point and before each new try when a point could not be found or
	 * reached. Each rest is random between Min Pause and Max Pause; keep Min Pause at or below Max Pause.
	 */
	UPROPERTY(EditAnywhere, Category = "Wander", meta = (ClampMin = "0", Units = "Seconds"))
	float MinPause = 1.f;

	/** Longest rest, in simulation seconds, after each point and before each new try. */
	UPROPERTY(EditAnywhere, Category = "Wander", meta = (ClampMin = "0", Units = "Seconds"))
	float MaxPause = 3.f;
};
