// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Locomotion/EcoMoveTracker.h"
#include "EcoSimLog.h"

namespace
{
	/** Logs a warning about an id that the tracker never issued, and returns its text for the caller's ensure. */
	FString ReportNeverIssued(const TCHAR* Call, const FEcoMoveId Id, const FString& OwnerName)
	{
		const FString Whose = OwnerName.IsEmpty() ? FString(TEXT("this locomotion")) : OwnerName + TEXT("'s locomotion");
		const FString Message = FString::Printf(TEXT("EcoSim: %s was given move %u, which %s never issued."), Call, Id.Value, *Whose);
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
		return Message;
	}
}

FEcoMoveId FEcoMoveTracker::Begin()
{
	++LatestId;
	LatestStatus = FEcoMoveStatus();
	return FEcoMoveId{ LatestId };
}

// Each function has its own ensure, so that its callstack shows who called it.
// It fires once per session, while the warning is logged every time.

bool FEcoMoveTracker::Arrive(const FEcoMoveId Id)
{
	if (!Id.IsValid() || IsPastLatest(Id))
	{
		const FString Message = ReportNeverIssued(TEXT("Arrive"), Id, OwnerName);
		ensureMsgf(false, TEXT("%s"), *Message);
		return false;
	}

	return End(Id, FEcoMoveStatus{ EEcoMoveState::Arrived, NAME_None });
}

bool FEcoMoveTracker::Fail(const FEcoMoveId Id, const FName Reason)
{
	if (!Id.IsValid() || IsPastLatest(Id))
	{
		const FString Message = ReportNeverIssued(TEXT("Fail"), Id, OwnerName);
		ensureMsgf(false, TEXT("%s"), *Message);
		return false;
	}

	return End(Id, FEcoMoveStatus{ EEcoMoveState::Failed, Reason });
}

bool FEcoMoveTracker::Stop(const FEcoMoveId Id)
{
	// An action that never ordered a move can still stop its default id, so only an id past the latest is wrong.
	if (IsPastLatest(Id))
	{
		const FString Message = ReportNeverIssued(TEXT("Stop"), Id, OwnerName);
		ensureMsgf(false, TEXT("%s"), *Message);
		return false;
	}

	const bool bStopsCurrentMove = Id.Value == LatestId && IsMoving();
	if (bStopsCurrentMove)
	{
		Fail(Id, EcoMoveFailure::Stopped);
	}

	return bStopsCurrentMove;
}

FEcoMoveStatus FEcoMoveTracker::GetStatus(const FEcoMoveId Id) const
{
	if (!Id.IsValid() || IsPastLatest(Id))
	{
		const FString Message = ReportNeverIssued(TEXT("GetStatus"), Id, OwnerName);
		ensureMsgf(false, TEXT("%s"), *Message);
		return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::UnknownMove };
	}

	if (Id.Value < LatestId)
	{
		return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::Replaced };
	}

	return LatestStatus;
}

void FEcoMoveTracker::SetOwnerName(const FString& Name)
{
	OwnerName = Name;
}

bool FEcoMoveTracker::IsPastLatest(const FEcoMoveId Id) const
{
	return Id.Value > LatestId;
}

bool FEcoMoveTracker::IsMoving() const
{
	return LatestId != 0 && LatestStatus.State == EEcoMoveState::Moving;
}

FEcoMoveId FEcoMoveTracker::GetLatest() const
{
	return FEcoMoveId{ LatestId };
}

bool FEcoMoveTracker::End(const FEcoMoveId Id, const FEcoMoveStatus& Final)
{
	const bool bEndsCurrentMove = Id.Value == LatestId && IsMoving();
	if (bEndsCurrentMove)
	{
		LatestStatus = Final;
	}

	return bEndsCurrentMove;
}
