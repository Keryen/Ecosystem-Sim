// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_Wait.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoAction_Wait)

const UScriptStruct* FEcoAction_Wait::GetInstanceDataType() const
{
	return FEcoWaitInstanceData::StaticStruct();
}

FEcoActionResult FEcoAction_Wait::Start(FEcoActionContext& Context) const
{
	Context.GetInstanceData<FEcoWaitInstanceData>().StartTime = Context.Now;
	return Seconds <= 0.f ? FEcoActionResult::Succeeded() : FEcoActionResult::Running();
}

FEcoActionResult FEcoAction_Wait::Tick(FEcoActionContext& Context, const float DeltaSeconds) const
{
	// Measured on the simulation clock rather than summed deltas,
	// so pausing and time dilation apply and nothing drifts.
	const double Waited = Context.Now - Context.GetInstanceData<FEcoWaitInstanceData>().StartTime;
	return Waited >= Seconds ? FEcoActionResult::Succeeded() : FEcoActionResult::Running();
}
