// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include "Misc/CoreMiscDefines.h"

/**
 * Identifies one agent in an FEcoAgentStore. Slots are reused, so a handle also has a generation:
 * the handle of a removed agent finds nothing, instead of the agent that took its slot.
 */
struct ECOSIM_API FEcoAgentHandle
{
	/** True if Add returned this handle, even if its agent no longer exists. */
	bool IsSet() const
	{
		return Index != INDEX_NONE;
	}

	/** True if both name the same agent: same slot and same generation. */
	bool operator==(const FEcoAgentHandle& Other) const = default;

	/** Index of the slot in the store; INDEX_NONE for a default handle. */
	int32 Index = INDEX_NONE;

	/** Generation of the slot when the agent was added. Slots start at 1, so a zero-filled handle never matches. */
	uint32 Generation = 0;
};
