// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAction.h"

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

FEcoActionResult FEcoActionResult::TargetFailed(const FName Reason)
{
	FEcoActionResult Result = Failed(Reason);
	Result.bTargetFailed = true;
	return Result;
}

FEcoActionResult FEcoActionResult::Interrupted(const FName Reason)
{
	return { EEcoActionStatus::Interrupted, Reason };
}

const UScriptStruct* FEcoAction::GetInstanceDataType() const
{
	return nullptr;
}

bool FEcoAction::NeedsTarget() const
{
	return false;
}

bool FEcoAction::GoesToTarget() const
{
	return false;
}

bool FEcoAction::WorksFromAfar() const
{
	return false;
}

float FEcoAction::GetExtraCost(const FEcoActionCostContext& Context) const
{
	return 0.f;
}

float FEcoAction::GetTargetPriority(const FEcoTargetPriorityContext& Context) const
{
	return 1.f;
}

bool FEcoAction::AcceptsNewTarget() const
{
	return false;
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
