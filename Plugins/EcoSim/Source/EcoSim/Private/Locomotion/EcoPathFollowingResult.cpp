// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Locomotion/EcoPathFollowingResult.h"
#include "Navigation/PathFollowingComponent.h"

FEcoMoveStatus EcoNavMesh::ToMoveStatus(const FPathFollowingResult& Result)
{
	switch (Result.Code)
	{
	case EPathFollowingResult::Success:
		return FEcoMoveStatus{ EEcoMoveState::Arrived, NAME_None };
	case EPathFollowingResult::Blocked:
		return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::Stuck };
	case EPathFollowingResult::Invalid:
		return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::NoPath };
	case EPathFollowingResult::Aborted:
		if (Result.HasFlag(FPathFollowingResultFlags::InvalidPath))
		{
			// The path became unusable, as when a repath finds no path at all.
			return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::NoPath };
		}
		break;
	default:
		break;
	}

	// Any other abort, and OffPath, come from something else using the controller: this locomotion ends its own
	// moves in the tracker before it stops or replaces them.
	return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::Interrupted };
}
