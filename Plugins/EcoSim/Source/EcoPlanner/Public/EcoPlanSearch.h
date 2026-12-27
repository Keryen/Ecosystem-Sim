// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanTrace.h"
#include "EcoPlanTypes.h"

namespace EcoPlanner
{
	/**
	 * Finds the cheapest sequence of actions that makes the goal true,
	 * with an A* search that runs backwards from the goal.
	 * The same request always gives the same plan. If two plans cost the same,
	 * the one with fewer actions wins, then the one found first, trying actions in array order.
	 * It allocates memory on every call. To plan often, use the version that takes a scratch.
	 */
	ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request);

	/** Same as above, but reuses the memory in Scratch. If OutTrace is given, it records the steps of the search. */
	ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request, FEcoPlanScratch& Scratch, FEcoPlanTrace* OutTrace = nullptr);
}
