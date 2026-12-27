// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoAgentHandle.h"
#include "EcoAgentState.h"
#include "Misc/CoreMiscDefines.h"
#include "Templates/Function.h"

class AActor;
class FReferenceCollector;
class UAbilitySystemComponent;


/**
 * The state of every agent in a world, in slots. An agent added outside a hold reuses a free slot.
 * One added during a hold always takes a new slot.
 * The world subsystem owns it, but it works without a world.
 * Actions can add or remove agents while they run. During a hold (HoldChanges, ForEach or EcoAgentUpdate::Remove),
 * those changes wait until the outermost hold ends, so no agent moves in memory under a running action.
 * The functions that run actions refuse to work on a stored agent outside a hold (FEcoAgentState::RefuseOutsideHold).
 * It cannot be copied or moved, as each agent's state points back to it.
 */
struct ECOSIM_API FEcoAgentStore
{
	FEcoAgentStore() = default;
	UE_NONCOPYABLE(FEcoAgentStore)

	/**
	 * Adds an agent and returns its handle. Its needs start at Now, and its slot decides the
	 * delay of its first goal re-score, so that agents added together do not all re-score at once.
	 * During a hold, the agent is only created when the outermost hold ends, and its handle finds nothing until then.
	 * Locomotion moves the agent, ASC is its actor's Ability System Component, and Actor shows the agent
	 * and gives it its location. Leave out those the agent does not have; without Actor, its location is unset.
	 * Definitions is a copy, so another agent's own can be passed.
	 */
	FEcoAgentHandle Add(FEcoAgentDefinitions Definitions, const double Now, IEcoLocomotion* const Locomotion = nullptr, UAbilitySystemComponent* const ASC = nullptr, const AActor* const Actor = nullptr);

	/**
	 * Removes the agent. Returns true if this call removed it. Its slot is reused by a later Add outside a hold.
	 * During a hold, the agent is no longer found, counted or visited, but its state stays in place until the outermost
	 * hold ends, so an action still running on it is safe. If the agent was still waiting to be added, it never is.
	 * This does not end the agent's running action. Use EcoAgentUpdate::Remove, which does.
	 */
	bool Remove(const FEcoAgentHandle Handle);

	/**
	 * Returns the agent's state, or nullptr if the handle names no agent.
	 * Keep the handle, not the pointer: the pointer is valid
	 * until the next Add outside a hold, or until the outermost hold ends.
	 */
	FEcoAgentState* Find(const FEcoAgentHandle Handle);
	const FEcoAgentState* Find(const FEcoAgentHandle Handle) const;

	/** Returns the number of agents in the store, without those waiting to be added or removed. */
	int32 Num() const;

	/**
	 * Runs Body during a hold: the agents that Body adds or removes wait until the outermost hold ends,
	 * so none moves in memory under a running action. Holds can be nested.
	 */
	void HoldChanges(const TFunctionRef<void()> Body);

	/** True during a hold. */
	bool AreChangesHeld() const
	{
		return HoldDepth > 0;
	}

	/**
	 * Calls Visit on every agent in slot order, during a hold.
	 * It must not be called inside another hold: it then logs a warning, raises an ensure and does nothing.
	 */
	void ForEach(const TFunctionRef<void(FEcoAgentState&)> Visit);

	/**
	 * Reports the objects that every agent refers to, so the garbage collector keeps them.
	 * That includes agents waiting to be added or removed.
	 */
	void AddReferencedObjects(FReferenceCollector& Collector);

private:
	/** One place in the store. */
	struct FSlot
	{
		/** The agent's state; empty while the slot is free. */
		FEcoAgentState State;

		/** Goes up at every removal, so that old handles to this slot stop matching. */
		uint32 Generation = 1;

		/** True while an agent is in the slot. */
		bool bInUse = false;

		/** True if the agent was removed during a hold and is not freed yet. It is no longer found or visited. */
		bool bRemoving = false;
	};

	/** An agent added during a hold. It is created when the outermost hold ends. */
	struct FPendingAdd
	{
		/** The slot it will use, at the end of the array. */
		int32 Index = INDEX_NONE;

		/** What kind of agent it is. */
		FEcoAgentDefinitions Definitions;

		/** Simulation time when it was added. */
		double Now = 0.0;

		/** What moves it, if anything. */
		TWeakInterfacePtr<IEcoLocomotion> Locomotion;

		/** Its actor's Ability System Component, if any. */
		TWeakObjectPtr<UAbilitySystemComponent> ASC;

		/** The actor that shows it, if any. */
		TWeakObjectPtr<const AActor> Actor;

		/** True if it was removed while it was waiting. */
		bool bCancelled = false;
	};

	/** Puts an agent in the slot at Index. Its needs and the delay of its first goal re-score start at Now. */
	void Occupy(const int32 Index, FEcoAgentDefinitions InDefinitions, const double Now, const TWeakInterfacePtr<IEcoLocomotion>& Locomotion, const TWeakObjectPtr<UAbilitySystemComponent>& ASC, const TWeakObjectPtr<const AActor>& Actor);

	/** Empties a slot and makes it free. Handles to its agent stop matching. */
	void Vacate(const int32 Index);

	/** Applies the additions and removals that waited during a hold. */
	void ApplyPending();

	/** Every slot, used or free. The Index of a handle is an index in this array. */
	TArray<FSlot> Slots;

	/** Indices of the free slots. The last one freed is reused first. */
	TArray<int32> FreeSlots;

	/** Agents added during a hold, in the order of the slots they will use. */
	TArray<FPendingAdd> PendingAdds;

	/** Agents removed during a hold. */
	TArray<FEcoAgentHandle> PendingRemovals;

	/** Number of holds running now, one inside another. Changes are applied when it goes back to 0. */
	int32 HoldDepth = 0;
};
