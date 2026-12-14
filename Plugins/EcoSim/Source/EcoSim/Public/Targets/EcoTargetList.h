// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "GameplayTagContainer.h"
#include "Math/Vector.h"
#include "UObject/WeakObjectPtrTemplates.h"

class AActor;

/**
 * Refers to one target in an FEcoTargetList. The generation tells a target apart from a later one that reuses its
 * slot, so a handle kept after a target is removed finds nothing instead of the wrong target.
 */
struct ECOSIM_API FEcoTargetHandle
{
	/** True for a handle returned by Add, whether or not its target still exists. */
	bool IsSet() const
	{
		return Index != INDEX_NONE;
	}

	/** True if both refer to the same target: same slot, same generation. */
	bool operator==(const FEcoTargetHandle& Other) const = default;

	/** Slot in the list; INDEX_NONE for a default handle. */
	int32 Index = INDEX_NONE;

	/** Generation of the slot when the target was added; slots start at 1, so a zero-filled handle never matches. */
	uint32 Generation = 0;
};

/** Something creatures can go to and use, such as a plant or water, as plain data that outlives its actor. */
struct ECOSIM_API FEcoTarget
{
	/** What kind of target it is, a tag under Target (Target.Plant); actions name the kind they need. */
	FGameplayTag Kind;

	/** Where it is, copied when it was added; targets do not move. */
	FVector Location = FVector::ZeroVector;

	/** What it holds now, such as how much food a plant has; the selector prefers targets with more. */
	float Value = 1.f;

	/** The actor that shows it; unset or gone for a target with no actor. */
	TWeakObjectPtr<AActor> Actor;
};

/**
 * Every target in one world, in slots reused after removal. Owned by the world subsystem; plain data, no world needed.
 * Find returns a pointer valid until the next Add, or until that target is removed, which empties its slot in place:
 * keep the handle, not the pointer, between calls.
 */
struct ECOSIM_API FEcoTargetList
{
	/**
	 * Adds the target and returns its handle. A Value of 0 or less is refused (a warning and an ensure, and a default
	 * handle), since the selector divides by it; components refuse such data before calling this.
	 */
	FEcoTargetHandle Add(const FEcoTarget& Target);

	/** Removes the target; true if this call removed it. Its slot is reused by a later Add, and its handle finds nothing from now on. */
	bool Remove(const FEcoTargetHandle& Handle);

	/** The target, or nullptr if the handle is default, out of range or from a removed target. */
	const FEcoTarget* Find(const FEcoTargetHandle& Handle) const;

	/** Number of targets in the list. */
	int32 Num() const;

private:
	/** One target's place in the list. */
	struct FSlot
	{
		/** The target; reset while the slot is free. */
		FEcoTarget Target;

		/** Bumped on every removal, so handles from earlier targets in this slot stop matching. */
		uint32 Generation = 1;

		/** True while a target occupies the slot. */
		bool bInUse = false;
	};

	/** All slots, used and free; a slot's position is a handle's Index. */
	TArray<FSlot> Slots;

	/** Free slots, reused last-freed first. */
	TArray<int32> FreeSlots;
};
