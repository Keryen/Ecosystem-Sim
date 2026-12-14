// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Targets/EcoTargetList.h"

FEcoTargetHandle FEcoTargetList::Add(const FEcoTarget& Target)
{
	const int32 Index = FreeSlots.IsEmpty() ? Slots.AddDefaulted() : FreeSlots.Pop(EAllowShrinking::No);
	FSlot& Slot = Slots[Index];
	Slot.Target = Target;
	Slot.bInUse = true;
	return { .Index = Index, .Generation = Slot.Generation };
}

bool FEcoTargetList::Remove(const FEcoTargetHandle& Handle)
{
	if (!Find(Handle))
	{
		return false;
	}

	FSlot& Slot = Slots[Handle.Index];
	Slot.Target = FEcoTarget();
	Slot.bInUse = false;
	++Slot.Generation;
	FreeSlots.Push(Handle.Index);
	return true;
}

bool FEcoTargetList::SetLocation(const FEcoTargetHandle& Handle, const FVector& Location)
{
	if (!Find(Handle))
	{
		return false;
	}

	Slots[Handle.Index].Target.Location = Location;
	return true;
}

const FEcoTarget* FEcoTargetList::Find(const FEcoTargetHandle& Handle) const
{
	if (!Slots.IsValidIndex(Handle.Index))
	{
		return nullptr;
	}

	const FSlot& Slot = Slots[Handle.Index];
	return Slot.bInUse && Slot.Generation == Handle.Generation ? &Slot.Target : nullptr;
}

int32 FEcoTargetList::Num() const
{
	return Slots.Num() - FreeSlots.Num();
}
