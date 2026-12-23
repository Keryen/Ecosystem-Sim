// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoAgentStore.h"
#include "EcoPlanTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Targets/EcoTargetList.h"
#include "EcoSimSubsystem.generated.h"

/**
 * Owns the ecological state of one game world: every agent's data, kept apart from the actors that show it.
 * Updates every agent once per frame: its needs' facts, its running action, and its goals and plan when its
 * re-score is due. Actors never tick for the simulation.
 */
UCLASS()
class ECOSIM_API UEcoSimSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Adds an agent of the given kind, its needs starting now and its first goal re-score staggered,
	 * and returns its handle. Added during the subsystem's tick or a removal, the agent exists only once that ends.
	 * While an agent removed during its own action call waits to be freed, an add outside the tick waits too,
	 * until the next tick or RemoveAgent after that call returns; its handle finds nothing until then.
	 * Locomotion is what moves the agent, a component on its actor; an agent that never moves has none.
	 * ASC is its actor's Ability System Component, which its actions apply effects to; none if it uses no GAS.
	 * Actor is the one that shows the agent, whose location the agent takes at each update; without one, the location
	 * is what the caller sets in the agent's state, and an agent with none selects no targets.
	 * A locomotion that is an actor component, without Actor, raises a warning and an ensure; the agent is still added.
	 */
	FEcoAgentHandle AddAgent(const FEcoAgentDefinitions& Definitions, IEcoLocomotion* const Locomotion = nullptr, UAbilitySystemComponent* const ASC = nullptr, const AActor* const Actor = nullptr);

	/**
	 * Removes the agent, first ending its running action as aborted so the action can release what it holds.
	 * Returns true if the handle named a living agent when the call began, or an agent whose add still waits
	 * (added during the current tick or removal, or while a removed agent waits to be freed), which it cancels;
	 * false otherwise. Safe during and outside the subsystem's tick, even from the agent's own action.
	 */
	bool RemoveAgent(const FEcoAgentHandle Handle);

	/**
	 * The agent's state, or nullptr if the handle finds nothing. The pointer can die at the next
	 * AddAgent outside the subsystem's tick, and when the tick or an outermost RemoveAgent returns,
	 * as agents added meanwhile join then. Keep handles, not pointers.
	 */
	FEcoAgentState* FindAgent(const FEcoAgentHandle Handle);
	const FEcoAgentState* FindAgent(const FEcoAgentHandle Handle) const;

	/** Adds something agents can go to and use, and returns its handle. */
	FEcoTargetHandle AddTarget(const FEcoTarget& Target);

	/**
	 * Removes the target; true if the handle named one. Agents choosing targets from then on no longer see it,
	 * and one whose running action works on it ends its plan at its next update and chooses again.
	 */
	bool RemoveTarget(const FEcoTargetHandle& Handle);

	/** Moves the target to Location; true if the handle named one. Targets never follow their actors on their own. */
	bool SetTargetLocation(const FEcoTargetHandle& Handle, const FVector& Location);

	/**
	 * The target, or nullptr if the handle finds nothing. The pointer can die at the next AddTarget,
	 * and when that target is removed: keep handles, not pointers.
	 */
	const FEcoTarget* FindTarget(const FEcoTargetHandle& Handle) const;

#if WITH_ECOSIM_DEBUG
	/** Every target in this world, read-only, for the debug tools. */
	const FEcoTargetList& GetTargets() const;
#endif

	/**
	 * The simulation's current time in seconds. For now the world's game time, which pauses with the game and follows
	 * time dilation; the one place to change if the simulation gets its own clock.
	 */
	double GetTimeSeconds() const;

	/** Updates every agent for this frame. */
	virtual void Tick(const float DeltaTime) override;

	/**
	 * Reports every agent's objects to the garbage collector, so the assets its definitions and running action refer
	 * to stay loaded while it lives, even with no actor. Actors are not kept alive this way: refer to them weakly.
	 */
	static void AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector);

	/** Stat for profiling the subsystem's tick. */
	virtual TStatId GetStatId() const override;

protected:
	/** Only game and PIE worlds simulate; editor and preview worlds get no subsystem. */
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Every agent in this world. */
	FEcoAgentStore Agents;

	/** Everything agents can go to and use in this world. */
	FEcoTargetList Targets;

	/** The planner's reusable memory, shared by every agent, since they plan one at a time. */
	FEcoPlanScratch PlanScratch;
};
