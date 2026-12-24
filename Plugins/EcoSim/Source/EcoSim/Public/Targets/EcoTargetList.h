// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "EcoPlanAction.h"
#include "GameplayTagContainer.h"
#include "Math/Vector.h"
#include "Misc/Optional.h"
#include "Templates/Function.h"
#include "UObject/WeakObjectPtrTemplates.h"

class AActor;
class IEcoLocomotion;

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

/** Something agents can go to and use, as plain data that outlives its actor. */
struct ECOSIM_API FEcoTarget
{
	/** What kind of target it is, a tag under Target; actions name the kind they need. */
	FGameplayTag Kind;

	/** Where it is, copied when it was added; changed only by SetLocation, never by following the actor. */
	FVector Location = FVector::ZeroVector;

	/** The actor that shows it; unset or gone for a target with no actor. */
	TWeakObjectPtr<AActor> Actor;
};

/**
 * Why an agent chose no target of a kind, as the debugger shows it. An agent with no locomotion gives
 * EcoMoveFailure::NoLocomotion, and one whose locomotion could not test any target gives the locomotion's own reason.
 */
namespace EcoTargetFailure
{
	/** The agent has no location: no actor shows it, and nothing set where it is. */
	ECOSIM_API extern const FName NoLocation;

	/** The world has no target of the kinds asked for: none placed, or their target components name other kinds. */
	ECOSIM_API extern const FName NoneOfKind;

	/** Targets of those kinds exist, but none is closer than the agent's Sense Range. */
	ECOSIM_API extern const FName NoneInRange;

	/** Targets of those kinds are in range, but the agent can reach none of them. */
	ECOSIM_API extern const FName NoneReachable;

	/** The agent's locomotion said a target was out of reach, or that it could not test any, without saying why. */
	ECOSIM_API extern const FName MissingReason;
}

/** How a target selection ended. */
enum class EEcoTargetSelectionOutcome : uint8
{
	/** No target was looked for: no goal the agent got to at its last re-score could use one. */
	NotLookedFor,

	/** A target was chosen. */
	Chosen,

	/** The agent has no locomotion, so it can reach no target. */
	NoLocomotion,

	/** The agent has no location to measure from. */
	NoLocation,

	/** The world has no target of the kinds asked for. */
	NoneOfKind,

	/** Targets of those kinds exist, but none is in range. */
	NoneInRange,

	/** Targets of those kinds are in range, but none is reachable. */
	NoneReachable,

	/** The agent's locomotion could not test any target now; worth selecting again soon. */
	CannotTell
};

/** A target an agent's action failed on, for a cause that lies with the target (FEcoActionResult::TargetFailed). */
struct FEcoFailedTarget
{
	/** The target. */
	FEcoTargetHandle TargetHandle;

	/** The action that failed on it last, as an index into the agent's actions. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Why that action failed, as it reported it. */
	FName Reason;

	/** Simulation time of its latest failure. */
	double Time = 0.0;
};

/** Why a running plan changed one of its targets for another. */
enum class EEcoTargetSwitchReason : uint8
{
	/** The new one was better by more than the inertia. */
	Better,

	/** The old one had failed recently and the new one had not. */
	OldFailedRecently,

	/** The agent could no longer reach the old one. */
	OldOutOfReach,

	/** The action that goes to it had not started, so the plan follows each selection. */
	NotStarted
};

/** The last time a running plan changed its target for a set of kinds for another, kept for the debugger. */
struct FEcoTargetSwitch
{
	/** The target the plan held; unset until a plan changes one. */
	FEcoTargetHandle OldTargetHandle;

	/** The target it holds instead. */
	FEcoTargetHandle NewTargetHandle;

	/** How good the old target was at the switch, as the agent's actions rank it; 0 if it no longer existed. */
	float OldPriority = 0.f;

	/** How good the new target was then. */
	float NewPriority = 0.f;

	/** Why the plan changed it. */
	EEcoTargetSwitchReason Reason = EEcoTargetSwitchReason::Better;

	/** With Better, how many times as good as the old one the new one had to be; 0 otherwise. */
	float Inertia = 0.f;

	/** Simulation time of the switch. */
	double Time = 0.0;
};

/** The target an agent chose for a kind, or why it chose none. */
struct FEcoTargetSelection
{
	/** How the selection ended; callers branch on this, not on the reason. */
	EEcoTargetSelectionOutcome Outcome = EEcoTargetSelectionOutcome::NotLookedFor;

