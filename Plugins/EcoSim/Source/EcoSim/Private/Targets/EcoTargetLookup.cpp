// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Targets/EcoTargetLookup.h"

#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoSimLog.h"
#include "Locomotion/EcoLocomotion.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AssertionMacros.h"
#include "Targets/EcoTargetList.h"

namespace
{
	/** Selects a target for the set of target kinds at Set, ranked by the actions of the set. */
	FEcoTargetSelection SelectTarget(const FEcoAgentState& State, const int32 Set, const FEcoTargetList& Targets, const double Now, const UEcoSimSubsystem* const Simulation)
	{
		IEcoLocomotion* const Locomotion = State.Locomotion.Get();
		if (!Locomotion)
		{
			return { .Outcome = EEcoTargetSelectionOutcome::NoLocomotion, .FailureReason = EcoMoveFailure::NoLocomotion };
		}

		if (!State.Location.IsSet())
		{
			return { .Outcome = EEcoTargetSelectionOutcome::NoLocation, .FailureReason = EcoTargetFailure::NoLocation };
		}

		const auto GetPriority = [&State, Set, Now, Simulation](const FEcoTargetHandle& Handle, const FEcoTarget& Target, const double Distance)
		{
			return EcoTargetLookup::AskPriority({ .State = State, .Target = Target, .TargetHandle = Handle, .Distance = Distance, .Simulation = Simulation, .Now = Now }, Set);
		};
		return Targets.Select(State.Planning.TargetKinds[Set], *State.Location, *Locomotion, State.Definitions.SenseRange, GetPriority, State.FailedTargets);
	}
}

float EcoTargetLookup::AskPriority(const FEcoTargetPriorityContext& Context, const int32 Set)
{
	const FEcoAgentPlanning& Planning = Context.State.Planning;
	float Priority = 1.f;
	for (FEcoActionIndex Index = 0; Index < Planning.ActionTargetKinds.Num(); ++Index)
	{
		if (Planning.ActionTargetKinds[Index] != Set || Planning.Actions[Index].Cost <= 0.f)
		{
			continue;
		}

		const float ActionPriority = Context.State.Definitions.Actions[Index].Get().GetTargetPriority(Context);
		if (ActionPriority < 0.f)
		{
			const FString Message = FString::Printf(TEXT("EcoSim: action %s gave a target a priority of %g, which counts as 0; a priority cannot be below 0."), *Planning.Actions[Index].DebugName.ToString(), ActionPriority);
			UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
			ensureMsgf(false, TEXT("%s"), *Message);
		}

		Priority *= FMath::Max(ActionPriority, 0.f);
	}

	return Priority;
}

void EcoTargetLookup::StartRescore(FEcoAgentState& State, const FEcoTargetList& Targets, const double Now, const UEcoSimSubsystem* const Simulation)
{
	State.ForgetOldFailedTargets(Now);
	State.TargetSelections.Init(FEcoTargetSelection(), State.Planning.TargetKinds.Num());
	State.LastTargetSwitches.SetNum(State.Planning.TargetKinds.Num());
	State.UpdateArrivalFacts();

	for (const FEcoArrivalFact& Arrival : State.Planning.ArrivalFacts)
	{
		if (State.Planning.Goals.ContainsByPredicate([&Arrival](const FEcoPlanGoal& Goal) { return Goal.RequiredTrue.Contains(Arrival.Fact); }))
		{
			LookFor(State, { Arrival.TargetKinds }, &Targets, Now, Simulation);
		}
	}
}

void EcoTargetLookup::LookFor(FEcoAgentState& State, const TConstArrayView<int32> Sets, const FEcoTargetList* const Targets, const double Now, const UEcoSimSubsystem* const Simulation)
{
	if (!Targets)
	{
		return;
	}

	for (const int32 Set : Sets)
	{
		if (State.TargetSelections[Set].Outcome == EEcoTargetSelectionOutcome::NotLookedFor)
		{
			State.TargetSelections[Set] = SelectTarget(State, Set, *Targets, Now, Simulation);
		}
	}

	State.UpdateArrivalFacts();
}

bool EcoTargetLookup::LookAgain(FEcoAgentState& State, const FEcoTargetList& Targets, const double Now, const UEcoSimSubsystem* const Simulation)
{
	State.ForgetOldFailedTargets(Now);
	bool bChanged = false;
	for (int32 Set = 0; Set < State.TargetSelections.Num(); ++Set)
	{
		FEcoTargetSelection& Selection = State.TargetSelections[Set];
		if (Selection.Outcome != EEcoTargetSelectionOutcome::NotLookedFor)
		{
			const EEcoTargetSelectionOutcome OldOutcome = Selection.Outcome;
			Selection = SelectTarget(State, Set, Targets, Now, Simulation);
			bChanged |= Selection.Outcome != OldOutcome;
		}
	}

	State.UpdateArrivalFacts();
	return bChanged;
}
