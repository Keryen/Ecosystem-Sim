// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentStore.h"
#include "AbilitySystemComponent.h"
#include "EcoGoalSelection.h"
#include "EcoNeedDefinition.h"
#include "EcoSimLog.h"
#include "GameFramework/Actor.h"

FEcoAgentHandle FEcoAgentStore::Add(FEcoAgentDefinitions Definitions, const double Now, IEcoLocomotion* const Locomotion, UAbilitySystemComponent* const ASC, const AActor* const Actor)
{
	if (AreChangesHeld())
	{
		// The agent will take the next slot past the end when the hold ends. New slots start at generation 1.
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
	// The slot of a pending agent is new, so its generation is 1. A handle with another generation never named it.
	FPendingAdd* const Pending = PendingAdds.FindByPredicate([&Handle](const FPendingAdd& Candidate) { return Candidate.Index == Handle.Index && Handle.Generation == 1; });
	if (Pending)
	{
		const bool bWasLive = !Pending->bCancelled;
		Pending->bCancelled = true;
		return bWasLive;
	}

	// Find skips an agent already removed during this hold, so it is listed only once.
	if (!Find(Handle))
	{
		return false;
	}

	if (!AreChangesHeld())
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
	// Inside another hold, the loop could not tell its own changes from that hold's.
	if (AreChangesHeld())
	{
		// Every skipped loop leaves all the agents without an update for a frame, so each one is logged.
		const TCHAR* const Message = TEXT("EcoSim: the creature store's loop started inside another loop or a removal; it was skipped.");
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), Message);
		ensureMsgf(false, TEXT("%s"), Message);
		return;
	}

	HoldChanges([this, Visit]
	{
		for (FSlot& Slot : Slots)
		{
			// Checked when the loop gets to the slot, so an agent removed earlier in the loop is skipped.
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
	Slot.State.Store = this;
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

void FEcoAgentStore::ApplyPending()
{
	for (const FEcoAgentHandle& Handle : PendingRemovals)
	{
		Vacate(Handle.Index);
	}

	PendingRemovals.Reset();

	// Every pending agent gets the slot that its handle names. A cancelled one leaves it at once.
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
	// Slots removed during a hold stay in use until it ends.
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
