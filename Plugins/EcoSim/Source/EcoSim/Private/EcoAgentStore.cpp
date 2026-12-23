// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentStore.h"
#include "AbilitySystemComponent.h"
#include "EcoGoalSelection.h"
#include "EcoNeedDefinition.h"
#include "EcoSimLog.h"
#include "GameFramework/Actor.h"

FEcoAgentHandle FEcoAgentStore::Add(FEcoAgentDefinitions Definitions, const double Now, IEcoLocomotion* const Locomotion, UAbilitySystemComponent* const ASC, const AActor* const Actor)
{
	if (MustAddWait())
	{
		// The creature takes the next slot past the end once held changes are applied; new slots start at generation 1.
		const int32 Index = Slots.Num() + PendingAdds.Num();
		PendingAdds.Add({ Index, MoveTemp(Definitions), Now, Locomotion, ASC, Actor });
		return { Index, 1 };
	}

	const int32 Index = FreeSlots.IsEmpty() ? Slots.AddDefaulted() : FreeSlots.Pop(EAllowShrinking::No);
	Occupy(Index, MoveTemp(Definitions), Now, Locomotion, ASC, Actor);
	return { Index, Slots[Index].Generation };
}

bool FEcoAgentStore::Remove(const FEcoAgentHandle Handle)
{
	// A pending creature's slot is new, so its generation is 1; a handle with another generation never named it.
	FPendingAdd* const Pending = PendingAdds.FindByPredicate([&Handle](const FPendingAdd& Candidate) { return Candidate.Index == Handle.Index && Handle.Generation == 1; });
	if (Pending)
	{
		const bool bWasLive = !Pending->bCancelled;
		Pending->bCancelled = true;
		return bWasLive;
	}

	// Find skips a creature already removed during this hold, so it is listed once.
	if (!Find(Handle))
	{
		return false;
	}

	if (!AreChangesHeld() && !MustWaitForActionCall(Handle.Index))
	{
		Vacate(Handle.Index);
		return true;
	}

	Slots[Handle.Index].bRemoving = true;
	PendingRemovals.Add(Handle);
	return true;
}

FEcoAgentState* FEcoAgentStore::Find(const FEcoAgentHandle Handle)
{
	if (!Slots.IsValidIndex(Handle.Index))
	{
		return nullptr;
	}

	FSlot& Slot = Slots[Handle.Index];
	const bool bIsLive = Slot.bInUse && !Slot.bRemoving && Slot.Generation == Handle.Generation;
	return bIsLive ? &Slot.State : nullptr;
}

const FEcoAgentState* FEcoAgentStore::Find(const FEcoAgentHandle Handle) const
{
	return const_cast<FEcoAgentStore*>(this)->Find(Handle);
}

int32 FEcoAgentStore::Num() const
{
	return Slots.Num() - FreeSlots.Num() - PendingRemovals.Num();
}

void FEcoAgentStore::HoldChanges(const TFunctionRef<void()> Body)
{
	++HoldDepth;
	Body();
	--HoldDepth;
	if (HoldDepth == 0)
	{
		ApplyPending();
	}
}

void FEcoAgentStore::ForEach(const TFunctionRef<void(FEcoAgentState&)> Visit)
{
	// Inside a removal's End, the loop could not tell its own changes from the removal's.
	if (AreChangesHeld())
	{
		// Every skipped loop leaves all creatures un-updated for a frame, so each one is logged, not only the first.
		const TCHAR* const Message = TEXT("EcoSim: the creature store's loop started inside another loop or a removal; it was skipped.");
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), Message);
		ensureMsgf(false, TEXT("%s"), Message);
		return;
	}

	HoldChanges([this, Visit]
	{
		for (FSlot& Slot : Slots)
		{
			// Checked at each slot's turn, so a creature removed earlier in the hold is skipped.
			if (Slot.bInUse && !Slot.bRemoving)
			{
				Visit(Slot.State);
			}
		}
	});
}

