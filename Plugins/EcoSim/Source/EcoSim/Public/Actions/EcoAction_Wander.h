// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "EcoAction.h"
#include "Locomotion/EcoMoveTypes.h"
#include "Templates/SubclassOf.h"
#include "EcoAction_Wander.generated.h"

class UGameplayEffect;

/** What Wander keeps for one agent while it runs. */
USTRUCT()
struct ECOSIM_API FEcoWanderInstanceData
{
	GENERATED_BODY()

	/** The latest move it ordered; default before the first. */
	FEcoMoveId MoveId;

	/** The Move Effect applied to the agent. Names no effect while the agent stands still. */
	FActiveGameplayEffectHandle MoveEffectHandle;

	/** True while the agent rests between moves, until PauseEndTime. */
	bool bPausing = false;

	/** Simulation time when the current rest ends. */
	double PauseEndTime = 0.0;

	/** How many points could not be found or reached since the last arrival. */
	int32 FailuresInRow = 0;
};

/**
 * Walks to a random point nearby, rests, and repeats. It never succeeds, so the agent wanders
 * until a better goal takes over. Give it to a fallback goal, with a fact that the goal requires in its Effects True.
 * If it finds no point, or a move finds no path or gets stuck, it rests and tries another point.
 * Three of those in a row without an arrival make it fail. Any other failure does so at once.
 * If something else stopped the move, the action is interrupted instead, which is not a failure.
 */
USTRUCT(meta = (DisplayName = "Wander"))
struct ECOSIM_API FEcoAction_Wander : public FEcoAction
{
	GENERATED_BODY()

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual FEcoActionResult Start(FEcoActionContext& Context) const override;
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;
	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const override;

	/** The action fails after this many points in a row that it could not find or reach. */
	static constexpr int32 MaxFailuresInRow = 3;

	/**
	 * How far each point can be from where the agent stands, in centimetres, measured flat.
	 * The agent never picks a point where it already counts as arrived.
	 * That distance is its locomotion's Default Acceptance Radius,
	 * plus 1.1 times the agent's capsule radius if Use Agent Radius is on.
	 * A radius within it finds no point, and the log says so. A radius just above it almost never finds one.
	 * A small radius, below about 300 cm, also misses often on large open ground.
	 * Each time no point is found counts as a failure.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Wander", meta = (ClampMin = "0", Units = "Centimeters"))
	float Radius = 1000.f;

	/**
	 * A Gameplay Effect that the agent has from the start of a walk until it ends,
	 * also while something that locked its movement pauses it. Leave it empty for none.
	 * Its granted tags tell other systems that the agent is walking and how.
	 * Set its Duration Policy to Infinite, so that it lasts as long as the walk;
	 * the log warns otherwise. If other systems apply the same effect, give it no stack limit:
	 * at the limit, this walk adds no stack but still removes one when it ends.
	 * The agent needs an Ability System Component when it begins play; without one, the log warns.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Wander")
	TSubclassOf<UGameplayEffect> MoveEffect;

	/**
	 * Shortest rest after each point, and before each new try when a point could not be found or reached, in seconds
	 * of simulation time. Each rest is random between Min Pause and Max Pause, so keep Min Pause at or below Max Pause.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Wander", meta = (ClampMin = "0", Units = "Seconds"))
	float MinPause = 1.f;

	/** Longest rest after each point and before each new try, in seconds of simulation time. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Wander", meta = (ClampMin = "0", Units = "Seconds"))
	float MaxPause = 3.f;
};
