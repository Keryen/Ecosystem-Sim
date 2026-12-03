// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentStore.h"
#include "EcoNeedDefinition.h"

FEcoAgentHandle FEcoAgentStore::Add(const FEcoAgentDefinitions& Definitions, const double Now)
{
	const int32 Index = FreeSlots.IsEmpty() ? Slots.AddDefaulted() : FreeSlots.Pop(EAllowShrinking::No);
	FSlot& Slot = Slots[Index];
	Slot.bInUse = true;
	Slot.State.Definitions = Definitions;

	Slot.State.Needs.Reserve(Definitions.Needs.Num());
	for (const FEcoNeedDefinition& Definition : Definitions.Needs)
	{
		Slot.State.Needs.Add({ Definition.Tag, Definition.MakeState(Now) });
	}
	return { Index, Slot.Generation };
}

bool FEcoAgentStore::Remove(const FEcoAgentHandle& Handle)
{
	if (!Find(Handle))
	{
		return false;
	}

	FSlot& Slot = Slots[Handle.Index];
	Slot.State = FEcoAgentState();
	Slot.bInUse = false;
	++Slot.Generation;
	FreeSlots.Add(Handle.Index);
	return true;
}

FEcoAgentState* FEcoAgentStore::Find(const FEcoAgentHandle& Handle)
{
	const bool bIsLive = Slots.IsValidIndex(Handle.Index) && Slots[Handle.Index].Generation == Handle.Generation;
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
	for (FSlot& Slot : Slots)
	{
		if (Slot.bInUse)
		{
			Visit(Slot.State);
		}
	}
}
