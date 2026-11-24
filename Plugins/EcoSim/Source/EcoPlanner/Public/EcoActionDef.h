// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoFactRegistry.h"
#include "UObject/NameTypes.h"

/** Position of an action in the array handed to the planner. Not interchangeable with FEcoFactId, though both are int32. */
using FEcoActionIndex = int32;

/**
 * An action as the planner sees it: which facts it needs, which facts it makes true, and what it costs.
 * Built from a species asset's FEcoAction by EcoSim; the planner never sees the asset itself.
 */
struct ECOPLANNER_API FEcoActionDef
{
	/** Name shown in test messages and, later, in the debugger. Not used by the search. */
	FName DebugName;

	/** Facts that must be true before the action can run. */
	TArray<FEcoFactId> Preconditions;

	/** Facts that are true after the action has run. */
	TArray<FEcoFactId> Effects;

	/** Planning cost; must be greater than zero. The search sums the costs of a plan's actions. */
	float Cost = 1.f;
};
