// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoFactRegistry.h"
#include "UObject/NameTypes.h"

/**
 * Position of an action in the array handed to the planner. Not interchangeable with FEcoFactId, though both are int32.
 */
using FEcoActionIndex = int32;

/**
 * An action as the planner sees it: the facts it needs true or false, the facts it makes true or false, and its cost.
 */
struct ECOPLANNER_API FEcoPlanAction
{
	/** Name for test messages and debugging; not used by the search. */
	FName DebugName;

	/** Facts that must be true before the action can run. */
	TArray<FEcoFactId> PreconditionsTrue;

	/** Facts that must be false before the action can run. */
	TArray<FEcoFactId> PreconditionsFalse;

	/** Facts that are true after the action has run. */
	TArray<FEcoFactId> EffectsTrue;

	/** Facts that are false after the action has run. A fact in both EffectsTrue and EffectsFalse ends up true. */
	TArray<FEcoFactId> EffectsFalse;

	/** Planning cost, above 0; a request may give another. The search sums the costs of a plan's actions. */
	float Cost = 1.f;

	/** True if the search must also ask FEcoPlanRequest::WorldCheck before using the action. */
	bool bHasWorldCheck = false;
};
