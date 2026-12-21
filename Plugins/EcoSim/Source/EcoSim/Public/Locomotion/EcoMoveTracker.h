// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/UnrealString.h"
#include "Locomotion/EcoMoveTypes.h"

/**
 * The bookkeeping every locomotion shares: which move is current, how it ended, and what older ids read. The latest
 * move keeps its final status until a newer one replaces it, since callers poll at their own rate. Ids count up from 1
 * in each tracker, so only an id past the latest is known to be foreign; an id from another locomotion that is not past
 * this one's latest is taken as this tracker's own.
 */
struct ECOSIM_API FEcoMoveTracker
{
	/** Starts a move, replacing the current one, and returns its id. */
	FEcoMoveId Begin();

	/**
	 * Ends the move with this id as arrived if it is the current move and still moving, and returns true;
	 * otherwise does nothing and returns false, so the first result stands and a result
	 * for an older move cannot end a newer one. A default id or an id past the latest
	 * is refused with a warning and an ensure: the locomotion has lost its move's id.
	 */
	bool Arrive(const FEcoMoveId Id);

	/** Ends the move with this id as failed because of Reason, under the same rule as Arrive. */
	bool Fail(const FEcoMoveId Id, const FName Reason);

	/**
	 * If Id is the current move and still moving, ends it as stopped and returns true, so the caller halts the
	 * creature; otherwise does nothing and returns false. A default id names no move and is ignored, since an action
	 * that never ordered a move may still stop it; an id past the latest is refused with a warning and an ensure.
	 */
	bool Stop(const FEcoMoveId Id);

	/**
	 * The move's status. An older id reads Failed, Replaced. A default id or an id past the latest is refused with a
	 * warning and an ensure, and reads Failed, UnknownMove.
	 */
	FEcoMoveStatus GetStatus(const FEcoMoveId Id) const;

	/** True if a move has begun and has not ended. */
	bool IsMoving() const;

	/** The latest move's id, running or ended; a default id before the first. */
	FEcoMoveId GetLatest() const;

	/** Names the creature in refusal warnings, so the log says whose locomotion lost a move's id. */
	void SetOwnerName(const FString& Name);

private:
	/** True if Id is past the latest id this tracker issued, so it never issued it. */
	bool IsPastLatest(const FEcoMoveId Id) const;

	/** Gives the move with this id its final status and returns true, if it is the current move and still moving. */
	bool End(const FEcoMoveId Id, const FEcoMoveStatus& Final);

	/** Id of the latest move; 0 before the first. */
	uint32 LatestId = 0;

	/** The latest move's status. */
	FEcoMoveStatus LatestStatus;

	/** The creature named in refusal warnings; empty names none. */
	FString OwnerName;
};
