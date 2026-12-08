// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include "Misc/CoreMiscDefines.h"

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

	/** True if both refer to the same creature: same slot, same generation. */
	bool operator==(const FEcoAgentHandle& Other) const = default;

	/** Slot in the store; INDEX_NONE for a default handle. */
	int32 Index = INDEX_NONE;

	/** Generation of the slot when the creature was added; slots start at 1, so a zero-filled handle never matches. */
	uint32 Generation = 0;
};
