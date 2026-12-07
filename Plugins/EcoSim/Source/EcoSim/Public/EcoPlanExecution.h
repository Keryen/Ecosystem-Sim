// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanCursor.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/NameTypes.h"

struct FEcoAgentState;
struct FEcoPlanScratch;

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

	/**
	 * Why the creature's last plan failed, for the debugger; None until one fails. Kept when a new plan starts, since a
	 * failure re-scores in the same frame; only the next failure replaces it.
	 */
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

	/**
	 * After a re-score, follows a plan for the best-ranked goal that scores above 0 and has a plan; that goal becomes the
	 * one the creature pursues. A running plan whose goal is reached before any better goal has a plan is kept, its
	 * action untouched; otherwise its running action is ended as aborted. Each goal tried without a plan is discouraged,
	 * and every goal tried keeps how its planning ended for the debugger. If no goal scoring above 0 has a plan, the
	 * creature pursues no goal. An empty plan means the goal has nothing left to do: it completes at once and asks for
	 * no re-score.
	 */
	ECOSIM_API void UpdatePlan(FEcoAgentState& State, FEcoPlanScratch& Scratch, const double Now);
}
