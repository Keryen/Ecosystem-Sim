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

	/** Where the move stands; one under way waits for WaitReason. */
	virtual FEcoMoveStatus GetStatus(const FEcoMoveId Id) const override
	{
		FEcoMoveStatus Status = Tracker.GetStatus(Id);
		if (Status.State == EEcoMoveState::Moving)
		{
			Status.WaitReason = WaitReason;
		}

		return Status;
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

	/** Records Radius and gives the next answer the test set in Points; with none left, finds no point. */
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

	/** Records Point and gives the answer the test set for it in ReachAnswers; Reachable for any other point. */
	virtual FEcoReachTest CanReach(const FVector& Point) override
	{
		ReachQueries.Add(Point);
		const FEcoReachTest* const Answer = ReachAnswers.Find(Point);
		return Answer ? *Answer : FEcoReachTest{ .Result = EEcoReach::Reachable };
	}

	/** Whether Point is within ArrivalDistance of Location, which only the test changes: no move of this one does. */
	virtual bool IsAt(const FVector& Point) const override
	{
		return Location.IsSet() && FVector::Dist(*Location, Point) <= ArrivalDistance;
	}

	/** Ends the move with this id as arrived, as a real locomotion does when the agent gets there. */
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

	/** Why every order fails as soon as it is given, as a real locomotion refuses one; None accepts them. */
	FName Refusal;

	/** Why a move under way stands still, as a real locomotion says; None while it walks. */
	FName WaitReason;

	/** True to end every accepted order as arrived as soon as it is given, as when the agent is already there. */
	bool bArrivesAtOnce = false;

	/** The id each order received, in the same order as Requests. */
	TArray<FEcoMoveId> Moves;

	/** Every id Stop was called with, oldest first. */
	TArray<FEcoMoveId> Stops;

	/** The answers the point query gives, first one first: a point, or why there is none. */
	TArray<FEcoReachablePoint> Points;

	/** Every radius the point query was asked with, oldest first. */
	TArray<float> PointRadii;

	/** Where the agent stands, for IsAt; unset is at no point. Tests set the state's own Location with it. */
	TOptional<FVector> Location;

	/** How close to a point counts as being there, in centimetres. */
	double ArrivalDistance = 50.0;

	/** The reach test's answer for each point the test sets; points not here are reachable. */
	TMap<FVector, FEcoReachTest> ReachAnswers;

	/** Every point the reach test was asked about, oldest first. */
	TArray<FVector> ReachQueries;

private:
	/** The id rules every locomotion shares. */
	FEcoMoveTracker Tracker;
};

#endif
