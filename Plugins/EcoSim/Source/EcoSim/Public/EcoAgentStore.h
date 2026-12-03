// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoAgentState.h"
#include "Templates/Function.h"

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

/** Every creature's state, in slots reused after removal. Owned by the world subsystem; plain data, no world needed. */
struct ECOSIM_API FEcoAgentStore
{
	/** Adds a creature of the given kind, its needs starting at Now, and returns its handle. */
	FEcoAgentHandle Add(const FEcoAgentDefinitions& Definitions, const double Now);

	/** Removes the creature; false if the handle finds nothing. Its slot is reused by a later Add. */
	bool Remove(const FEcoAgentHandle& Handle);

	/** The creature's state, or nullptr if the handle is default, out of range or from a removed creature. */
	FEcoAgentState* Find(const FEcoAgentHandle& Handle);
	const FEcoAgentState* Find(const FEcoAgentHandle& Handle) const;

	/** Number of creatures in the store. */
	int32 Num() const;

	/** Calls Visit on every creature in the store, in slot order. Visit must not add or remove creatures. */
	void ForEach(const TFunctionRef<void(FEcoAgentState&)> Visit);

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
	};

	/** All slots, live and free; a slot's position is a handle's Index. */
	TArray<FSlot> Slots;

	/** Free slots, reused last-freed first. */
	TArray<int32> FreeSlots;
};
