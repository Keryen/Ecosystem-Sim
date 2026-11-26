// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanScratch.h"
#include "EcoPlanTypes.h"

namespace EcoPlanner
{
	/**
	 * Cheapest sequence of actions that makes the goal true from the current state, by regressive A*. Deterministic.
	 * Equal-cost ties go to the node created first, so the result depends on the order of Request.Actions.
	 */
	ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request);

	/** As Plan(Request), reusing the caller's scratch memory instead of allocating its own. */
	ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request, FEcoPlanScratch& Scratch);
}
