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
 * Identifies one target in an FEcoTargetList. Slots are reused, so a handle also has a generation:
 * the handle of a removed target finds nothing, instead of the target that took its slot.
 */
struct ECOSIM_API FEcoTargetHandle
{
	/** True if Add returned this handle, even if its target no longer exists. */
	bool IsSet() const
	{
		return Index != INDEX_NONE;
	}

	/** True if both name the same target: same slot and same generation. */
	bool operator==(const FEcoTargetHandle& Other) const = default;

	/** Index of the slot in the list; INDEX_NONE for a default handle. */
	int32 Index = INDEX_NONE;

	/** Generation of the slot when the target was added. Slots start at 1, so a zero-filled handle never matches. */
	uint32 Generation = 0;
};

/** Something agents can go to and use, as plain data that can outlive its actor. */
struct ECOSIM_API FEcoTarget
{
	/** What kind of target it is, as a tag under Target. Actions name the kinds they need. */
	FGameplayTag Kind;

	/** Where it is, copied when it was added. Only SetLocation changes it: it does not follow the actor. */
	FVector Location = FVector::ZeroVector;

	/** The actor that shows it; null if it has none or it is gone. */
	TWeakObjectPtr<AActor> Actor;
};

/**
 * Why an agent chose no target. An agent with no locomotion gives EcoMoveFailure::NoLocomotion,
 * and one whose locomotion could not test any target gives the locomotion's own reason.
 */
namespace EcoTargetFailure
{
	/** The agent has no location: no actor shows it, and nothing else set one. */
	ECOSIM_API extern const FName NoLocation;

	/** The world has no target of these kinds: none was placed, or their target components have another Kind. */
	ECOSIM_API extern const FName NoneOfKind;

	/** There are targets of these kinds, but none is closer than the agent's Sense Range. */
	ECOSIM_API extern const FName NoneInRange;

	/** There are targets of these kinds in range, but the agent can reach none of them. */
	ECOSIM_API extern const FName NoneReachable;

	/** The agent's locomotion could not reach a target, or could not test any, and did not say why. */
	ECOSIM_API extern const FName MissingReason;
}

/** How a target selection ended. */
enum class EEcoTargetSelectionOutcome : uint8
{
	/** No target was looked for: at the last re-score, planning got to no goal that could use one. */
	NotLookedFor,

	/** A target was chosen. */
	Chosen,

	/** The agent has no locomotion, so it can reach no target. */
	NoLocomotion,

	/** The agent has no location to measure from. */
	NoLocation,

	/** The world has no target of these kinds. */
	NoneOfKind,

	/** There are targets of these kinds, but none is in range. */
	NoneInRange,

	/** There are targets of these kinds in range, but none is reachable. */
	NoneReachable,

	/** The agent's locomotion cannot test any target now. It is worth selecting again soon. */
	CannotTell
};

/** A target that an action failed on, for a cause that lies with the target (FEcoActionResult::TargetFailed). */
struct FEcoFailedTarget
{
	/** The target. */
	FEcoTargetHandle TargetHandle;

	/** The last action that failed on it, as an index in the agent's actions. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Why that action failed, as it reported it. */
	FName Reason;

	/** Simulation time of its last failure. */
	double Time = 0.0;
};

/** Why a running plan changed one of its targets. */
enum class EEcoTargetSwitchReason : uint8
{
	/** The new one was better by more than the inertia. */
	Better,

	/** The old one had failed recently and the new one had not. */
	OldFailedRecently,

	/** The agent could no longer reach the old one. */
	OldOutOfReach,

	/** The action that goes to it had not started, so the plan took the target just chosen. */
	NotStarted
};

/** The last time a running plan changed its target for one set of target kinds. */
struct FEcoTargetSwitch
{
	/** The target the plan held; unset if no plan has changed one. */
	FEcoTargetHandle OldTargetHandle;

	/** The target the plan holds instead. */
	FEcoTargetHandle NewTargetHandle;

	/** How good the old target was at the time, as the agent's actions rank it; 0 if it no longer existed. */
	float OldPriority = 0.f;

	/** How good the new target was at the time. */
	float NewPriority = 0.f;

	/** Why the plan changed its target. */
	EEcoTargetSwitchReason Reason = EEcoTargetSwitchReason::Better;

	/** If Reason is Better, how many times as good as the old one the new one had to be; 0 otherwise. */
	float Inertia = 0.f;

	/** Simulation time of the change. */
	double Time = 0.0;
};

/** The target an agent chose for one set of target kinds, or why it chose none. */
struct FEcoTargetSelection
{
	/** How the selection ended. Code should check this, as FailureReason is only there to explain it. */
	EEcoTargetSelectionOutcome Outcome = EEcoTargetSelectionOutcome::NotLookedFor;

