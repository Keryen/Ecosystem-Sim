// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "GameplayTagContainer.h"

/** Compact index of a fact inside one FEcoFactRegistry. INDEX_NONE when the fact is unknown. */
using FEcoFactId = int32;

/**
 * Maps GameplayTags used as facts to compact indices, so world states can store facts as bits.
 * Ids follow registration order and never change.
 */
struct ECOPLANNER_API FEcoFactRegistry
{
	/** Most facts one registry can hold: one bit each in a 64-bit world state. */
	static constexpr int32 MaxFacts = 64;

	/** Returns the id of Tag, registering it first if needed. INDEX_NONE if Tag is invalid or the registry is full. */
	FEcoFactId Register(const FGameplayTag& Tag);

	/** Adds a fact that no tag names, and returns its id. INDEX_NONE if the registry is full. */
	FEcoFactId AddUntagged();

	/** Returns the id of Tag, or INDEX_NONE if it was never registered or is empty. */
	FEcoFactId Find(const FGameplayTag& Tag) const;

	/** Returns the tag registered as Id, or an invalid tag if Id is out of range or an untagged fact. */
	FGameplayTag GetTag(const FEcoFactId Id) const;

	/** Number of registered facts. */
	int32 Num() const;

	/**
	 * Declares facts of which at most one is true at a time.
	 * Groups may share facts.
	 */
	void AddExclusiveGroup(TConstArrayView<FEcoFactId> Members);

	/**
	 * The other members of every group an effect belongs to, in id order,
	 * never the effects themselves. Add them to the action's EffectsFalse.
	 */
	TArray<FEcoFactId> GetExclusiveEffectsFalse(TConstArrayView<FEcoFactId> EffectsTrue) const;

private:
	/** Registered tags; a tag's position is its id. Empty for an untagged fact. */
	TArray<FGameplayTag> Tags;

	/** Members of each exclusive group, as bit masks. */
	TArray<uint64> ExclusiveGroups;
};
