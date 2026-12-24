// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Locomotion/EcoMoveTypes.h"

namespace EcoMoveFailure
{
	const FName NoPath(TEXT("NoPath"));
	const FName Stuck(TEXT("Stuck"));
	const FName TargetGone(TEXT("TargetGone"));
	const FName Replaced(TEXT("Replaced"));
	const FName Stopped(TEXT("Stopped"));
	const FName Interrupted(TEXT("Interrupted"));
	const FName UnknownMove(TEXT("UnknownMove"));
	const FName NoReachablePoint(TEXT("NoReachablePoint"));
	const FName NoLocomotion(TEXT("NoLocomotion"));
	const FName NoTarget(TEXT("NoTarget"));
}

namespace EcoMoveWait
{
	const FName MovementLocked(TEXT("MovementLocked"));
}
