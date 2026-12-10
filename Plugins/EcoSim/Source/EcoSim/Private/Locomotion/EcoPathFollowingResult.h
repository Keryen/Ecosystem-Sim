// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Locomotion/EcoMoveTypes.h"

struct FPathFollowingResult;

namespace EcoNavMesh
{
	/** The status a path-following result gives the move it ends: Arrived, or Failed with the reason the debugger shows. */
	FEcoMoveStatus ToMoveStatus(const FPathFollowingResult& Result);
}
