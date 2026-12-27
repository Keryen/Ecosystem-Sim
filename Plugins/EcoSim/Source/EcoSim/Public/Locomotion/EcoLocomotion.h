// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "GameFramework/Actor.h"
#include "Locomotion/EcoMoveTypes.h"
#include "Math/Vector.h"
#include "Misc/Optional.h"
#include "UObject/Interface.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "EcoLocomotion.generated.h"

/** Where an agent should go, and how close counts as arrived. */
struct FEcoMoveRequest
{
	/**
	 * Makes Actor the destination, followed as it moves, instead of Location.
	 * If Actor is already gone, or goes during the move,
	 * the move fails with TargetGone. It never goes to Location instead.
	 */
	void SetTargetActor(const AActor* Actor)
	{
		TargetActor = Actor;
		bHasTargetActor = true;
	}

	/** True if SetTargetActor was called, even if the actor is gone. */
	bool HasTargetActor() const
	{
		return bHasTargetActor;
	}

	/** Returns the actor to reach, or nullptr if none was set or it is gone. */
	const AActor* GetTargetActor() const
	{
		return TargetActor.Get();
	}

	/** The point to reach if no target actor was set. */
	FVector Location = FVector::ZeroVector;

	/** How close counts as arrived, in centimetres, 0 or more. If unset, the locomotion uses its default. */
	TOptional<float> AcceptanceRadius;

private:
	/** The actor to reach. */
	TWeakObjectPtr<const AActor> TargetActor;

	/** True if SetTargetActor was called, so that an actor that is gone is not taken for none. */
	bool bHasTargetActor = false;
};

/** A point an agent can reach, or why none was found. */
struct FEcoReachablePoint
{
	/** The point found; unset if there was none. */
	TOptional<FVector> Location;

	/** Why no point was found; None if one was. */
	FName FailureReason;
};

/** Whether an agent can walk to a point. */
enum class EEcoReach : uint8
{
	/** A path takes the agent there. */
	Reachable,

	/** No path takes the agent to this point. Other points may still be reachable. */
	Unreachable,

	/** No point can be tested now. The reason says why. */
	CannotTell
};

/** Whether an agent can walk to a point, and why not when it cannot. */
struct FEcoReachTest
{
	/** Whether the agent can reach the point. */
	EEcoReach Result = EEcoReach::CannotTell;

	/** Why the point is not reachable, or why no point can be tested; None if it is reachable. */
	FName FailureReason;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UEcoLocomotion : public UInterface
{
	GENERATED_BODY()
};

/**
 * Moves an agent on request. A component on the agent's actor implements it.
 * Every move gets an id, to ask for its status or stop it.
 * A new move replaces the running one. The latest move keeps its final status after it ends.
 */
class ECOSIM_API IEcoLocomotion
{
	GENERATED_BODY()

public:
	/** Starts the move that Request asks for, replacing any running one, and returns its id. */
	virtual FEcoMoveId MoveTo(const FEcoMoveRequest& Request) = 0;

	/**
	 * Returns the status of a move. A default id, or one this locomotion has not issued yet,
	 * reads Failed with UnknownMove, and raises a warning and an ensure.
	 * Every locomotion counts its ids from 1, so an id from another one may go unnoticed.
	 */
	virtual FEcoMoveStatus GetStatus(const FEcoMoveId Id) const = 0;

	/**
	 * Stops the move if it is the running one; otherwise does nothing. A default id is ignored,
	 * so an action can call this even if it never ordered a move. An id not issued yet raises a warning and an ensure.
	 */
	virtual void Stop(const FEcoMoveId Id) = 0;

	/** Returns the id of the latest move, running or ended; a default id before the first. */
	virtual FEcoMoveId GetLatestMove() const = 0;

	/**
	 * Finds a random point the agent can walk to, within Radius centimetres of where it stands,
	 * measured flat. If it finds none, it says why: NoReachablePoint, or the locomotion's own reason.
	 * It never gives a point where the agent already counts as arrived by default,
	 * as going there would take no step. A Radius within that distance, or of 0 or less,
	 * finds none. With a small Radius, the search can also miss points that exist.
	 * Not const, so that a locomotion can warn about its setup.
	 */
	virtual FEcoReachablePoint FindRandomReachablePoint(const float Radius) = 0;

	/**
	 * Tests whether a path takes the agent from where it stands to Location.
	 * The test is cheap, so a move to a reachable point can still fail.
	 * Unreachable must come with a reason about this point. CannotTell must come
	 * with the reason no point can be tested now, so a caller with several points can stop at the first.
	 * It must not add or remove targets, as target selection calls it while going through them.
	 * Not const, so that a locomotion can warn about its setup.
	 */
	virtual FEcoReachTest CanReach(const FVector& Location) = 0;

	/**
	 * True if the agent already stands at Location: a move there with the default arrival distance would arrive
	 * without a step. False if the locomotion cannot tell, without a warning.
	 */
	virtual bool IsAt(const FVector& Location) const = 0;
};
