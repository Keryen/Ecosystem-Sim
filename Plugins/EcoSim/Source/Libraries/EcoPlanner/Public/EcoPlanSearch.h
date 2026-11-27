// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanTrace.h"
#include "EcoPlanTypes.h"

namespace EcoPlanner
{
	/**
	 * Cheapest sequence of actions that makes the goal true from the current state, by regressive A*. Deterministic.
	 * Equal-cost ties go to the node created first, so the result depends on the order of Request.Actions.
	 */
	ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request);

	/** As Plan(Request), reusing the caller's scratch memory; OutTrace, if given, receives the search's steps. */
	ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request, FEcoPlanScratch& Scratch, FEcoPlanTrace* OutTrace = nullptr);
}
