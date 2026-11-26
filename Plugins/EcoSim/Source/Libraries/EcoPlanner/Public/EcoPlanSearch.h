// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanTypes.h"

namespace EcoPlanner
{
	/** Cheapest sequence of actions that makes the goal true from the current state, by regressive A*. Deterministic. */
	ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request);
}
