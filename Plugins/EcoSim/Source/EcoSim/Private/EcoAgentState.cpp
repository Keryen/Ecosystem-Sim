// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentState.h"
#include "Containers/UnrealString.h"
#include "EcoAgentStore.h"
#include "EcoSimLog.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Templates/Casts.h"
#include "UObject/UObjectGlobals.h"

void FEcoAgentDefinitions::AddReferencedObjects(FReferenceCollector& Collector)
{
	// A need's urgency curve may point to a curve asset (its ExternalCurve);
	// goals and settings hold only tags and numbers.
	for (FEcoNeedDefinition& Need : Needs)
	{
		Collector.AddPropertyReferencesWithStructARO(FEcoNeedDefinition::StaticStruct(), &Need);
	}

	for (TInstancedStruct<FEcoAction>& Action : Actions)
	{
		Action.AddReferencedObjects(Collector);
	}
}

void FEcoAgentState::AddReferencedObjects(FReferenceCollector& Collector)
{
	Definitions.AddReferencedObjects(Collector);
	RunningPlan.InstanceData.AddStructReferencedObjects(Collector);
}

FEcoNeedState* FEcoAgentState::FindNeed(const FGameplayTag& Tag)
{
	FEcoAgentNeed* const Need = Needs.FindByPredicate([&Tag](const FEcoAgentNeed& Candidate) { return Candidate.Tag == Tag; });
	return Need ? &Need->State : nullptr;
}

const FEcoNeedState* FEcoAgentState::FindNeed(const FGameplayTag& Tag) const
{
	return const_cast<FEcoAgentState*>(this)->FindNeed(Tag);
}

bool FEcoAgentState::UpdateSatisfiedFacts(const double Now)
{
	const bool bLinesUp = Needs.Num() == Definitions.Needs.Num() && Needs.Num() == Planning.NeedSatisfiedFacts.Num();
	if (!bLinesUp)
	{
		// Runs on every update, so it warns every time; the ensure reports only the first.
		const FString Message = FString::Printf(TEXT("EcoSim: a creature's needs (%d), need definitions (%d) and satisfied facts (%d) do not line up; its satisfied facts are not updated."), Needs.Num(), Definitions.Needs.Num(), Planning.NeedSatisfiedFacts.Num());
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
		return false;
	}

	bool bAnyTurnedFalse = false;
	for (int32 Index = 0; Index < Needs.Num(); ++Index)
	{
		const FEcoNeedDefinition& Definition = Definitions.Needs[Index];
		const FEcoFactId Fact = Planning.NeedSatisfiedFacts[Index];
		const bool bHasReachedThreshold = Needs[Index].State.GetValue(Now) >= Definition.SatisfiedThreshold;
		if (Planning.Facts.Get(Fact) && bHasReachedThreshold)
		{
			Planning.Facts.Set(Fact, false);
			bAnyTurnedFalse = true;
		}
	}

	return bAnyTurnedFalse;
}

void FEcoAgentState::UpdateArrivalFacts()
{
	for (const FEcoArrivalFact& Arrival : Planning.ArrivalFacts)
	{
		const bool bIsThere = TargetSelections.IsValidIndex(Arrival.TargetKinds) && TargetSelections[Arrival.TargetKinds].bIsAtTarget;
		Planning.Facts.Set(Arrival.Fact, bIsThere);
	}
}

void FEcoAgentState::UpdateLocation()
{
	if (const AActor* const ShownBy = Actor.Get())
	{
		const APawn* const Pawn = Cast<APawn>(ShownBy);
		Location = Pawn ? Pawn->GetNavAgentLocation() : ShownBy->GetActorLocation();
	}
}

void FEcoAgentState::RecordFailedTarget(const FEcoTargetHandle& TargetHandle, const FEcoActionIndex Action, const FName Reason, const double Now)
{
	FailedTargets.RemoveAll([&TargetHandle](const FEcoFailedTarget& Failed) { return Failed.TargetHandle == TargetHandle; });
	FailedTargets.Add({ .TargetHandle = TargetHandle, .Action = Action, .Reason = Reason, .Time = Now });
}

void FEcoAgentState::RecordFailedAction(const FEcoActionIndex Action, const FName Reason, const double Now)
{
	ForgetFailedAction(Action);
	FailedActions.Add({ .Action = Action, .Reason = Reason, .Time = Now });
}

void FEcoAgentState::ForgetFailedAction(const FEcoActionIndex Action)
{
	FailedActions.RemoveAll([Action](const FEcoFailedAction& Failed) { return Failed.Action == Action; });
}

void FEcoAgentState::ForgetOldFailures(const double Now)
{
	const double Seconds = Definitions.FailureMemorySeconds;
	FailedTargets.RemoveAll([Now, Seconds](const FEcoFailedTarget& Failed) { return Now - Failed.Time >= Seconds; });
	FailedActions.RemoveAll([Now, Seconds](const FEcoFailedAction& Failed) { return Now - Failed.Time >= Seconds; });
}

bool FEcoAgentState::HasFailedRecently(const FEcoTargetHandle& TargetHandle) const
{
	return FailedTargets.ContainsByPredicate([&TargetHandle](const FEcoFailedTarget& Failed) { return Failed.TargetHandle == TargetHandle; });
}

bool FEcoAgentState::RefuseOutsideHold(const TCHAR* const Call) const
{
	if (!Store || Store->AreChangesHeld())
	{
		return false;
	}

	const FString Message = FString::Printf(TEXT("EcoSim: %s was called outside a hold on an agent of a store, so it did nothing; call it inside HoldChanges."), Call);
	UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
	ensureMsgf(false, TEXT("%s"), *Message);
	return true;
}
