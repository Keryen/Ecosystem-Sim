// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanCursor.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/NameTypes.h"

struct FEcoAgentState;

/** The plan a creature is following, and the action of it that is running. */
struct ECOSIM_API FEcoRunningPlan
{
	/** The goal the plan serves, as an index into the creature's goal definitions; INDEX_NONE with no plan. */
	int32 Goal = INDEX_NONE;

	/** Where the creature is in the plan. A default cursor has completed, so a creature with no plan runs nothing. */
	FEcoPlanCursor Cursor;

	/** True from the moment the cursor's current action starts until it ends. */
	bool bActionStarted = false;

	/** The running action's data, of the type the action declares; empty while no action runs or if it needs none. */
	FInstancedStruct InstanceData;

	/** Why the plan's action failed, for the debugger; None unless it failed. */
	FName FailureReason;
};

namespace EcoPlanExecution
{
	/**
	 * Runs the creature's plan for one frame: starts the current action, or ticks it if it already started. An action
	 * that finishes is ended; on success its effects are applied and the next action starts in the same frame, on
	 * failure the plan fails and its goal is discouraged. A plan that ends asks for a goal re-score now.
	 */
	ECOSIM_API void Tick(FEcoAgentState& State, const double Now, const float DeltaSeconds);
}
