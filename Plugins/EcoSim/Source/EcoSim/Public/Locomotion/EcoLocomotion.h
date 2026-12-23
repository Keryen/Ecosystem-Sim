// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Locomotion/EcoMoveTypes.h"
#include "Math/Vector.h"
#include "Misc/Optional.h"
#include "UObject/Interface.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "EcoLocomotion.generated.h"

class AActor;

/** Where a creature should go and how close counts as there. */
struct FEcoMoveRequest
{
	/**
	 * Makes Actor the destination, followed as it moves; it wins over Location. Counts as set even if Actor
	 * is already gone (null), so such a move fails with TargetGone instead of walking to Location;
	 * the same if it leaves play during the move. Pass the actor whatever pointer the action holds it in.
	 */
	void SetTargetActor(const AActor* Actor)
	{
		TargetActor = Actor;
		bHasTargetActor = true;
	}

	/** True once SetTargetActor was called, even if the actor is gone. */
	bool HasTargetActor() const
	{
		return bHasTargetActor;
	}

	/** The target actor, or nullptr if none was set or it is gone. */
	const AActor* GetTargetActor() const
	{
		return TargetActor.Get();
	}

	/** The point to reach; used only when no target actor was set. */
	FVector Location = FVector::ZeroVector;

	/** How close counts as arrived, in centimetres, 0 or more; unset uses the locomotion's default. */
	TOptional<float> AcceptanceRadius;

private:
	/** The actor to reach; see SetTargetActor. */
	TWeakObjectPtr<const AActor> TargetActor;

	/** True once SetTargetActor was called, so a target that is gone is not mistaken for none. */
	bool bHasTargetActor = false;
};

/** A point a creature can reach, or why none was found. */
struct FEcoReachablePoint
{
	/** The point found; unset when none was. */
	TOptional<FVector> Location;

	/** Why no point was found, as the debugger shows it; None when one was. */
	FName FailureReason;
};

/** Whether a creature can walk to a point. */
enum class EEcoReach : uint8
{
	/** A path takes the creature there. */
	Reachable,

	/** No path takes the creature to this point; other points may still be reachable. */
	Unreachable,

	/** No point can be tested now, whatever the point; the reason says why. */
	CannotTell
};

/** Whether a creature can walk to a point, and why not when it cannot. */
struct FEcoReachTest
{
	/** The answer. */
	EEcoReach Result = EEcoReach::CannotTell;

	/** Why the point is not reachable, or why no point can be tested, as the debugger shows it; None when reachable. */
	FName FailureReason;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UEcoLocomotion : public UInterface
{
	GENERATED_BODY()
};

/**
 * Moves a creature on request; implemented by a component on its actor. Orders are polled by id: a new order replaces
 * the running one, and an id keeps reading its final status until a newer order replaces it.
 */
class ECOSIM_API IEcoLocomotion
{
	GENERATED_BODY()

public:
	/** Starts moving as Request asks, replacing any running move, and returns the new move's id. */
	virtual FEcoMoveId MoveTo(const FEcoMoveRequest& Request) = 0;

	/**
	 * Where the move with this id stands. A default id, or one past the latest this locomotion issued,
	 * reads Failed, UnknownMove, with a warning and an ensure.
	 * Ids count up in each locomotion, so an id from another one is not detected.
	 */
	virtual FEcoMoveStatus GetStatus(const FEcoMoveId Id) const = 0;

	/**
	 * Stops the move with this id if it is the running one; otherwise does nothing.
	 * A default id is ignored, as an action that never ordered a move may still stop it;
	 * an id past the latest is refused with a warning and an ensure.
	 */
	virtual void Stop(const FEcoMoveId Id) = 0;

	/**
	 * The id of the latest move ordered, running or ended; a default id before the first. For the debug view: a new
	 * order replaces the running one without a visible change, so an id climbing fast shows an action spamming orders.
	 */
	virtual FEcoMoveId GetLatestMove() const = 0;

	/**
	 * A random point the creature can walk to, within Radius centimetres of where it stands, measured flat,
	 * and never one a move with the locomotion's default arrival would reach without a step: an action may count
	 * every arrival as progress, so such a point would keep the creature standing still with nothing failing. A radius
	 * of 0 or less finds none, and one smaller than that arrival finds none either. When it finds none it says why:
	 * NoReachablePoint (nothing found, which with a small radius can be a missed search rather than an area with no
	 * room), or the locomotion's own reason. Not const, so a locomotion can warn about its setup as MoveTo does.
	 */
	virtual FEcoReachablePoint FindRandomReachablePoint(const float Radius) = 0;

	/**
	 * Where the creature stands on the ground, the point its moves start from; unset when the locomotion cannot say.
	 */
	virtual TOptional<FVector> GetLocation() const = 0;

	/**
	 * Whether a path takes the creature from where it stands to Location, not how long it is. A cheap answer, so a move
	 * to a point found reachable may still fail; see the locomotion. Unreachable comes with this point's reason;
	 * CannotTell with the reason no point can be tested now, so a caller testing several points can stop at the first;
	 * both need a reason, which the debugger shows. Not const, so a locomotion can warn about its setup as MoveTo does;
	 * it must not add or remove targets, as target selection calls it while going through them.
	 */
	virtual FEcoReachTest CanReach(const FVector& Location) = 0;

	/**
	 * Whether the creature already stands at Location: a move there with the locomotion's default arrival would arrive
	 * without a step, or its last move was there and arrived, and it has not left since. True as soon as a move there
	 * arrives, however close it ended, or the creature is sent to the same place again and again.
	 * False when the locomotion cannot tell, without a warning.
	 */
	virtual bool IsAt(const FVector& Location) const = 0;
};
