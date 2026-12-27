// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoFactRegistry.h"
#include "UObject/NameTypes.h"

/** Index of an action in the array given to the planner. */
using FEcoActionIndex = int32;

/** An action as the planner sees it: what it needs, what it changes and what it costs. */
struct ECOPLANNER_API FEcoPlanAction
{
	/** Name used in logs and tests; the search ignores it. */
	FName DebugName;

	/** Facts that must be true before the action can run. */
	TArray<FEcoFactId> PreconditionsTrue;

	/** Facts that must be false before the action can run. */
	TArray<FEcoFactId> PreconditionsFalse;

	/** Facts that become true when the action has run. */
	TArray<FEcoFactId> EffectsTrue;

	/** Facts that become false when the action has run. A fact also in EffectsTrue ends up true. */
	TArray<FEcoFactId> EffectsFalse;

	/** Must be above 0. The search looks for the plan with the lowest total. A request can override it. */
	float Cost = 1.f;
};
