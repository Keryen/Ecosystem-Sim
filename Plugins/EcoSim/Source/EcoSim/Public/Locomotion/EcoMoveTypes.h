// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "CoreTypes.h"
#include "UObject/NameTypes.h"

/** Identifies one move of a locomotion. A default id names no move. */
struct FEcoMoveId
{
	/** True if this id names a move. */
	bool IsValid() const
	{
		return Value != 0;
	}

	bool operator==(const FEcoMoveId&) const = default;

	/** Counts up from 1 in each locomotion; 0 is no move. */
	uint32 Value = 0;
};

/** State of a move. */
enum class EEcoMoveState : uint8
{
	/** Still on its way. */
	Moving,

	/** Reached its destination. */
	Arrived,

	/** Ended without arriving; the status says why. */
	Failed
};

/** The state of a move, and why it failed if it did. */
struct FEcoMoveStatus
{
	/** Whether the move is still going, arrived or failed. */
	EEcoMoveState State = EEcoMoveState::Moving;

	/** Why the move failed; None unless State is Failed. */
	FName FailureReason;
};

/** Common reasons why a move fails, no point is found or an action cannot move. A locomotion can add its own. */
namespace EcoMoveFailure
{
	/** No path reaches the destination. */
	ECOSIM_API extern const FName NoPath;

	/** The agent stopped making progress. */
	ECOSIM_API extern const FName Stuck;

	/** The actor the move was following no longer exists. */
	ECOSIM_API extern const FName TargetGone;

	/** A newer move took its place. */
	ECOSIM_API extern const FName Replaced;

	/** Whoever ordered the move stopped it before it arrived. */
	ECOSIM_API extern const FName Stopped;

	/**
	 * Something other than the action ended the move: another system
	 * that uses what moves the agent (the log says which), or the locomotion leaving play.
	 */
	ECOSIM_API extern const FName Interrupted;

	/** The id names no move that this locomotion issued. */
	ECOSIM_API extern const FName UnknownMove;

	/**
	 * No point the agent can reach was found within the radius.
	 * The area may be closed in, or the search missed, which is common with a small radius.
	 */
	ECOSIM_API extern const FName NoReachablePoint;

	/** The agent has no locomotion component, or it was destroyed. */
	ECOSIM_API extern const FName NoLocomotion;

	/** An action that moves to a target has none, as its Target Kinds are empty. */
	ECOSIM_API extern const FName NoTarget;
}
