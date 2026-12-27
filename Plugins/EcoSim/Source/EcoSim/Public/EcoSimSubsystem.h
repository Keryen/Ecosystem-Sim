// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoAgentStore.h"
#include "EcoPlanTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Targets/EcoTargetList.h"
#include "EcoSimSubsystem.generated.h"

/**
 * Owns the simulation of one game world: every agent and every target, kept apart from the actors that show them.
 * It updates every agent once per frame (EcoAgentUpdate::Tick), so no actor ticks for the simulation.
 */
UCLASS()
class ECOSIM_API UEcoSimSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Adds an agent and returns its handle. Its needs start now,
	 * and its first goal re-score has a short delay, so that agents added together do not all re-score at once.
	 * If it is added during the subsystem's tick or a removal, the agent exists only once that ends.
	 * Locomotion moves the agent, and ASC is the Ability System Component that its actions apply effects to.
	 * Both belong to its actor. Leave out those the agent does not have.
	 * Actor shows the agent and gives it its location at each update. Without it,
	 * the caller sets the location in the agent's state; an agent with no location selects no targets.
	 * If Locomotion is an actor component and there is no Actor,
	 * it logs a warning and raises an ensure, but still adds the agent.
	 */
	FEcoAgentHandle AddAgent(const FEcoAgentDefinitions& Definitions, IEcoLocomotion* const Locomotion = nullptr, UAbilitySystemComponent* const ASC = nullptr, const AActor* const Actor = nullptr);

	/**
	 * Removes the agent, after ending its running action as aborted so that it can release what it holds.
	 * Returns true if the handle named an agent when the call began, or one waiting to be added.
	 * It can be called at any time, even from the agent's own action.
	 */
	bool RemoveAgent(const FEcoAgentHandle Handle);

	/**
	 * Returns the agent's state, or nullptr if the handle names no agent.
	 * Keep the handle, not the pointer: the pointer can become invalid
	 * when an agent is added outside the subsystem's tick, and when the tick or a removal ends.
	 */
	FEcoAgentState* FindAgent(const FEcoAgentHandle Handle);
	const FEcoAgentState* FindAgent(const FEcoAgentHandle Handle) const;

	/** Adds a target, something agents can go to and use, and returns its handle. */
	FEcoTargetHandle AddTarget(const FEcoTarget& Target);

	/**
	 * Removes the target. Returns true if the handle named one. Agents no longer choose it,
	 * and one whose running action works on it ends its plan at its next update and chooses again.
	 */
	bool RemoveTarget(const FEcoTargetHandle& Handle);

	/** Moves the target to Location. Returns true if the handle named one. A target does not follow its actor. */
	bool SetTargetLocation(const FEcoTargetHandle& Handle, const FVector& Location);

	/**
	 * Returns the target, or nullptr if the handle names none.
	 * Keep the handle, not the pointer: the pointer can become invalid
	 * when a target is added, and when this one is removed.
	 */
	const FEcoTarget* FindTarget(const FEcoTargetHandle& Handle) const;

#if WITH_ECOSIM_DEBUG
	/** Returns every target in this world, for the debug tools. */
	const FEcoTargetList& GetTargets() const;
#endif

	/**
	 * Returns the simulation time in seconds. It is the world's game time, so it stops
	 * while the game is paused and follows time dilation. The whole simulation takes its time from here.
	 */
	double GetTimeSeconds() const;

	/** Updates every agent for this frame. */
	virtual void Tick(const float DeltaTime) override;

	/**
	 * Reports the objects that every agent refers to, so that the garbage collector keeps them while the agent lives,
	 * even with no actor. Actors are not kept alive this way, so refer to them weakly.
	 */
	static void AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector);

	/** Returns the stat to profile the subsystem's tick. */
	virtual TStatId GetStatId() const override;

protected:
	/** True only for game and PIE worlds. Editor and preview worlds have no simulation. */
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Every agent in this world. */
	FEcoAgentStore Agents;

	/** Every target in this world. */
	FEcoTargetList Targets;

	/** The planner's working memory. Every agent uses it, as they plan one at a time. */
	FEcoPlanScratch PlanScratch;
};
