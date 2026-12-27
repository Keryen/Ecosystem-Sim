// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanTypes.h"

/** State of a plan that is being followed. */
enum class EEcoPlanProgress : uint8
{
	/** One of its actions is the current one. */
	Running,

	/** Every action succeeded, or the plan was empty. */
	Completed,

	/** An action failed, so the plan was abandoned. */
	Failed,
};

/**
 * Keeps track of the current step of a plan. It does not run the actions:
 * its owner does, and reports how each one ended by calling Advance or Fail.
 */
struct ECOPLANNER_API FEcoPlanCursor
{
	/** A cursor with no plan. It counts as completed. */
	FEcoPlanCursor() = default;

	/** Starts at the first action of Plan. An empty plan completes at once. */
	explicit FEcoPlanCursor(const FEcoPlanActionIndices& Plan);

	/** Returns the action to run now, or INDEX_NONE if the plan is not running. */
	FEcoActionIndex GetCurrentAction() const;

	/** Whether the plan is running, completed or failed. */
	EEcoPlanProgress GetProgress() const;

	/** Returns the index of the current or failed step. Once the plan completes, it is the number of steps. */
	int32 GetStep() const;

	/** Returns every action of the plan in execution order, including finished ones. */
	TConstArrayView<FEcoActionIndex> GetActions() const;

	/** The current action succeeded: moves to the next one, or completes the plan. Ignored if not running. */
	void Advance();

	/** The current action failed, so the plan fails. Ignored if not running. */
	void Fail();

private:
	/** The plan's actions in execution order. */
	FEcoPlanActionIndices Actions;

	/** Index of the current step in Actions. */
	int32 Step = 0;

	/** Whether the plan is running, completed or failed. */
	EEcoPlanProgress Progress = EEcoPlanProgress::Completed;
};
