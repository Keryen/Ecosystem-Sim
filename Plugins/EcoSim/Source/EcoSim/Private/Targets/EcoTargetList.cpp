// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Targets/EcoTargetList.h"
#include "Components/ActorComponent.h"
#include "EcoSimLog.h"
#include "GameFramework/Actor.h"
#include "GameplayTagsManager.h"
#include "Locomotion/EcoLocomotion.h"

namespace EcoTargetFailure
{
	const FName NoLocation(TEXT("NoLocation"));
	const FName NoneOfKind(TEXT("NoneOfKind"));
	const FName NoneInRange(TEXT("NoneInRange"));
	const FName NoneReachable(TEXT("NoneReachable"));
	const FName MissingReason(TEXT("MissingReason"));
	const FName UnknownKind(TEXT("UnknownKind"));
}

FEcoTargetHandle FEcoTargetList::Add(const FEcoTarget& Target)
{
	// A kind deleted from the project keeps its name, so IsValid alone would let it in, and no selection would match it.
	if (!UGameplayTagsManager::Get().RequestGameplayTag(Target.Kind.GetTagName(), false).IsValid())
	{
		const FString Message = FString::Printf(TEXT("EcoSim: a target with the Kind %s was refused: a target needs a kind in the project's gameplay tags, a tag under Target."), *Target.Kind.ToString());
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

int32 FEcoTargetList::Num() const
{
	return Slots.Num() - FreeSlots.Num();
}

FEcoTargetSelection FEcoTargetList::Select(const FGameplayTag& Kind, IEcoLocomotion& Locomotion, const float SenseRange) const
{
	// For warnings: the actor a locomotion component is on, or the locomotion object itself.
	const auto CreatureName = [&Locomotion]()
	{
		const UActorComponent* const Component = Cast<UActorComponent>(&Locomotion);
		return Component && Component->GetOwner() ? Component->GetOwner()->GetActorNameOrLabel() : GetNameSafe(Cast<UObject>(&Locomotion));
	};

	if (!Kind.IsValid())
	{
		const FString Message = FString::Printf(TEXT("EcoSim: %s selected targets with no kind, so none was chosen; name a kind, a tag under Target."), *CreatureName());
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
		return FEcoTargetSelection{ .Outcome = EEcoTargetSelectionOutcome::NoneOfKind, .FailureReason = EcoTargetFailure::NoneOfKind };
	}

	const TOptional<FVector> From = Locomotion.GetLocation();
	if (!From.IsSet())
	{
		return FEcoTargetSelection{ .Outcome = EEcoTargetSelectionOutcome::NoLocation, .FailureReason = EcoTargetFailure::NoLocation };
	}

	// The candidates in slot order, copied, so the reach tests below read nothing from the slots. MatchesTag finds the
	// kinds under Kind too.
	struct FCandidate
	{
		int32 Index;
		uint32 Generation;
		FVector Location;
		double Distance;
	};
	TArray<FCandidate, TInlineAllocator<32>> Candidates;
	int32 OfKind = 0;
	double NearestOutOfRange = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FSlot& Slot = Slots[Index];
		if (!Slot.bInUse || !Slot.Target.Kind.MatchesTag(Kind))
		{
			continue;
		}

		++OfKind;
		const double Distance = FVector::Dist(*From, Slot.Target.Location);
		if (Distance < SenseRange)
		{
			Candidates.Add({ .Index = Index, .Generation = Slot.Generation, .Location = Slot.Target.Location, .Distance = Distance });
		}
		else
		{
			NearestOutOfRange = FMath::Min(NearestOutOfRange, Distance);
		}
	}

	if (OfKind == 0)
	{
		return FEcoTargetSelection{ .Outcome = EEcoTargetSelectionOutcome::NoneOfKind, .FailureReason = EcoTargetFailure::NoneOfKind };
	}
	if (Candidates.IsEmpty())
	{
		return FEcoTargetSelection{ .Outcome = EEcoTargetSelectionOutcome::NoneInRange, .FailureReason = EcoTargetFailure::NoneInRange, .NearestOutOfRange = NearestOutOfRange };
	}

	// Nearest first; a stable sort keeps equal distances in slot order.
	Candidates.StableSort([](const FCandidate& A, const FCandidate& B) { return A.Distance < B.Distance; });

	FEcoTargetSelection Selection{ .Outcome = EEcoTargetSelectionOutcome::NoneReachable, .FailureReason = EcoTargetFailure::NoneReachable };
	for (const FCandidate& Candidate : Candidates)
	{
		FEcoReachTest Reach = Locomotion.CanReach(Candidate.Location);
		++Selection.ReachTests;

		if (Reach.Result != EEcoReach::Reachable && Reach.FailureReason.IsNone())
		{
			const FString Message = FString::Printf(TEXT("EcoSim: the locomotion of %s answered a reach test without a reason, so the debugger shows MissingReason; give one, such as NoPath."), *CreatureName());
			UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
			ensureMsgf(false, TEXT("%s"), *Message);
			Reach.FailureReason = EcoTargetFailure::MissingReason;
		}

		const FEcoTargetHandle Handle{ .Index = Candidate.Index, .Generation = Candidate.Generation };
		switch (Reach.Result)
		{
		case EEcoReach::Reachable:
			Selection.Outcome = EEcoTargetSelectionOutcome::Chosen;
			Selection.Target = Handle;
			Selection.Distance = Candidate.Distance;
			Selection.FailureReason = NAME_None;
			return Selection;
		case EEcoReach::CannotTell:
			// About the creature, not this target, so every other target would give the same answer.
			Selection.Outcome = EEcoTargetSelectionOutcome::CannotTell;
			Selection.FailureReason = Reach.FailureReason;
			return Selection;
		case EEcoReach::Unreachable:
			if (!Selection.NearestUnreachable.IsSet())
			{
				Selection.NearestUnreachable = Handle;
				Selection.NearestUnreachableReason = Reach.FailureReason;
			}
			break;
		}
	}

	return Selection;
}
