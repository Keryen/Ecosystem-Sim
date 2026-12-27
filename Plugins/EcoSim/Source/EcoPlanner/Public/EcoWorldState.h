// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoFactRegistry.h"

/** The value of every fact, as one bit per fact id. */
struct ECOPLANNER_API FEcoWorldState
{
	/** Sets the value of a fact. Ignores ids that are not valid. */
	void Set(const FEcoFactId Id, const bool bValue)
	{
		if (!IsValidId(Id))
		{
			return;
		}

		const uint64 Mask = MaskFor(Id);
		Bits = bValue ? (Bits | Mask) : (Bits & ~Mask);
	}

	/** Returns the value of a fact, or false if the id is not valid. */
	bool Get(const FEcoFactId Id) const
	{
		return IsValidId(Id) && (Bits & MaskFor(Id)) != 0;
	}

	/** Returns all the facts as bits. Bit N is fact N. */
	uint64 GetBits() const
	{
		return Bits;
	}

	/** True if every fact has the same value. */
	bool operator==(const FEcoWorldState& Other) const
	{
		return Bits == Other.Bits;
	}

private:
	/** True if Id fits in the 64 bits. Shifting by any other number is undefined behaviour. */
	static bool IsValidId(const FEcoFactId Id)
	{
		return Id >= 0 && Id < FEcoFactRegistry::MaxFacts;
	}

	/** Returns the bit of fact Id. Id must be valid. */
	static uint64 MaskFor(const FEcoFactId Id)
	{
		return static_cast<uint64>(1) << Id;
	}

	/** Bit N is the value of fact N. */
	uint64 Bits = 0;
};