	/** The chosen target; set only when Outcome is Chosen. */
	FEcoTargetHandle TargetHandle;

	/** The distance in 3D from the agent to the chosen target, in centimetres. */
	double Distance = 0.0;

	/** How good GetPriority said the chosen target is; 1 when the selection had no GetPriority. */
	float Priority = 0.f;

	/** True when the chosen target is one that failed recently, chosen because no other can be reached. */
	bool bFailedRecently = false;

	/** True when the agent already stands at the chosen target, as IEcoLocomotion::IsAt says. */
	bool bIsAtTarget = false;

	/**
	 * Why none was chosen, as the debugger shows it: an EcoTargetFailure reason, EcoMoveFailure::NoLocomotion
	 * with NoLocomotion, or the locomotion's reason with CannotTell; None when one was chosen or none looked for.
	 */
	FName FailureReason;

	/**
	 * With NoneInRange, the distance in 3D to the nearest target of the kind,
	 * so the debugger can show it against the range.
	 */
	double NearestOutOfRange = 0.0;

	/** With NoneInRange, that nearest target, so the debugger can name it and show how far its actor stands from it. */
	FEcoTargetHandle NearestOutOfRangeHandle;

	/** The nearest target the locomotion found unreachable, for the debugger; unset when none was. */
	FEcoTargetHandle NearestUnreachableHandle;

	/** Why the locomotion could not reach NearestUnreachableHandle. */
	FName NearestUnreachableReason;

	/** How many targets the locomotion tested for reachability. */
	int32 ReachTests = 0;
};

/**
 * Every target in one world, in slots reused after removal. Owned by the world subsystem; plain data, no world needed.
 * Find returns a pointer valid until the next Add, or until that target is removed, which empties its slot in place:
 * keep the handle, not the pointer, between calls.
 */
struct ECOSIM_API FEcoTargetList
{
	/**
	 * Adds the target and returns its handle. A target with no kind is refused with a warning and an ensure
	 * and gets a default handle; components refuse it before calling this. A kind the project's tags no longer have
	 * is not checked: the engine warns when it loads one, and MatchesAny ensures on it at the first selection.
	 */
	FEcoTargetHandle Add(const FEcoTarget& Target);

	/**
	 * Removes the target; true if this call removed it.
	 * Its slot is reused by a later Add, and its handle finds nothing from now on.
	 */
	bool Remove(const FEcoTargetHandle& Handle);

	/** Moves the target to Location; true if the handle found it, false (and nothing changed) otherwise. */
	bool SetLocation(const FEcoTargetHandle& Handle, const FVector& Location);

	/** The target, or nullptr if the handle is default, out of range or from a removed target. */
	const FEcoTarget* Find(const FEcoTargetHandle& Handle) const;

	/**
	 * The distance in centimetres from From to the target, measured in 3D as Select measures it, at any range;
	 * unset if the target no longer exists.
	 */
	TOptional<double> Measure(const FEcoTargetHandle& Handle, const FVector& From) const;

	/** Number of targets in the list. */
	int32 Num() const;

	/** How good a target is, given its handle, the target and its distance in centimetres; higher is better. */
	using FGetPriority = TFunctionRef<float(const FEcoTargetHandle&, const FEcoTarget&, const double)>;

	/**
	 * Chooses the target GetPriority ranks highest among those whose kind is one of Kinds or under one of them,
	 * closer than SenseRange (measured in 3D, not flat) to From, where the agent stands, that Locomotion can reach.
	 * Equal priorities go to the nearest, and equal distances to the lower slot,
	 * so the same state gives the same choice; without GetPriority the nearest is chosen.
	 * The targets in FailedTargets come after all others, whatever their priority.
	 * Reachability is tested in that order, until a target is reachable or Locomotion cannot tell for any.
	 * GetPriority must not add or remove targets. A new target only: keeping a plan's current target
	 * is the caller's rule. An empty Kinds is refused with a warning and an ensure, as NoneOfKind. A reach answer
	 * of Unreachable or CannotTell without a reason is refused with a warning and an ensure; the answer still counts,
	 * with MissingReason as its reason. Locomotion is not const, as its reach test can warn about its setup.
	 */
	FEcoTargetSelection Select(const FGameplayTagContainer& Kinds, const FVector& From, IEcoLocomotion& Locomotion, const float SenseRange,
		const FGetPriority GetPriority = [](const FEcoTargetHandle&, const FEcoTarget&, const double) { return 1.f; },
		const TConstArrayView<FEcoFailedTarget> FailedTargets = {}) const;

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
