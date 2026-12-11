// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#if WITH_TESTS

#include "Containers/Array.h"
#include "Locomotion/EcoLocomotion.h"
#include "Locomotion/EcoMoveTracker.h"
#include "UObject/Object.h"
#include "EcoFakeLocomotion.generated.h"

/**
 * A locomotion for world-free tests: records every order and stop, and ends a move only when the test says.
 * Exists only in builds with tests, and is hidden from class pickers.
 */
UCLASS(Transient, Hidden, NotBlueprintable)
class UEcoFakeLocomotion : public UObject, public IEcoLocomotion
{
	GENERATED_BODY()

public:
	virtual FEcoMoveId MoveTo(const FEcoMoveRequest& Request) override
	{
		Requests.Add(Request);
		return Tracker.Begin();
	}

	virtual FEcoMoveStatus GetStatus(const FEcoMoveId Id) const override
	{
		return Tracker.GetStatus(Id);
	}

	virtual void Stop(const FEcoMoveId Id) override
	{
		Stops.Add(Id);
		Tracker.Stop(Id);
	}

	/** Finds no point, as a creature with nowhere to go. */
	virtual FEcoReachablePoint FindRandomReachablePoint(const float Radius) override
	{
		return FEcoReachablePoint{ .FailureReason = EcoMoveFailure::NoReachablePoint };
	}

	/** Ends the move with this id as arrived, as a real locomotion does when the creature gets there. */
	void Arrive(const FEcoMoveId Id)
	{
		Tracker.Arrive(Id);
	}

	/** Ends the move with this id as failed because of Reason. */
	void Fail(const FEcoMoveId Id, const FName Reason)
	{
		Tracker.Fail(Id, Reason);
	}

	/** Every order received, oldest first. */
	TArray<FEcoMoveRequest> Requests;

	/** Every id Stop was called with, oldest first. */
	TArray<FEcoMoveId> Stops;

private:
	/** The id rules every locomotion shares. */
	FEcoMoveTracker Tracker;
};

#endif
