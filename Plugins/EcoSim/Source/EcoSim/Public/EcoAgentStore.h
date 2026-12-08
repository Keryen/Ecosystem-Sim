// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"

#include "EcoAgentState.h"
#include "Templates/Function.h"

class FReferenceCollector;

/**
 * Refers to one creature in an FEcoAgentStore. The generation tells a creature apart from a later one that
 * reuses its slot, so a handle kept after a creature is removed finds nothing instead of the wrong creature.
 */
struct ECOSIM_API FEcoAgentHandle
{
	/** True for a handle returned by Add, whether or not its creature still exists. */
	bool IsSet() const
	{
		return Index != INDEX_NONE;
	}

	/** Slot in the store; INDEX_NONE for a default handle. */
	int32 Index = INDEX_NONE;

	/** Generation of the slot when the creature was added; slots start at 1, so a zero-filled handle never matches. */
	uint32 Generation = 0;
};


/**
 * Every creature's state, in slots reused after removal. Owned by the world subsystem; plain data, no world needed.
 * Creatures may be added or removed while ForEach runs (an action killing, eating or spawning a creature): the array
 * changes only when the loop ends, so it never changes under the loop.
 */
struct ECOSIM_API FEcoAgentStore
{
	/**
	 * Adds a creature of the given kind, its needs starting at Now and its first goal re-score staggered by its slot, and
	 * returns its handle. During ForEach the handle is returned at once but the creature is created when the loop ends, so the handle finds nothing until then.
	 */
	FEcoAgentHandle Add(const FEcoAgentDefinitions& Definitions, const double Now);

	/**
	 * Removes the creature; false if the handle finds nothing. During ForEach it is no longer found, counted or visited
	 * from then on, but its state stays in place until the loop ends, so an action still running on it is safe; removing
	 * one added in the same loop cancels it. Its slot is reused by a later Add. Use EcoAgentUpdate::Remove, which also
	 * ends the creature's running action.
	 */
	bool Remove(const FEcoAgentHandle& Handle);

	/** The creature's state, or nullptr if the handle is default, out of range or from a removed creature. Valid until the next Add. */
	FEcoAgentState* Find(const FEcoAgentHandle& Handle);
	const FEcoAgentState* Find(const FEcoAgentHandle& Handle) const;

	/** Number of creatures in the store, not counting ones added or removed during a ForEach that has not ended. */
	int32 Num() const;

	/** True while ForEach runs, when additions and removals wait for the loop to end. */
	bool IsIterating() const
	{
		return bIterating;
	}

	/** Calls Visit on every creature in the store, in slot order, then applies the additions and removals Visit asked for. Not reentrant. */
	void ForEach(const TFunctionRef<void(FEcoAgentState&)> Visit);

	/**
	 * Reports the objects every creature refers to, so the garbage collector keeps them. During ForEach this includes
	 * creatures removed (their action may still run) and added (created from their definitions when the loop ends).
	 */
	void AddReferencedObjects(FReferenceCollector& Collector);

private:
	/** One creature's place in the store. */
	struct FSlot
	{
		/** The creature's state; empty while the slot is free. */
		FEcoAgentState State;

		/** Bumped on every removal, so handles from earlier creatures in this slot stop matching. */
		uint32 Generation = 1;

		/** True while a creature occupies the slot, so iteration skips free slots. */
		bool bInUse = false;

		/** True once its creature is removed during ForEach: no longer found or visited, freed when the loop ends. */
		bool bRemoving = false;
	};

	/** A creature added during ForEach, created when the loop ends. */
	struct FPendingAdd
	{
		/** The slot it will occupy, at the end of the array. */
		int32 Index = INDEX_NONE;

		/** What kind of creature it is. */
		FEcoAgentDefinitions Definitions;

		/** Simulation time it was added. */
		double Now = 0.0;

		/** True if it was removed in the same loop, so it is never created. */
		bool bCancelled = false;
	};

	/** Puts a creature in the slot at Index, its needs starting and its first goal re-score staggered from Now. */
	void Occupy(const int32 Index, const FEcoAgentDefinitions& Definitions, const double Now);

	/** Empties a creature's slot, invalidates its handles and makes it free. */
	void Vacate(const int32 Index);

	/** Applies the additions and removals asked for during ForEach. */
	void ApplyPending();

	/** All slots, live and free; a slot's position is a handle's Index. */
	TArray<FSlot> Slots;

	/** Free slots, reused last-freed first. */
	TArray<int32> FreeSlots;

	/** Creatures added during ForEach, in the order of the slots they will occupy. */
	TArray<FPendingAdd> PendingAdds;

	/** Creatures removed during ForEach. */
	TArray<FEcoAgentHandle> PendingRemovals;

	/** True while ForEach runs. */
	bool bIterating = false;
};
