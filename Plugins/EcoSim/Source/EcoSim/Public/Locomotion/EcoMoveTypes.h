// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include "UObject/NameTypes.h"

/** Names one move order issued to a locomotion; a default id names no move. */
struct FEcoMoveId
{
	/** True if this id names a move. */
	bool IsValid() const
	{
		return Value != 0;
	}

	bool operator==(const FEcoMoveId&) const = default;

	/** Counts up from 1 for each locomotion; 0 is no move. */
	uint32 Value = 0;
};

/** Where a move order stands. */
enum class EEcoMoveState : uint8
{
	/** Still on its way, or waiting to go on; the status says for what. */
	Moving,

	/** Reached its destination. */
	Arrived,

	/** Ended without arriving; the status says why. */
	Failed
};

/** A move order's state, why it failed when it did, and what it waits for while it stands still. */
struct FEcoMoveStatus
{
	/** Where the move stands. */
	EEcoMoveState State = EEcoMoveState::Moving;

	/** Why the move failed, as the debugger shows it; None unless State is Failed. */
	FName FailureReason;

	/** What a move under way waits for, as the debugger shows it; None while the agent walks, and once it ended. */
	FName WaitReason;
};

/** Standard reasons a move under way stands still; a locomotion may add its own. It goes on by itself afterwards. */
namespace EcoMoveWait
{
	/** Something locked the agent's movement, as an animation can, and has not unlocked it yet. */
	ECOSIM_API extern const FName MovementLocked;
}

/**
 * Standard reasons a move fails, a point query finds no point,
 * or an action cannot move at all; a locomotion may add its own.
 */
namespace EcoMoveFailure
{
	/** No path reaches the destination. */
	ECOSIM_API extern const FName NoPath;

	/** The agent stopped making progress. */
	ECOSIM_API extern const FName Stuck;

	/** The actor the move followed no longer exists. */
	ECOSIM_API extern const FName TargetGone;

	/** A newer move order took its place. */
	ECOSIM_API extern const FName Replaced;

	/** Stopped by whoever issued it, before it arrived. */
	ECOSIM_API extern const FName Stopped;

	/**
	 * Something other than the action ended the move: another system using what
	 * moves the agent (the log says which), or the locomotion leaving play.
	 */
	ECOSIM_API extern const FName Interrupted;

	/** The id names no move this locomotion issued. */
	ECOSIM_API extern const FName UnknownMove;

	/**
	 * A point query found no point the agent can reach within its radius:
	 * the area may be boxed in, or the search missed, which is common with small radii (see the locomotion).
	 */
	ECOSIM_API extern const FName NoReachablePoint;

	/** The agent has nothing that moves it: no locomotion component, or it was destroyed. */
	ECOSIM_API extern const FName NoLocomotion;

	/** An action that moves to a target has none, as it names no Target Kinds. */
	ECOSIM_API extern const FName NoTarget;
}
