// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentStore.h"
#include "EcoGoalSelection.h"
#include "EcoNeedDefinition.h"

FEcoAgentHandle FEcoAgentStore::Add(const FEcoAgentDefinitions& Definitions, const double Now)
{
	if (AreChangesHeld())
	{
		// The creature takes the next slot past the end once the outermost hold returns; new slots start at generation 1.
		const int32 Index = Slots.Num() + PendingAdds.Num();
		PendingAdds.Add({ Index, Definitions, Now });
		return { Index, 1 };
	}

	const int32 Index = FreeSlots.IsEmpty() ? Slots.AddDefaulted() : FreeSlots.Pop(EAllowShrinking::No);
	Occupy(Index, Definitions, Now);
	return { Index, Slots[Index].Generation };
}

bool FEcoAgentStore::Remove(const FEcoAgentHandle& Handle)
{
	if (!AreChangesHeld())
	{
		if (!Find(Handle))
		{
			return false;
		}

		Vacate(Handle.Index);
		return true;
	}

	// A pending creature's slot is new, so its generation is 1; a handle with another generation never named it.
	FPendingAdd* const Pending = PendingAdds.FindByPredicate([&Handle](const FPendingAdd& Candidate) { return Candidate.Index == Handle.Index && Handle.Generation == 1; });
	if (Pending)
	{
		const bool bWasLive = !Pending->bCancelled;
		Pending->bCancelled = true;
		return bWasLive;
	}

	// Find skips a creature already removed in this loop, so it is listed once.
	if (!Find(Handle))
	{
		return false;
	}

	Slots[Handle.Index].bRemoving = true;
	PendingRemovals.Add(Handle);
	return true;
}

FEcoAgentState* FEcoAgentStore::Find(const FEcoAgentHandle& Handle)
{
	if (!Slots.IsValidIndex(Handle.Index))
	{
		return nullptr;
	}

	FSlot& Slot = Slots[Handle.Index];
	const bool bIsLive = Slot.bInUse && !Slot.bRemoving && Slot.Generation == Handle.Generation;
	return bIsLive ? &Slot.State : nullptr;
}

const FEcoAgentState* FEcoAgentStore::Find(const FEcoAgentHandle& Handle) const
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
	if (!ensureMsgf(!AreChangesHeld(), TEXT("EcoSim: the creature store's loop started inside another loop or a removal; it was skipped.")))
	{
		return;
	}

	HoldChanges([this, Visit]
	{
		for (FSlot& Slot : Slots)
		{
			// Checked at each slot's turn, so a creature removed earlier in the loop is skipped.
			if (Slot.bInUse && !Slot.bRemoving)
			{
				Visit(Slot.State);
			}
		}
	});
}

void FEcoAgentStore::Occupy(const int32 Index, const FEcoAgentDefinitions& Definitions, const double Now)
{
	FSlot& Slot = Slots[Index];
	Slot.bInUse = true;
	Slot.State.Handle = { Index, Slot.Generation };
	Slot.State.Definitions = Definitions;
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

	// Every pending creature gets the slot its handle names, even a cancelled one, which is then vacated at once.
	for (const FPendingAdd& Pending : PendingAdds)
	{
		const int32 Index = Slots.AddDefaulted();
		check(Index == Pending.Index);
		Occupy(Index, Pending.Definitions, Pending.Now);
		if (Pending.bCancelled)
		{
			Vacate(Index);
		}
	}

	PendingAdds.Reset();
}

void FEcoAgentStore::AddReferencedObjects(FReferenceCollector& Collector)
{
	// Slots removed during the loop are still in use until it ends.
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
