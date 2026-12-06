// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentStore.h"
#include "EcoGoalSelection.h"
#include "EcoNeedDefinition.h"

FEcoAgentHandle FEcoAgentStore::Add(const FEcoAgentDefinitions& Definitions, const double Now)
{
	if (bIterating)
	{
		// The creature takes the next slot past the end once the loop ends; new slots start at generation 1.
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
	if (!bIterating)
	{
		if (!Find(Handle))
		{
			return false;
		}

		Vacate(Handle.Index);
		return true;
	}

	FPendingAdd* const Pending = PendingAdds.FindByPredicate([&Handle](const FPendingAdd& Candidate) { return Candidate.Index == Handle.Index; });
	if (Pending)
	{
		const bool bWasLive = !Pending->bCancelled && Handle.Generation == 1;
		Pending->bCancelled = true;
		return bWasLive;
	}

	const bool bAlreadyRemoved = PendingRemovals.ContainsByPredicate([&Handle](const FEcoAgentHandle& Removed) { return Removed.Index == Handle.Index; });
	if (!Find(Handle) || bAlreadyRemoved)
	{
		return false;
	}

	PendingRemovals.Add(Handle);
	return true;
}

FEcoAgentState* FEcoAgentStore::Find(const FEcoAgentHandle& Handle)
{
	const bool bIsLive = Slots.IsValidIndex(Handle.Index) && Slots[Handle.Index].bInUse && Slots[Handle.Index].Generation == Handle.Generation;
	return bIsLive ? &Slots[Handle.Index].State : nullptr;
}

const FEcoAgentState* FEcoAgentStore::Find(const FEcoAgentHandle& Handle) const
{
	return const_cast<FEcoAgentStore*>(this)->Find(Handle);
}

int32 FEcoAgentStore::Num() const
{
	return Slots.Num() - FreeSlots.Num();
}

void FEcoAgentStore::ForEach(const TFunctionRef<void(FEcoAgentState&)> Visit)
{
	check(!bIterating);
	bIterating = true;
	for (FSlot& Slot : Slots)
	{
		if (Slot.bInUse)
		{
			Visit(Slot.State);
		}
	}

	bIterating = false;
	ApplyPending();
}

void FEcoAgentStore::Occupy(const int32 Index, const FEcoAgentDefinitions& Definitions, const double Now)
{
	FSlot& Slot = Slots[Index];
	Slot.bInUse = true;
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
