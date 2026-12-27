// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "GameplayTagContainer.h"

/** Index of a fact in an FEcoFactRegistry; INDEX_NONE if the fact is unknown. */
using FEcoFactId = int32;

/**
 * Gives each GameplayTag used as a fact a small index, so a world state can store facts as bits.
 * Ids follow registration order and never change.
 */
struct ECOPLANNER_API FEcoFactRegistry
{
	/** The most facts a registry can hold: a world state has 64 bits, one per fact. */
	static constexpr int32 MaxFacts = 64;

	/** Returns the id of Tag, registering it first if needed. INDEX_NONE if Tag is invalid or the registry is full. */
	FEcoFactId Register(const FGameplayTag& Tag);

	/** Adds a fact with no tag and returns its id. INDEX_NONE if the registry is full. */
	FEcoFactId AddUntagged();

	/** Returns the id of Tag, or INDEX_NONE if it is not registered. */
	FEcoFactId Find(const FGameplayTag& Tag) const;

	/** Returns the tag of fact Id. An invalid tag if Id is out of range or the fact has no tag. */
	FGameplayTag GetTag(const FEcoFactId Id) const;

	/** Number of registered facts. */
	int32 Num() const;

	/** Declares a group of facts of which at most one can be true at a time. A fact may be in several groups. */
	void AddExclusiveGroup(TConstArrayView<FEcoFactId> Members);

	/**
	 * Returns the facts that must become false when EffectsTrue become true:
	 * the other members of their groups, in id order. Meant for an action's EffectsFalse.
	 */
	TArray<FEcoFactId> GetExclusiveEffectsFalse(TConstArrayView<FEcoFactId> EffectsTrue) const;

private:
	/** Registered tags, indexed by fact id. Facts with no tag have an empty one. */
	TArray<FGameplayTag> Tags;

	/** The members of each exclusive group, as a bit mask. */
	TArray<uint64> ExclusiveGroups;
};
