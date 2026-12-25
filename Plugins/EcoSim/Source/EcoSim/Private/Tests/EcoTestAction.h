// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#if WITH_TESTS

#include "EcoAction.h"
#include "EcoAgentState.h"
#include "GameplayTagContainer.h"
#include "EcoTestAction.generated.h"

/** What a test action's lifecycle calls did, kept by the test because the action itself is stateless. */
struct FEcoTestActionCalls
{
	/** Times Start ran. */
	int32 Starts = 0;

	/** Times Tick ran. */
	int32 Ticks = 0;

	/** Times End ran. */
	int32 Ends = 0;

	/** How the action ended the last time End ran. */
	EEcoActionEnd LastEnd = EEcoActionEnd::Succeeded;

	/** Whether instance data existed when End ran. */
	bool bHadInstanceDataAtEnd = false;

	/** Calls of the action in progress right now. */
	int32 CallsInProgress = 0;

	/** True if one call of the action ever ran while another was in progress, as End inside Tick would. */
	bool bCallInsideCall = false;
};

/** A test action's per-agent data: the ticks it has run. Hidden from the editor's struct pickers. */
USTRUCT(meta = (Hidden))
struct FEcoTestActionInstanceData
{
	GENERATED_BODY()

	/** Ticks run since it started. */
	int32 Ticks = 0;

	/** An object the running action holds, as a real one holds an asset it loaded; for the garbage collection tests. */
	UPROPERTY()
	TObjectPtr<UObject> Held;
};

/**
 * Finishes after a set number of ticks, succeeding or failing as told, and reports every lifecycle call.
 * Exists only in builds with tests, hidden from the editor's struct pickers.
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

	virtual FGameplayTag GetArrivalFact() const override
	{
		return ArrivalFact;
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

	/** Ticks before it finishes; 0 finishes in Start. */
	int32 TicksToFinish = 1;

	/** Fails with FailureReason instead of succeeding. */
	bool bFails = false;

	/** Blames its target for that failure. */
	bool bBlamesTarget = false;

	/** The reason it fails with when bFails is set; None tests an action that gives no reason. */
	FName FailureReason = TEXT("TestFailure");

	/** A need lowered to 0 when it succeeds, as a Drink relieves thirst; none if unset. */
	FGameplayTag NeedToRelieve;

	/** Whether it takes the agent to its target. */
	bool bGoesToTarget = false;

	/** Whether it works from wherever the agent stands, so a test needs a walk only when it says otherwise. */
	bool bWorksFromAfar = true;

	/** The fact that says the agent is at its target; none if unset. */
	FGameplayTag ArrivalFact;

	/** What it adds to its cost in a search; nothing if unset. */
	TFunction<float(const FEcoActionCostContext&)> ExtraCost;

	/** How good it says a target is; the base action's answer if unset. */
	TFunction<float(const FEcoTargetPriorityContext&)> TargetPriority;

	/** Whether it takes a better target after its plan was made. */
	bool bAcceptsNewTarget = false;

	/** Run inside Start, Tick or End, so a test can act from inside an action (remove its agent); none if unset. */
	TFunction<void(FEcoActionContext&)> OnStart;
	TFunction<void(FEcoActionContext&)> OnTick;
	TFunction<void(FEcoActionContext&)> OnEnd;

	/** Where the calls are counted; owned by the test, never null. */
	FEcoTestActionCalls* Calls = nullptr;

	/**
	 * An asset the action refers to, as a real one refers to its montage or sound; for the garbage collection tests.
	 */
	UPROPERTY()
	TObjectPtr<UObject> Asset;

private:
	/** Counts a call of the action as in progress while it lives, noting one made inside another. */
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

	/** Runs Callback with Context if it is set. */
	static void RunCallback(const TFunction<void(FEcoActionContext&)>& Callback, FEcoActionContext& Context)
	{
		if (Callback)
		{
			Callback(Context);
		}
	}

	/** The result it finishes with: failure if told to fail, otherwise success after relieving its need. */
	FEcoActionResult Finish(const FEcoActionContext& Context) const
	{
		if (bFails)
		{
			return bBlamesTarget ? FEcoActionResult::TargetFailed(FailureReason) : FEcoActionResult::Failed(FailureReason);
		}

		if (FEcoNeedState* const Need = Context.State.FindNeed(NeedToRelieve))
		{
			Need->Reduce(1.f, Context.Now);
		}

		return FEcoActionResult::Succeeded();
	}
};

#endif
