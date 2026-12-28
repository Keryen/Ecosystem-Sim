// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#if WITH_TESTS

#include "EcoAction.h"
#include "EcoAgentState.h"
#include "GameplayTagContainer.h"
#include "EcoTestAction.generated.h"

/** Records the calls that a test action gets. The test owns it, because actions are stateless. */
struct FEcoTestActionCalls
{
	/** How many times Start ran. */
	int32 Starts = 0;

	/** How many times Tick ran. */
	int32 Ticks = 0;

	/** How many times End ran. */
	int32 Ends = 0;

	/** How the action ended the last time. */
	EEcoActionEnd LastEnd = EEcoActionEnd::Succeeded;

	/** True if instance data existed when End ran. */
	bool bHadInstanceDataAtEnd = false;

	/** Calls of the action that are running now. */
	int32 CallsInProgress = 0;

	/** True if a call of the action ever ran inside another, as End inside Tick would. */
	bool bCallInsideCall = false;
};

/** The per-agent data of a test action. The editor's struct pickers do not show it. */
USTRUCT(meta = (Hidden))
struct FEcoTestActionInstanceData
{
	GENERATED_BODY()

	/** How many ticks it has run since it started. */
	int32 Ticks = 0;

	/** An object that the running action holds, for the garbage collection tests. */
	UPROPERTY()
	TObjectPtr<UObject> Held;
};

/**
 * An action that succeeds or fails after a set number of ticks and records every call.
 * It exists only in builds with tests, and the editor's struct pickers do not show it.
 */
USTRUCT(meta = (Hidden))
struct FEcoTestAction : public FEcoAction
{
	GENERATED_BODY()

	virtual const UScriptStruct* GetInstanceDataType() const override
	{
		return FEcoTestActionInstanceData::StaticStruct();
	}

	virtual bool GoesToTarget() const override
	{
		return bGoesToTarget;
	}

	virtual bool WorksFromAfar() const override
	{
		return bWorksFromAfar;
	}

	virtual float GetExtraCost(const FEcoActionCostContext& Context) const override
	{
		return ExtraCost ? ExtraCost(Context) : 0.f;
	}

	virtual float GetTargetPriority(const FEcoTargetPriorityContext& Context) const override
	{
		return TargetPriority ? TargetPriority(Context) : FEcoAction::GetTargetPriority(Context);
	}

	virtual bool AcceptsNewTarget() const override
	{
		return bAcceptsNewTarget;
	}

	virtual FEcoActionResult Start(FEcoActionContext& Context) const override
	{
		++Calls->Starts;
		const FCallScope Scope(*Calls);
		RunCallback(OnStart, Context);
		return TicksToFinish == 0 ? Finish(Context) : FEcoActionResult::Running();
	}

	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override
	{
		++Calls->Ticks;
		const FCallScope Scope(*Calls);
		RunCallback(OnTick, Context);
		const int32 Ticks = ++Context.GetInstanceData<FEcoTestActionInstanceData>().Ticks;
		return Ticks >= TicksToFinish ? Finish(Context) : FEcoActionResult::Running();
	}

	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const override
	{
		++Calls->Ends;
		const FCallScope Scope(*Calls);
		Calls->LastEnd = How;
		Calls->bHadInstanceDataAtEnd = Context.InstanceData.IsValid();
		RunCallback(OnEnd, Context);
	}

	/** How many ticks it takes to finish. With 0, it finishes in Start. */
	int32 TicksToFinish = 1;

	/** True to fail with FailureReason instead of succeeding. */
	bool bFails = false;

	/** True to blame its target when it fails. */
	bool bBlamesTarget = false;

	/** True to be interrupted, for FailureReason, instead of succeeding. */
	bool bIsInterrupted = false;

	/** The reason it fails or is interrupted with. None tests an action that gives no reason. */
	FName FailureReason = TEXT("TestFailure");

	/** The need that it lowers to 0 when it succeeds; none if unset. */
	FGameplayTag NeedToRelieve;

	/** True if it takes the agent to its target. */
	bool bGoesToTarget = false;

	/** True if it works from wherever the agent stands. By default it does, so that most tests need no walk. */
	bool bWorksFromAfar = true;

	/** What it adds to its Cost in a search; nothing if unset. */
	TFunction<float(const FEcoActionCostContext&)> ExtraCost;

	/** The priority it gives a target; the base action's answer if unset. */
	TFunction<float(const FEcoTargetPriorityContext&)> TargetPriority;

	/** True if it can change to a better target after its plan was made. */
	bool bAcceptsNewTarget = false;

	/** Run inside Start, Tick and End, so that a test can do something from inside an action; none if unset. */
	TFunction<void(FEcoActionContext&)> OnStart;
	TFunction<void(FEcoActionContext&)> OnTick;
	TFunction<void(FEcoActionContext&)> OnEnd;

	/** Where its calls are recorded. The test owns it, and it is never null. */
	FEcoTestActionCalls* Calls = nullptr;

	/** An asset that the action refers to, for the garbage collection tests. */
	UPROPERTY()
	TObjectPtr<UObject> Asset;

private:
	/** Counts a call of the action as running while it exists, and records if it is inside another. */
	struct FCallScope
	{
		explicit FCallScope(FEcoTestActionCalls& InCalls)
			: Calls(InCalls)
		{
			++Calls.CallsInProgress;
			Calls.bCallInsideCall = Calls.bCallInsideCall || Calls.CallsInProgress > 1;
		}

		~FCallScope()
		{
			--Calls.CallsInProgress;
		}

		FEcoTestActionCalls& Calls;
	};

	/** Calls Callback with Context if it is set. */
	static void RunCallback(const TFunction<void(FEcoActionContext&)>& Callback, FEcoActionContext& Context)
	{
		if (Callback)
		{
			Callback(Context);
		}
	}

	/** Returns the result it finishes with, as bFails and bIsInterrupted say. It lowers its need only if it succeeds. */
	FEcoActionResult Finish(const FEcoActionContext& Context) const
	{
		if (bFails)
		{
			return bBlamesTarget ? FEcoActionResult::TargetFailed(FailureReason) : FEcoActionResult::Failed(FailureReason);
		}

		if (bIsInterrupted)
		{
			return FEcoActionResult::Interrupted(FailureReason);
		}

		if (FEcoNeedState* const Need = Context.State.FindNeed(NeedToRelieve))
		{
			Need->Reduce(1.f, Context.Now);
		}

		return FEcoActionResult::Succeeded();
	}
};

#endif
