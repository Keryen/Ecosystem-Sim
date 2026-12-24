// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanTrace.h"
#include "EcoPlanTypes.h"

namespace EcoPlanner
{
	/**
	 * Cheapest sequence of actions that makes the goal true from the current state,
	 * by regressive A*. Deterministic. Equal-cost ties go to the plan with fewer actions,
	 * then to the node created first (actions are tried in array order).
	 * Allocates its memory on every call; to search repeatedly, pass a scratch.
	 */
	ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request);

	/** As Plan(Request), reusing the caller's scratch memory; OutTrace, if given, receives the search's steps. */
	ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request, FEcoPlanScratch& Scratch, FEcoPlanTrace* OutTrace = nullptr);
}