	/** The chosen target. Set only if Outcome is Chosen. */
	FEcoTargetHandle TargetHandle;

	/** Straight-line distance from the agent to the chosen target, in centimetres. */
	double Distance = 0.0;

	/** The priority of the chosen target; 1 if the selection had no GetPriority. */
	float Priority = 0.f;

	/** True if the chosen target failed recently. It was chosen because no other can be reached. */
	bool bFailedRecently = false;

	/** True if the agent already stands at the chosen target (IEcoLocomotion::IsAt). */
	bool bIsAtTarget = false;

	/**
	 * Why no target was chosen: a reason of EcoTargetFailure, EcoMoveFailure::NoLocomotion,
	 * or the locomotion's own if Outcome is CannotTell. None if one was chosen or none was looked for.
	 */
	FName FailureReason;

	/** If Outcome is NoneInRange, the straight-line distance to the nearest target of these kinds, in centimetres. */
	double NearestOutOfRange = 0.0;

	/** If Outcome is NoneInRange, that nearest target. */
	FEcoTargetHandle NearestOutOfRangeHandle;

	/** The nearest target that the locomotion found unreachable; unset if there was none. */
	FEcoTargetHandle NearestUnreachableHandle;

	/** Why that target could not be reached. */
	FName NearestUnreachableReason;

	/** How many targets the locomotion tested for reachability. */
	int32 ReachTests = 0;
};

/** Every target in one world, in slots that are reused after a removal. Works without a world. */
struct ECOSIM_API FEcoTargetList
{
	/**
	 * Adds the target and returns its handle. A target with no kind is not added:
	 * it logs a warning, raises an ensure and returns a default handle.
	 * A kind that the project's tags no longer have is not checked here.
	 * The engine warns when it loads one, and the first selection raises an ensure.
	 */
	FEcoTargetHandle Add(const FEcoTarget& Target);

	/** Removes the target. Returns true if this call removed it. Its slot is reused by a later Add. */
	bool Remove(const FEcoTargetHandle& Handle);

	/** Moves the target to Location. Returns true if the handle named one. */
	bool SetLocation(const FEcoTargetHandle& Handle, const FVector& Location);

	/**
	 * Returns the target, or nullptr if the handle names none.
	 * Keep the handle, not the pointer: the pointer is valid until the next Add, or until this target is removed.
	 */
	const FEcoTarget* Find(const FEcoTargetHandle& Handle) const;

	/** Returns the straight-line distance from From to the target, in centimetres; unset if it no longer exists. */
	TOptional<double> Measure(const FEcoTargetHandle& Handle, const FVector& From) const;

	/** Returns the number of targets in the list. */
	int32 Num() const;

	/** A function that returns how good a target is, higher is better, given its distance in centimetres. */
	using FGetPriority = TFunctionRef<float(const FEcoTargetHandle&, const FEcoTarget&, const double)>;

	/**
	 * Chooses the best target for an agent that stands at From: one whose kind is in Kinds or under one of them,
	 * that is closer than SenseRange in a straight line and that Locomotion can reach.
	 * The best has the highest priority, then is the nearest, then has the lowest slot, so the same state always gives
	 * the same choice. Without GetPriority, the nearest is chosen. The targets in FailedTargets come after all others.
	 * Targets are tested in that order until one is reachable,
	 * or until Locomotion cannot tell, which is then so for all.
	 * It always makes a new choice. Whether a plan keeps its current target is up to the caller.
	 * GetPriority must not add or remove targets. An empty Kinds logs a warning, raises an ensure and gives NoneOfKind.
	 * An answer of Unreachable or CannotTell without a reason also logs a warning
	 * and raises an ensure, but it still counts, with MissingReason as its reason.
	 */
	FEcoTargetSelection Select(const FGameplayTagContainer& Kinds, const FVector& From, IEcoLocomotion& Locomotion, const float SenseRange,
		const FGetPriority GetPriority = [](const FEcoTargetHandle&, const FEcoTarget&, const double) { return 1.f; },
		const TConstArrayView<FEcoFailedTarget> FailedTargets = {}) const;

private:
	/** One place in the list. */
	struct FSlot
	{
		/** The target; empty while the slot is free. */
		FEcoTarget Target;

		/** Goes up at every removal, so that old handles to this slot stop matching. */
		uint32 Generation = 1;

		/** True while a target is in the slot. */
		bool bInUse = false;
	};

	/** Every slot, used or free. The Index of a handle is an index in this array. */
	TArray<FSlot> Slots;

	/** Indices of the free slots. The last one freed is reused first. */
	TArray<int32> FreeSlots;
};
