// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoFactRegistry.h"
#include "Templates/TypeHash.h"

/**
 * The value of every fact, one bit per id of an FEcoFactRegistry.
 * Facts never set read as false.
 */
struct ECOPLANNER_API FEcoWorldState
{
	/** Sets fact Id to bValue. Ignores INDEX_NONE and ids outside the registry's capacity. */
	void Set(const FEcoFactId Id, const bool bValue)
	{
		if (!IsValidId(Id))
		{
			return;
		}

		const uint64 Mask = MaskFor(Id);
		Bits = bValue ? (Bits | Mask) : (Bits & ~Mask);
	}

	/** Returns the value of fact Id; false for INDEX_NONE and ids outside the registry's capacity. */
	bool Get(const FEcoFactId Id) const
	{
		return IsValidId(Id) && (Bits & MaskFor(Id)) != 0;
	}

	/** All facts as bits, bit Id for fact Id; for bit operations in the search. */
	uint64 GetBits() const
	{
		return Bits;
	}

	/** Two states are equal when every fact has the same value. */
	bool operator==(const FEcoWorldState& Other) const
	{
		return Bits == Other.Bits;
	}

	/** Hash for TSet and TMap keys. Valid within one run only. */
	friend uint32 GetTypeHash(const FEcoWorldState& State)
	{
		return GetTypeHash(State.Bits);
	}

private:
	/** True when Id can be stored as a bit; shifting by a negative number or by 64 or more is undefined behaviour. */
	static bool IsValidId(const FEcoFactId Id)
	{
		return Id >= 0 && Id < FEcoFactRegistry::MaxFacts;
	}

	/** A 64-bit value with only the bit for Id set. Id must be valid. */
	static uint64 MaskFor(const FEcoFactId Id)
	{
		return static_cast<uint64>(1) << Id;
	}

	/** Bit Id holds the value of fact Id. */
	uint64 Bits = 0;
};
