// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/UnrealString.h"
#include "Locomotion/EcoMoveTypes.h"

/**
 * Keeps the ids and status of a locomotion's moves, for any implementation of IEcoLocomotion.
 * The latest move keeps its final status until a newer one replaces it.
 * Every tracker counts its ids from 1, so it only knows that an id is wrong if it is past the latest.
 */
struct ECOSIM_API FEcoMoveTracker
{
	/** Starts a move, replacing the current one, and returns its id. */
	FEcoMoveId Begin();

	/**
	 * Ends the move as arrived if it is the current one and still moving. Returns true if it did.
	 * The first result stands, and a late result of an older move cannot end a newer one.
	 * A default id, or one not issued yet, raises a warning and an ensure, as the locomotion has lost its move's id.
	 */
	bool Arrive(const FEcoMoveId Id);

	/** Ends the move as failed because of Reason, with the same rules as Arrive. */
	bool Fail(const FEcoMoveId Id, const FName Reason);

	/**
	 * Ends the move as stopped if it is the current one and still moving.
	 * Returns true if it did, so that the caller halts the agent.
	 * A default id is ignored, as an action that never ordered a move may still stop it.
	 * An id not issued yet raises a warning and an ensure.
	 */
	bool Stop(const FEcoMoveId Id);

	/**
	 * Returns the status of a move. An older id reads Failed with Replaced. A default id,
	 * or one not issued yet, reads Failed with UnknownMove, and raises a warning and an ensure.
	 */
	FEcoMoveStatus GetStatus(const FEcoMoveId Id) const;

	/** True if a move has started and has not ended. */
	bool IsMoving() const;

	/** Returns the id of the latest move, running or ended; a default id before the first. */
	FEcoMoveId GetLatest() const;

	/** Sets the agent's name, which the warnings of the tracker show. */
	void SetOwnerName(const FString& Name);

private:
	/** True if this tracker has not issued Id yet. */
	bool IsPastLatest(const FEcoMoveId Id) const;

	/** Gives the move its final status if it is the current one and still moving. Returns true if it did. */
	bool End(const FEcoMoveId Id, const FEcoMoveStatus& Final);

	/** Id of the latest move; 0 before the first. */
	uint32 LatestId = 0;

	/** Status of the latest move. */
	FEcoMoveStatus LatestStatus;

	/** The agent's name for the warnings; empty if it has none. */
	FString OwnerName;
};
