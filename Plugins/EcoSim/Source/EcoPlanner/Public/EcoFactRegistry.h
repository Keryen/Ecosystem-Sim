// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/Map.h"
#include "GameplayTagContainer.h"

/** Compact index of a fact inside one FEcoFactRegistry. INDEX_NONE when the fact is unknown. */
using FEcoFactId = int32;

/**
 * Maps the GameplayTags a species uses as facts to compact indices, so world states can store facts as bits.
 * Built once per species; ids are assigned in registration order and never change afterwards.
 */
struct ECOPLANNER_API FEcoFactRegistry
{
	/** Most facts one registry can hold: one bit each in a 64-bit world state. */
	static constexpr int32 MaxFacts = 64;

	/** Returns the id of Tag, registering it first if needed. INDEX_NONE if Tag is invalid or the registry is full. */
	FEcoFactId Register(const FGameplayTag& Tag);

	/** Returns the id of Tag, or INDEX_NONE if it was never registered. */
	FEcoFactId Find(const FGameplayTag& Tag) const;

	/** Returns the tag registered as Id, or an invalid tag if Id is out of range. */
	FGameplayTag GetTag(const FEcoFactId Id) const;

	/** Number of registered facts. */
	int32 Num() const;

private:
	/** Registered tags; a tag's position is its id. */
	TArray<FGameplayTag> Tags;

	/** Reverse lookup from tag to id. */
	TMap<FGameplayTag, FEcoFactId> IdsByTag;
};
