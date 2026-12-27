// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Targets/EcoTargetList.h"
#include "Components/ActorComponent.h"
#include "EcoSimLog.h"
#include "GameFramework/Actor.h"
#include "Locomotion/EcoLocomotion.h"

namespace EcoTargetFailure
{
	const FName NoLocation(TEXT("NoLocation"));
	const FName NoneOfKind(TEXT("NoneOfKind"));
	const FName NoneInRange(TEXT("NoneInRange"));
	const FName NoneReachable(TEXT("NoneReachable"));
	const FName MissingReason(TEXT("MissingReason"));
}

FEcoTargetHandle FEcoTargetList::Add(const FEcoTarget& Target)
{
	if (!Target.Kind.IsValid())
	{
		const FString Message = TEXT("EcoSim: a target with no kind was refused; give it a kind under Target.");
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

TOptional<double> FEcoTargetList::Measure(const FEcoTargetHandle& Handle, const FVector& From) const
{
	const FEcoTarget* const Target = Find(Handle);
	return Target ? FVector::Dist(From, Target->Location) : TOptional<double>();
}

int32 FEcoTargetList::Num() const
{
	return Slots.Num() - FreeSlots.Num();
}

FEcoTargetSelection FEcoTargetList::Select(const FGameplayTagContainer& Kinds, const FVector& From, IEcoLocomotion& Locomotion, const float SenseRange, const FGetPriority GetPriority, const TConstArrayView<FEcoFailedTarget> FailedTargets) const
{
	// For warnings: the name of the actor that the locomotion component is on, or of the locomotion itself.
	const auto CreatureName = [&Locomotion]()
	{
		const UActorComponent* const Component = Cast<UActorComponent>(&Locomotion);
		return Component && Component->GetOwner() ? Component->GetOwner()->GetActorNameOrLabel() : GetNameSafe(Cast<UObject>(&Locomotion));
	};

	if (Kinds.IsEmpty())
	{
		const FString Message = FString::Printf(TEXT("EcoSim: %s selected targets with no kind, so none was chosen; name at least one kind, a tag under Target."), *CreatureName());
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
		return FEcoTargetSelection{ .Outcome = EEcoTargetSelectionOutcome::NoneOfKind, .FailureReason = EcoTargetFailure::NoneOfKind };
	}

	// The candidates in slot order. They are copies, so the reach tests below read nothing
	// from the slots. MatchesAny also accepts the kinds under each of Kinds.
	struct FCandidate
	{
		int32 Index;
		uint32 Generation;
		FVector Location;
		double Distance;
		float Priority;
		bool bFailedRecently;
	};
	TArray<FCandidate, TInlineAllocator<32>> Candidates;
	int32 OfKind = 0;
	double NearestOutOfRange = TNumericLimits<double>::Max();
	FEcoTargetHandle NearestOutOfRangeHandle;
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FSlot& Slot = Slots[Index];
		if (!Slot.bInUse || !Slot.Target.Kind.MatchesAny(Kinds))
		{
			continue;
		}

		++OfKind;
		const double Distance = FVector::Dist(From, Slot.Target.Location);
		if (Distance < SenseRange)
		{
			const FEcoTargetHandle Handle{ .Index = Index, .Generation = Slot.Generation };
			const float Priority = GetPriority(Handle, Slot.Target, Distance);
			const bool bFailedRecently = FailedTargets.ContainsByPredicate([&Handle](const FEcoFailedTarget& Failed) { return Failed.TargetHandle == Handle; });
			Candidates.Add({ .Index = Index, .Generation = Slot.Generation, .Location = Slot.Target.Location, .Distance = Distance, .Priority = Priority, .bFailedRecently = bFailedRecently });
		}
		else if (Distance < NearestOutOfRange)
		{
			NearestOutOfRange = Distance;
			NearestOutOfRangeHandle = { .Index = Index, .Generation = Slot.Generation };
		}
	}

	if (OfKind == 0)
	{
		return FEcoTargetSelection{ .Outcome = EEcoTargetSelectionOutcome::NoneOfKind, .FailureReason = EcoTargetFailure::NoneOfKind };
	}

	if (Candidates.IsEmpty())
	{
		return FEcoTargetSelection{ .Outcome = EEcoTargetSelectionOutcome::NoneInRange, .FailureReason = EcoTargetFailure::NoneInRange, .NearestOutOfRange = NearestOutOfRange, .NearestOutOfRangeHandle = NearestOutOfRangeHandle };
	}

	// Failed ones last, then highest priority, then nearest. A stable sort keeps the slot order for equal distances.
	Candidates.StableSort([](const FCandidate& A, const FCandidate& B)
	{
		if (A.bFailedRecently != B.bFailedRecently)
		{
			return B.bFailedRecently;
		}

		return A.Priority != B.Priority ? A.Priority > B.Priority : A.Distance < B.Distance;
	});

	FEcoTargetSelection Selection{ .Outcome = EEcoTargetSelectionOutcome::NoneReachable, .FailureReason = EcoTargetFailure::NoneReachable };
	double NearestUnreachable = TNumericLimits<double>::Max();
	for (const FCandidate& Candidate : Candidates)
	{
		FEcoReachTest Reach = Locomotion.CanReach(Candidate.Location);
		++Selection.ReachTests;

		if (Reach.Result != EEcoReach::Reachable && Reach.FailureReason.IsNone())
		{
			const FString Message = FString::Printf(TEXT("EcoSim: the locomotion of %s answered a reach test without a reason, so the debugger shows MissingReason; give every answer that is not Reachable a reason."), *CreatureName());
			UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
			ensureMsgf(false, TEXT("%s"), *Message);
			Reach.FailureReason = EcoTargetFailure::MissingReason;
		}

		const FEcoTargetHandle Handle{ .Index = Candidate.Index, .Generation = Candidate.Generation };
		switch (Reach.Result)
		{
		case EEcoReach::Reachable:
			Selection.Outcome = EEcoTargetSelectionOutcome::Chosen;
			Selection.TargetHandle = Handle;
			Selection.Distance = Candidate.Distance;
			Selection.Priority = Candidate.Priority;
			Selection.bFailedRecently = Candidate.bFailedRecently;
			Selection.bIsAtTarget = Locomotion.IsAt(Candidate.Location);
			Selection.FailureReason = NAME_None;
			return Selection;
		case EEcoReach::CannotTell:
			// This is about the agent, not this target, so every other target would give the same answer.
			Selection.Outcome = EEcoTargetSelectionOutcome::CannotTell;
			Selection.FailureReason = Reach.FailureReason;
			return Selection;
		case EEcoReach::Unreachable:
			// The candidates are in order of priority, so a later one can be nearer.
			if (Candidate.Distance < NearestUnreachable)
			{
				NearestUnreachable = Candidate.Distance;
				Selection.NearestUnreachableHandle = Handle;
				Selection.NearestUnreachableReason = Reach.FailureReason;
			}

			break;
		}
	}

	return Selection;
}
