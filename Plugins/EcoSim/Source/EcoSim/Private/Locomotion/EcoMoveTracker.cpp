// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Locomotion/EcoMoveTracker.h"
#include "EcoSimLog.h"

FEcoMoveId FEcoMoveTracker::Begin()
{
	++LatestId;
	LatestStatus = FEcoMoveStatus();
	return FEcoMoveId{ LatestId };
}

void FEcoMoveTracker::Arrive()
{
	End(FEcoMoveStatus{ EEcoMoveState::Arrived, NAME_None });
}

void FEcoMoveTracker::Fail(const FName Reason)
{
	End(FEcoMoveStatus{ EEcoMoveState::Failed, Reason });
}

bool FEcoMoveTracker::Stop(const FEcoMoveId Id)
{
	const bool bStopsCurrentMove = Id.Value == LatestId && IsMoving();
	if (bStopsCurrentMove)
	{
		Fail(EcoMoveFailure::Stopped);
	}

	return bStopsCurrentMove;
}

FEcoMoveStatus FEcoMoveTracker::GetStatus(const FEcoMoveId Id) const
{
	const bool bNeverIssued = !Id.IsValid() || Id.Value > LatestId;
	if (bNeverIssued)
	{
		const FString Message = FString::Printf(TEXT("EcoSim: move %u was never issued by this locomotion."), Id.Value);
		// The warning repeats for every refusal; the ensure, with its callstack, fires once per session.
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
		return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::UnknownMove };
	}

	if (Id.Value < LatestId)
	{
		return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::Replaced };
	}

	return LatestStatus;
}

bool FEcoMoveTracker::IsMoving() const
{
	return LatestId != 0 && LatestStatus.State == EEcoMoveState::Moving;
}

void FEcoMoveTracker::End(const FEcoMoveStatus& Final)
{
	if (IsMoving())
	{
		LatestStatus = Final;
	}
}
