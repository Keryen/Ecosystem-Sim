// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#if WITH_TESTS

#include "Containers/Array.h"
#include "Locomotion/EcoLocomotion.h"
#include "Locomotion/EcoMoveTracker.h"
#include "UObject/Object.h"
#include "EcoFakeLocomotion.generated.h"

/**
 * A locomotion for world-free tests: records every order and stop, and ends the current move only when the test says.
 * Exists only in builds with tests, and is hidden from class pickers.
 */
UCLASS(Transient, HideDropdown, NotBlueprintable)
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

	/** Ends the current move as arrived, as a real locomotion does when the creature gets there. */
	void Arrive()
	{
		Tracker.Arrive();
	}

	/** Ends the current move as failed because of Reason. */
	void Fail(const FName Reason)
	{
		Tracker.Fail(Reason);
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
