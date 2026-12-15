// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Targets/EcoTargetList.h"
#include "EcoSimLog.h"
#include "Locomotion/EcoLocomotion.h"

namespace EcoTargetFailure
{
	const FName NoLocation(TEXT("NoLocation"));
	const FName NoneInRange(TEXT("NoneInRange"));
	const FName NoneReachable(TEXT("NoneReachable"));
}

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

FEcoTargetSelection FEcoTargetList::Select(const FGameplayTag& Kind, IEcoLocomotion& Locomotion, const float SenseRange) const
{
	const TOptional<FVector> From = Locomotion.GetLocation();
	if (!From.IsSet())
	{
		return FEcoTargetSelection{ .FailureReason = EcoTargetFailure::NoLocation };
	}

	// The candidates, in slot order: MatchesTag finds the kinds under Kind too, and an empty Kind finds nothing.
	struct FCandidate
	{
		int32 Index;
		double Distance;
	};
	TArray<FCandidate, TInlineAllocator<32>> Candidates;
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FSlot& Slot = Slots[Index];
		if (!Slot.bInUse || !Slot.Target.Kind.MatchesTag(Kind))
		{
			continue;
		}

		const double Distance = FVector::Dist(*From, Slot.Target.Location);
		if (Distance < SenseRange)
		{
			Candidates.Add({ .Index = Index, .Distance = Distance });
		}
	}

	// Nearest first; a stable sort keeps equal distances in slot order.
	Candidates.StableSort([](const FCandidate& A, const FCandidate& B) { return A.Distance < B.Distance; });

	FEcoTargetSelection Selection{ .FailureReason = EcoTargetFailure::NoneInRange };
	for (const FCandidate& Candidate : Candidates)
	{
		const FEcoTargetHandle Handle{ .Index = Candidate.Index, .Generation = Slots[Candidate.Index].Generation };
		const FEcoReachTest Reach = Locomotion.CanReach(Slots[Candidate.Index].Target.Location);
		++Selection.ReachTests;

		if (Reach.Result != EEcoReach::Reachable && Reach.FailureReason.IsNone())
		{
			const FString Message = TEXT("EcoSim: a locomotion answered a reach test without a reason, so the debugger cannot say why the target is out of reach; give one, such as NoPath.");
			UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
			ensureMsgf(false, TEXT("%s"), *Message);
		}

		switch (Reach.Result)
		{
		case EEcoReach::Reachable:
			Selection.Target = Handle;
			Selection.Distance = Candidate.Distance;
			Selection.FailureReason = NAME_None;
			return Selection;
		case EEcoReach::CannotTell:
			// About the creature, not this target, so every other target would give the same answer.
			Selection.FailureReason = Reach.FailureReason;
			return Selection;
		case EEcoReach::Unreachable:
			if (!Selection.NearestUnreachable.IsSet())
			{
				Selection.NearestUnreachable = Handle;
				Selection.NearestUnreachableReason = Reach.FailureReason;
			}
			Selection.FailureReason = EcoTargetFailure::NoneReachable;
			break;
		}
	}

	return Selection;
}
