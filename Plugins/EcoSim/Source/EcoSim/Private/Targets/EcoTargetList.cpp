// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Targets/EcoTargetList.h"
#include "EcoSimLog.h"

FEcoTargetHandle FEcoTargetList::Add(const FEcoTarget& Target)
{
	if (Target.Value <= 0.f)
	{
		const FString Message = FString::Printf(TEXT("EcoSim: a target of kind %s was added with a Value of %.2f and refused; a Value is above 0."), *Target.Kind.ToString(), Target.Value);
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
		return FEcoTargetHandle();
	}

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
