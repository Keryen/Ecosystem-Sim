// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "EcoAction.h"
#include "Locomotion/EcoMoveTypes.h"
#include "Templates/SubclassOf.h"
#include "EcoAction_Wander.generated.h"

class UGameplayEffect;

/** What one agent's Wander remembers while it runs. */
USTRUCT()
struct ECOSIM_API FEcoWanderInstanceData
{
	GENERATED_BODY()

	/** The latest move it ordered; default before the first. */
	FEcoMoveId MoveId;

	/** The Move Effect applied to the agent; names no effect while it stands still. */
	FActiveGameplayEffectHandle MoveEffectHandle;

	/** True while it rests between moves, until PauseEndTime. */
	bool bPausing = false;

	/** Simulation time the current pause ends. */
	double PauseEndTime = 0.0;

	/** Point queries and moves that failed since the last arrival. */
	int32 FailuresInRow = 0;
};

/**
 * Walks to a random point nearby, pauses, and repeats. Never succeeds, so the agent wanders until a better
 * goal takes over: give it to a fallback goal, listing a fact that goal requires in its Effects True.
 * When no point is found, or a move finds no path or gets stuck, it pauses and tries another point;
 * three of those in a row without an arrival fail it. Any other failure fails it at once.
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
	 * How far from where the agent stands each point may be, measured flat. Points the agent would reach without
	 * a step are never picked, so a radius within its arrival distance (its locomotion's Default Acceptance Radius,
	 * plus 1.1 times its capsule radius with Use Agent Radius on) finds none, and the log says so; one just above
	 * it almost never finds one, and small radii also often miss on large open ground (below about 300 cm).
	 * Each time no point is found counts as a failure.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Wander", meta = (ClampMin = "0", Units = "Centimeters"))
	float Radius = 1000.f;

	/**
	 * A Gameplay Effect the agent has from the start of a walk until the walk ends, also while something
	 * that locked the agent's movement pauses it; none if empty.
	 * Its granted tags tell other systems, such as the animation, that the agent is walking and how. Set its
	 * Duration Policy to Infinite, so that it lasts as long as the walk; the log warns otherwise. If other systems
	 * apply the same effect, give it no stack limit: at the limit this walk adds no stack,
	 * but still removes one when it ends.
	 * The agent needs an Ability System Component when it begins play; without one the log warns.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Wander")
	TSubclassOf<UGameplayEffect> MoveEffect;

	/**
	 * Shortest rest, in simulation seconds, after each point and before each new try when a point could not be found or
	 * reached. Each rest is random between Min Pause and Max Pause; keep Min Pause at or below Max Pause.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Wander", meta = (ClampMin = "0", Units = "Seconds"))
	float MinPause = 1.f;

	/** Longest rest, in simulation seconds, after each point and before each new try. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Wander", meta = (ClampMin = "0", Units = "Seconds"))
	float MaxPause = 3.f;
};
