// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAction.h"
#include "EcoAgentState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoAction)

FEcoActionResult FEcoActionResult::Running()
{
	return { EEcoActionStatus::Running, NAME_None };
}

FEcoActionResult FEcoActionResult::Succeeded()
{
	return { EEcoActionStatus::Succeeded, NAME_None };
}

FEcoActionResult FEcoActionResult::Failed(const FName Reason)
{
	ensureMsgf(!Reason.IsNone(), TEXT("EcoSim: an action failed without a reason; pass Failed a name the debugger can show."));
	return { EEcoActionStatus::Failed, Reason };
}

const UScriptStruct* FEcoAction::GetInstanceDataType() const
{
	return nullptr;
}

FEcoActionResult FEcoAction::Start(FEcoActionContext& Context) const
{
	return FEcoActionResult::Running();
}

FEcoActionResult FEcoAction::Tick(FEcoActionContext& Context, const float DeltaSeconds) const
{
	return FEcoActionResult::Succeeded();
}

void FEcoAction::End(FEcoActionContext& Context, const EEcoActionEnd How) const
{
}

FEcoTargetHandle FEcoActionContext::GetTarget() const
{
	const FEcoActionIndex Action = State.RunningPlan.Cursor.GetCurrentAction();
	const TArray<int32>& ActionSets = State.Planning.ActionTargetKinds;
	const int32 Set = ActionSets.IsValidIndex(Action) ? ActionSets[Action] : INDEX_NONE;
	const TArray<FEcoTargetHandle>& Targets = State.RunningPlan.Targets;
	return Targets.IsValidIndex(Set) ? Targets[Set] : FEcoTargetHandle();
}