void FEcoAgentStore::Occupy(const int32 Index, FEcoAgentDefinitions InDefinitions, const double Now, const TWeakInterfacePtr<IEcoLocomotion>& Locomotion, const TWeakObjectPtr<UAbilitySystemComponent>& ASC, const TWeakObjectPtr<const AActor>& Actor)
{
	FSlot& Slot = Slots[Index];
	Slot.bInUse = true;
	Slot.State.Handle = { Index, Slot.Generation };
	Slot.State.Definitions = MoveTemp(InDefinitions);
	const FEcoAgentDefinitions& Definitions = Slot.State.Definitions;
	Slot.State.Locomotion = Locomotion;
	Slot.State.ASC = ASC;
	Slot.State.Actor = Actor;
	Slot.State.UpdateLocation();
	Slot.State.Needs.Reserve(Definitions.Needs.Num());
	for (const FEcoNeedDefinition& Definition : Definitions.Needs)
	{
		Slot.State.Needs.Add({ Definition.Tag, Definition.MakeState(Now) });
	}

	Slot.State.Planning.Build(Definitions);
	Slot.State.NextEvaluationTime = Now + EcoGoals::GetFirstEvaluationDelay(Index, Definitions.GoalSelection.EvaluationSeconds);
}

void FEcoAgentStore::Vacate(const int32 Index)
{
	FSlot& Slot = Slots[Index];
	Slot.State = FEcoAgentState();
	Slot.bInUse = false;
	Slot.bRemoving = false;
	++Slot.Generation;
	FreeSlots.Add(Index);
}

bool FEcoAgentStore::MustWaitForActionCall(const int32 Index) const
{
	const FEcoRunningPlan& Plan = Slots[Index].State.RunningPlan;
	if (!Plan.bInActionCall)
	{
		return false;
	}

	const TArray<FEcoPlanAction>& Actions = Slots[Index].State.Planning.Actions;
	const FEcoActionIndex Action = Plan.Cursor.GetCurrentAction();
	const FName Name = Actions.IsValidIndex(Action) ? Actions[Action].DebugName : NAME_None;
	const FString Message = FString::Printf(TEXT("EcoSim: a creature removed during its own action %s outside a hold waits for the next hold to free it."), *Name.ToString());

	// The warning repeats for every such removal; the ensure, with its callstack, fires once per session.
	UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
	ensureMsgf(false, TEXT("%s"), *Message);
	return true;
}

void FEcoAgentStore::ApplyPending()
{
	// A creature still inside one of its action calls stays listed,
	// and is freed by the first apply that finds it out of the call.
	TArray<FEcoAgentHandle> StillInCall;
	for (const FEcoAgentHandle& Handle : PendingRemovals)
	{
		if (MustWaitForActionCall(Handle.Index))
		{
			StillInCall.Add(Handle);
			continue;
		}

		Vacate(Handle.Index);
	}

	PendingRemovals = MoveTemp(StillInCall);

	// Creating a creature can grow the array and move every slot,
	// so adds wait while a kept creature's call may still run.
	if (MustAddWait())
	{
		return;
	}

	// Every pending creature gets the slot its handle names, even a cancelled one, which is then vacated at once.
	for (const FPendingAdd& Pending : PendingAdds)
	{
		const int32 Index = Slots.AddDefaulted();
		check(Index == Pending.Index);
		Occupy(Index, Pending.Definitions, Pending.Now, Pending.Locomotion, Pending.ASC, Pending.Actor);
		if (Pending.bCancelled)
		{
			Vacate(Index);
		}
	}

	PendingAdds.Reset();
}

void FEcoAgentStore::AddReferencedObjects(FReferenceCollector& Collector)
{
	// Slots removed during a hold stay in use until it returns,
	// or until a later hold for a creature that was inside an action call then.
	for (FSlot& Slot : Slots)
	{
		if (Slot.bInUse)
		{
			Slot.State.AddReferencedObjects(Collector);
		}
	}

	for (FPendingAdd& Pending : PendingAdds)
	{
		Pending.Definitions.AddReferencedObjects(Collector);
	}
}
