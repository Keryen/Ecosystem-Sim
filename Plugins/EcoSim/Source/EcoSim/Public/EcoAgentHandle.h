// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include "Misc/CoreMiscDefines.h"

/**
 * Refers to one agent in an FEcoAgentStore. The generation tells an agent apart from a later one that
 * reuses its slot, so a handle kept after an agent is removed finds nothing instead of the wrong agent.
 */
struct ECOSIM_API FEcoAgentHandle
{
	/** True for a handle returned by Add, whether or not its agent still exists. */
	bool IsSet() const
	{
		return Index != INDEX_NONE;
	}

	/** True if both refer to the same agent: same slot, same generation. */
	bool operator==(const FEcoAgentHandle& Other) const = default;

	/** Slot in the store; INDEX_NONE for a default handle. */
	int32 Index = INDEX_NONE;

	/** Generation of the slot when the agent was added; slots start at 1, so a zero-filled handle never matches. */
	uint32 Generation = 0;
};
