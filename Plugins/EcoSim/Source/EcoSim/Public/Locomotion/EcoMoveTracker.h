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

	/**
	 * Ends the move with this id as arrived if it is the current move and still moving; otherwise does nothing, so the
	 * first result stands and a result for an older move cannot end a newer one.
	 */
	void Arrive(const FEcoMoveId Id);

	/** Ends the move with this id as failed because of Reason, under the same rule as Arrive. */
	void Fail(const FEcoMoveId Id, const FName Reason);

	/**
	 * If Id is the current move and still moving, ends it as stopped and returns true, so the caller halts the creature;
	 * otherwise does nothing and returns false. A default id names no move and is ignored; an id this tracker never
	 * issued is refused with a warning and an ensure.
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

	/** Gives the move with this id its final status, if it is the current move and still moving. */
	void End(const FEcoMoveId Id, const FEcoMoveStatus& Final);

	/** Logs a warning and fires an ensure for an id this tracker never issued. */
	void ReportNeverIssued(const FEcoMoveId Id) const;

	/** Id of the latest move; 0 before the first. */
	uint32 LatestId = 0;

	/** The latest move's status. */
	FEcoMoveStatus LatestStatus;
};
