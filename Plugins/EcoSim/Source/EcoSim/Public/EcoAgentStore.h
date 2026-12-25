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
 * Every agent's state, in slots reused after removal. Owned by the world subsystem; plain data, no world needed.
 * Agents may be added or removed while an action runs: the slot array
 * changes only when the outermost loop (ForEach) or removal (EcoAgentUpdate::Remove) ends, so it never changes under
 * an action call made inside a hold. Outside one, the calls that run actions refuse its agents
 * (FEcoAgentState::RefuseOutsideHold). Never copied or moved, as each agent's state points back to it.
 */
struct ECOSIM_API FEcoAgentStore
{
	FEcoAgentStore() = default;
	UE_NONCOPYABLE(FEcoAgentStore)

	/**
	 * Adds an agent of the given kind, its needs starting at Now and its first goal re-score staggered by its slot,
	 * and returns its handle. Definitions is a copy, so another agent's own may be passed.
	 * While changes are held (during ForEach or a removal) the handle is returned at once but the agent is created
	 * when the outermost hold returns, so the handle finds nothing until then. Locomotion
	 * is what moves the agent and ASC its actor's Ability System Component, both kept in its state,
	 * also when the add waits; an agent that never moves has no Locomotion, and one that uses no GAS no ASC.
	 * Actor is the one that shows the agent, which gives it its location; none leaves the location unset.
	 */
	FEcoAgentHandle Add(FEcoAgentDefinitions Definitions, const double Now, IEcoLocomotion* const Locomotion = nullptr, UAbilitySystemComponent* const ASC = nullptr, const AActor* const Actor = nullptr);

	/**
	 * Removes the agent; true if this call removed it. While changes are held it is no longer found,
	 * counted or visited from then on, but its state stays in place until the outermost hold returns,
	 * so an action still running on it is safe; removing one whose add still waits cancels it.
	 * Its slot is reused by a later Add. Removing it again returns false.
	 * Use EcoAgentUpdate::Remove, which also ends the agent's running action; this never does.
	 */
	bool Remove(const FEcoAgentHandle Handle);

	/**
	 * The agent's state, or nullptr if the handle is default,
	 * out of range or from a removed agent. Valid until the next Add outside a hold,
	 * or until the outermost hold returns; keep the handle, not the pointer, between calls.
	 */
	FEcoAgentState* Find(const FEcoAgentHandle Handle);
	const FEcoAgentState* Find(const FEcoAgentHandle Handle) const;

	/** Number of agents in the store, not counting ones whose add or removal still waits to be applied. */
	int32 Num() const;

	/**
	 * Runs Body with store changes held: additions and removals Body asks for wait, and are applied when the outermost
	 * hold returns, so the slots never move under an agent's running action. Holds nest; ForEach is one.
	 */
	void HoldChanges(const TFunctionRef<void()> Body);

	/** True while a hold is running, when additions and removals wait for the outermost one to return. */
	bool AreChangesHeld() const
	{
		return HoldDepth > 0;
	}

	/**
	 * Calls Visit on every agent in the store, in slot order, then applies the additions and removals
	 * Visit asked for. Must not run while changes are held (inside another ForEach or a removal);
	 * it then logs a warning, raises an ensure and does nothing.
	 */
	void ForEach(const TFunctionRef<void(FEcoAgentState&)> Visit);

	/**
	 * Reports the objects every agent refers to, so the garbage collector keeps them.
	 * This includes agents removed but not freed yet (their action may still run)
	 * and agents whose add waits (created from their definitions later).
	 */
	void AddReferencedObjects(FReferenceCollector& Collector);

private:
	/** One agent's place in the store. */
	struct FSlot
	{
		/** The agent's state; empty while the slot is free. */
		FEcoAgentState State;

		/** Bumped on every removal, so handles from earlier agents in this slot stop matching. */
		uint32 Generation = 1;

		/** True while an agent occupies the slot, so iteration skips free slots. */
		bool bInUse = false;

		/** True once its agent is removed but not freed yet, while changes are held: no longer found or visited. */
		bool bRemoving = false;
	};

	/** An agent added while changes are held, created when held changes are applied. */
	struct FPendingAdd
	{
		/** The slot it will occupy, at the end of the array. */
		int32 Index = INDEX_NONE;

		/** What kind of agent it is. */
		FEcoAgentDefinitions Definitions;

		/** Simulation time it was added. */
		double Now = 0.0;

		/** What moves it, if anything. */
		TWeakInterfacePtr<IEcoLocomotion> Locomotion;

		/** Its actor's Ability System Component, if any. */
		TWeakObjectPtr<UAbilitySystemComponent> ASC;

		/** The actor that shows it, if any. */
		TWeakObjectPtr<const AActor> Actor;

		/** True if it was removed while its add waited, so it is never created. */
		bool bCancelled = false;
	};

	/** Puts an agent in the slot at Index, its needs starting and its first goal re-score staggered from Now. */
	void Occupy(const int32 Index, FEcoAgentDefinitions InDefinitions, const double Now, const TWeakInterfacePtr<IEcoLocomotion>& Locomotion, const TWeakObjectPtr<UAbilitySystemComponent>& ASC, const TWeakObjectPtr<const AActor>& Actor);

	/** Empties an agent's slot, invalidates its handles and makes it free. */
	void Vacate(const int32 Index);

	/** Applies the additions and removals asked for while changes were held. */
	void ApplyPending();

	/** All slots, live and free; a slot's position is a handle's Index. */
	TArray<FSlot> Slots;

	/** Free slots, reused last-freed first. */
	TArray<int32> FreeSlots;

	/** Agents added while changes are held, in the order of the slots they will occupy. */
	TArray<FPendingAdd> PendingAdds;

	/** Agents removed while changes are held. */
	TArray<FEcoAgentHandle> PendingRemovals;

	/** Holds running now, nested ones included; changes are applied when it falls back to 0. */
	int32 HoldDepth = 0;
};
