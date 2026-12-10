// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "GameplayTagContainer.h"
#include "Locomotion/EcoMoveTypes.h"
#include "Math/Vector.h"
#include "Misc/Optional.h"
#include "UObject/Interface.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "EcoLocomotion.generated.h"

class AActor;

/** Where a creature should go, how close counts as there, and how it should move. */
struct FEcoMoveRequest
{
	/**
	 * True if a target actor was set, even if it has been destroyed since: such a move fails with TargetGone and never
	 * falls back to Location.
	 */
	bool HasTargetActor() const
	{
		return !TargetActor.IsExplicitlyNull();
	}

	/** The point to reach; used only when no target actor was set. */
	FVector Location = FVector::ZeroVector;

	/** The actor to reach, followed as it moves; wins over Location. If it is gone when the move starts or leaves play during it, the move fails with TargetGone. */
	TWeakObjectPtr<const AActor> TargetActor;

	/** How close counts as arrived, in centimetres; unset uses the locomotion's default. */
	TOptional<float> AcceptanceRadius;

	/** How the creature moves, a tag under Gait; an empty tag uses the locomotion's default. */
	FGameplayTag Gait;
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

	/** Where the move with this id stands. An id this locomotion never issued reads Failed, UnknownMove, with a warning and an ensure. */
	virtual FEcoMoveStatus GetStatus(const FEcoMoveId Id) const = 0;

	/** Stops the move with this id if it is the running one; otherwise does nothing. A default id is ignored; an id this locomotion never issued is refused with a warning and an ensure. */
	virtual void Stop(const FEcoMoveId Id) = 0;
};
