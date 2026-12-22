// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_MoveToTarget.h"

#include "EcoSimSubsystem.h"
#include "Locomotion/EcoLocomotion.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoAction_MoveToTarget)

const UScriptStruct* FEcoAction_MoveToTarget::GetInstanceDataType() const
{
	return FEcoMoveToTargetInstanceData::StaticStruct();
}

bool FEcoAction_MoveToTarget::NeedsTarget() const
{
	return true;
}

float FEcoAction_MoveToTarget::GetExtraCost(const FEcoActionCostContext& Context) const
{
	return static_cast<float>(CostPerDistance * Context.TargetDistance);
}

FEcoActionResult FEcoAction_MoveToTarget::Start(FEcoActionContext& Context) const
{
	// No move ordered yet, so the tick below orders the first.
	return Tick(Context, 0.f);
}

FEcoActionResult FEcoAction_MoveToTarget::Tick(FEcoActionContext& Context, const float DeltaSeconds) const
{
	if (!Context.Locomotion)
	{
		return FEcoActionResult::Failed(EcoMoveFailure::NoLocomotion);
	}

	if (!Context.Target.IsSet())
	{
		return FEcoActionResult::Failed(EcoMoveFailure::NoTarget);
	}

	// Ordered once per target: every order replaces the running move and finds its path again.
	FEcoMoveToTargetInstanceData& Data = Context.GetInstanceData<FEcoMoveToTargetInstanceData>();
	if (Data.Target != Context.Target)
	{
		// The executor never calls it with a target that is gone; code calling it by hand can.
		const FEcoTarget* const Target = Context.Simulation ? Context.Simulation->FindTarget(Context.Target) : nullptr;
		if (!Target)
		{
			return FEcoActionResult::Failed(EcoMoveFailure::TargetGone);
		}

		FEcoMoveRequest Request;
		Request.Location = Target->Location;
		Request.Gait = Gait;
		Data.Move = Context.Locomotion->MoveTo(Request);
		Data.Target = Context.Target;
	}

	// Read right after an order too: a creature already there has arrived, and a refused move has failed.
	const FEcoMoveStatus Status = Context.Locomotion->GetStatus(Data.Move);
	switch (Status.State)
	{
	case EEcoMoveState::Moving:
		return FEcoActionResult::Running();
	case EEcoMoveState::Arrived:
		return FEcoActionResult::Succeeded();
	case EEcoMoveState::Failed:
		break;
	}

	return FEcoActionResult::Failed(Status.FailureReason);
}

void FEcoAction_MoveToTarget::End(FEcoActionContext& Context, const EEcoActionEnd How) const
{
	// Stop ignores a move that has already ended, and the default id of one never ordered.
	if (Context.Locomotion)
	{
		Context.Locomotion->Stop(Context.GetInstanceData<FEcoMoveToTargetInstanceData>().Move);
	}
}
