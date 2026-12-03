// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentStore.h"
#include "EcoNeedDefinition.h"

FEcoAgentHandle FEcoAgentStore::Add(const TConstArrayView<FEcoNeedDefinition> NeedDefinitions, const double Now)
{
	const int32 Index = FreeSlots.IsEmpty() ? Slots.AddDefaulted() : FreeSlots.Pop(EAllowShrinking::No);
	FSlot& Slot = Slots[Index];

	Slot.State.Needs.Reserve(NeedDefinitions.Num());
	for (const FEcoNeedDefinition& Definition : NeedDefinitions)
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
