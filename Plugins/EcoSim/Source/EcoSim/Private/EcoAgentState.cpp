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
	// A need can refer to a curve asset (ExternalCurve in its urgency curve). Goals and settings refer to no objects.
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
		// Runs at every update, so it warns every time, while the ensure only fires once.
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
	// The goal the agent is on its way to, if any: its plan is running, or has failed or stopped in this update.
	// A plan that stopped is dropped, and only the current goal is left. A plan that ended well still has its goal.
	const bool bEndedWell = RunningPlan.Goal != INDEX_NONE && RunningPlan.Cursor.GetProgress() == EEcoPlanProgress::Completed;
	const int32 Goal = bEndedWell ? INDEX_NONE : GoalMemory.CurrentGoal;
	const FEcoGoalMeans* const Means = Planning.GoalMeans.IsValidIndex(Goal) ? &Planning.GoalMeans[Goal] : nullptr;

	// Failures on the way are kept. Otherwise a goal whose tries take long would go back to the first one
	// before it had tried them all. With no memory, none is kept.
	const double Seconds = Definitions.FailureMemorySeconds;
	const auto IsForgotten = [Now, Seconds, Means](const FEcoActionIndex Action, const double Time)
	{
		const bool bIsKept = Means && Seconds > 0.0 && Means->Actions[Action];
		return !bIsKept && Now - Time >= Seconds;
	};
	FailedTargets.RemoveAll([&IsForgotten](const FEcoFailedTarget& Failed) { return IsForgotten(Failed.Action, Failed.Time); });
	FailedActions.RemoveAll([&IsForgotten](const FEcoFailedAction& Failed) { return IsForgotten(Failed.Action, Failed.Time); });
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
