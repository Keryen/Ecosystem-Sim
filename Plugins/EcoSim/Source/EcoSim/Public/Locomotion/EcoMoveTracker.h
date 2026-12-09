// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Locomotion/EcoMoveTypes.h"

/**
 * The bookkeeping every locomotion shares: which move is current, how it ended, and what older ids read. The latest
 * move keeps its final status until a newer one replaces it, since callers poll at their own rate.
 */
struct ECOSIM_API FEcoMoveTracker
{
	/** Starts a move, replacing the current one, and returns its id. */
	FEcoMoveId Begin();

	/** Ends the current move as arrived. Does nothing if no move is moving, so the first result stands. */
	void Arrive();

	/** Ends the current move as failed because of Reason. Does nothing if no move is moving. */
	void Fail(const FName Reason);

	/**
	 * If Id is the current move and still moving, ends it as stopped and returns true, so the caller halts the creature;
	 * otherwise does nothing and returns false.
	 */
	bool Stop(const FEcoMoveId Id);

	/**
	 * The move's status. An older id reads Failed, Replaced. An id this tracker never issued is refused with a warning
	 * and an ensure, and reads Failed, UnknownMove.
	 */
	FEcoMoveStatus GetStatus(const FEcoMoveId Id) const;

private:
	/** True if a move has begun and has not ended. */
	bool IsMoving() const;

	/** Gives the current move its final status, if it is still moving. */
	void End(const FEcoMoveStatus& Final);

	/** Id of the latest move; 0 before the first. */
	uint32 LatestId = 0;

	/** The latest move's status. */
	FEcoMoveStatus LatestStatus;
};
