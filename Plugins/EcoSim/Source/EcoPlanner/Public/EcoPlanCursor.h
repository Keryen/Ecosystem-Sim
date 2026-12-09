// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanTypes.h"

/** Where a plan stands while it is followed. */
enum class EEcoPlanProgress : uint8
{
	/** An action of the plan is current. */
	Running,

	/** Every action succeeded, or there was nothing to do. */
	Completed,

	/** An action failed; the plan is abandoned. */
	Failed,
};

/**
 * Steps through a plan for whoever executes it: the current action, then the next one each time an action succeeds,
 * until the plan completes or an action fails. Knows nothing about how actions run.
 */
struct ECOPLANNER_API FEcoPlanCursor
{
	/** A cursor with no plan: completed, with no current action. */
	FEcoPlanCursor() = default;

	/** Starts following Plan; an empty plan is completed at once. */
	explicit FEcoPlanCursor(const FEcoPlanActionIndices& Plan);

	/** The action to run now, or INDEX_NONE unless the plan is running. */
	FEcoActionIndex GetCurrentAction() const;

	/** Whether the plan is running, completed or failed. */
	EEcoPlanProgress GetProgress() const;

	/** Index of the current step, or of the step that failed; equals the plan's length once it completes. */
	int32 GetStep() const;

	/** Every action of the plan in execution order, finished steps included; empty with no plan. */
	TConstArrayView<FEcoActionIndex> GetActions() const;

	/** The current action succeeded: moves to the next one, or completes the plan. Does nothing unless running. */
	void Advance();

	/** The current action failed: the plan fails. Does nothing unless running. */
	void Fail();

private:
	/** The plan's actions in execution order. */
	FEcoPlanActionIndices Actions;

	/** Index into Actions of the current step. */
	int32 Step = 0;

	/** Where the plan stands. */
	EEcoPlanProgress Progress = EEcoPlanProgress::Completed;
};
