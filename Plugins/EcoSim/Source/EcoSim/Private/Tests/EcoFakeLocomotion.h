// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#if WITH_TESTS

#include "Containers/Array.h"
#include "Containers/Map.h"
#include "Locomotion/EcoLocomotion.h"
#include "Locomotion/EcoMoveTracker.h"
#include "UObject/Object.h"
#include "EcoFakeLocomotion.generated.h"

/**
 * A locomotion for tests without a world. It records every order and stop, and a move ends only when the test says so.
 * It exists only in builds with tests, and class pickers do not show it.
 */
UCLASS(Transient, Hidden, NotBlueprintable)
class UEcoFakeLocomotion : public UObject, public IEcoLocomotion
{
	GENERATED_BODY()

public:
	virtual FEcoMoveId MoveTo(const FEcoMoveRequest& Request) override
	{
		Requests.Add(Request);
		const FEcoMoveId Id = Tracker.Begin();
		Moves.Add(Id);
		if (!Refusal.IsNone())
		{
			Tracker.Fail(Id, Refusal);
		}
		else if (bArrivesAtOnce)
		{
			Tracker.Arrive(Id);
		}

		return Id;
	}

	virtual FEcoMoveStatus GetStatus(const FEcoMoveId Id) const override
	{
		return Tracker.GetStatus(Id);
	}

	virtual FEcoMoveId GetLatestMove() const override
	{
		return Tracker.GetLatest();
	}

	virtual void Stop(const FEcoMoveId Id) override
	{
		Stops.Add(Id);
		Tracker.Stop(Id);
	}

	/** Records Radius and returns the next answer in Points, or no point if none is left. */
	virtual FEcoReachablePoint FindRandomReachablePoint(const float Radius) override
	{
		PointRadii.Add(Radius);
		if (Points.IsEmpty())
		{
			return FEcoReachablePoint{ .FailureReason = EcoMoveFailure::NoReachablePoint };
		}

		const FEcoReachablePoint Next = Points[0];
		Points.RemoveAt(0);
		return Next;
	}

	/** Records Point and returns the answer that ReachAnswers has for it, or Reachable if it has none. */
	virtual FEcoReachTest CanReach(const FVector& Point) override
	{
		ReachQueries.Add(Point);
		const FEcoReachTest* const Answer = ReachAnswers.Find(Point);
		return Answer ? *Answer : FEcoReachTest{ .Result = EEcoReach::Reachable };
	}

	/** True if Point is within ArrivalDistance of Location. Only the test changes Location: moves do not. */
	virtual bool IsAt(const FVector& Point) const override
	{
		return Location.IsSet() && FVector::Dist(*Location, Point) <= ArrivalDistance;
	}

	/** Ends the move with this id as arrived. */
	void Arrive(const FEcoMoveId Id)
	{
		Tracker.Arrive(Id);
	}

	/** Ends the move with this id as failed because of Reason. */
	void Fail(const FEcoMoveId Id, const FName Reason)
	{
		Tracker.Fail(Id, Reason);
	}

	/** Every order received, from oldest to newest. */
	TArray<FEcoMoveRequest> Requests;

	/** Why every order fails as soon as it is given; None to accept them. */
	FName Refusal;

	/** True to end every accepted order as arrived as soon as it is given. */
	bool bArrivesAtOnce = false;

	/** The id that each order got, in the order of Requests. */
	TArray<FEcoMoveId> Moves;

	/** Every id that Stop was called with, from oldest to newest. */
	TArray<FEcoMoveId> Stops;

	/** The answers FindRandomReachablePoint gives, in this order: a point, or why there is none. */
	TArray<FEcoReachablePoint> Points;

	/** Every radius that FindRandomReachablePoint was called with, from oldest to newest. */
	TArray<float> PointRadii;

	/** Where the agent stands, for IsAt; unset is at no point. Tests also set the state's own Location. */
	TOptional<FVector> Location;

	/** How close to a point counts as being there, in centimetres. */
	double ArrivalDistance = 50.0;

	/** The answer CanReach gives for each point. Points not listed are reachable. */
	TMap<FVector, FEcoReachTest> ReachAnswers;

	/** Every point that CanReach was asked about, from oldest to newest. */
	TArray<FVector> ReachQueries;

private:
	/** Gives out the move ids and holds the state of the latest move. */
	FEcoMoveTracker Tracker;
};

#endif
