// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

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
};

/** A test action's per-creature data: the ticks it has run. */
USTRUCT()
struct FEcoTestActionInstanceData
{
	GENERATED_BODY()

	/** Ticks run since it started. */
	int32 Ticks = 0;
};

/** Finishes after a set number of ticks, succeeding or failing as told, and reports every lifecycle call. */
USTRUCT()
struct FEcoTestAction : public FEcoAction
{
	GENERATED_BODY()

	virtual const UScriptStruct* GetInstanceDataType() const override
	{
		return FEcoTestActionInstanceData::StaticStruct();
	}

	virtual FEcoActionResult Start(FEcoActionContext& Context) const override
	{
		++Calls->Starts;
		return TicksToFinish == 0 ? Finish(Context) : FEcoActionResult::Running();
	}

	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override
	{
		++Calls->Ticks;
		const int32 Ticks = ++Context.GetInstanceData<FEcoTestActionInstanceData>().Ticks;
		return Ticks >= TicksToFinish ? Finish(Context) : FEcoActionResult::Running();
	}

	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const override
	{
		++Calls->Ends;
		Calls->LastEnd = How;
		Calls->bHadInstanceDataAtEnd = Context.InstanceData.IsValid();
	}

	/** Ticks before it finishes; 0 finishes in Start. */
	int32 TicksToFinish = 1;

	/** Fails with reason TestFailure instead of succeeding. */
	bool bFails = false;

	/** A need lowered to 0 when it succeeds, as a Drink relieves thirst; none if unset. */
	FGameplayTag NeedToRelieve;

	/** Where the calls are counted; owned by the test, never null. */
	FEcoTestActionCalls* Calls = nullptr;

private:
	/** The result it finishes with: failure if told to fail, otherwise success after relieving its need. */
	FEcoActionResult Finish(const FEcoActionContext& Context) const
	{
		if (bFails)
		{
			return FEcoActionResult::Failed(TEXT("TestFailure"));
		}

		if (FEcoNeedState* const Need = Context.State.FindNeed(NeedToRelieve))
		{
			Need->Reduce(1.f, Context.Now);
		}

		return FEcoActionResult::Succeeded();
	}
};
