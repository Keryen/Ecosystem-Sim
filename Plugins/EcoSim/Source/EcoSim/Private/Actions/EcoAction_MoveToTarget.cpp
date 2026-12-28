// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_MoveToTarget.h"

#include "EcoAbilitySystem.h"
#include "EcoMoveEffect.h"
#include "EcoSimSubsystem.h"
#include "GameplayEffect.h"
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

bool FEcoAction_MoveToTarget::GoesToTarget() const
{
	return true;
}

float FEcoAction_MoveToTarget::GetExtraCost(const FEcoActionCostContext& Context) const
{
	return static_cast<float>(CostPerDistance * Context.TargetDistance);
}

float FEcoAction_MoveToTarget::GetTargetPriority(const FEcoTargetPriorityContext& Context) const
{
	return PriorityByDistance.Evaluate(static_cast<float>(Context.Distance));
}

bool FEcoAction_MoveToTarget::AcceptsNewTarget() const
{
	return true;
}

FEcoActionResult FEcoAction_MoveToTarget::Start(FEcoActionContext& Context) const
{
	// No move ordered yet, so the tick below orders the first.
	const FEcoActionResult Result = Tick(Context, 0.f);

	// Not applied if the agent is already there or the move was refused, as it does not walk then.
	if (Result.Status == EEcoActionStatus::Running)
	{
		Context.GetInstanceData<FEcoMoveToTargetInstanceData>().MoveEffectHandle = EcoMoveEffect::Apply(Context, MoveEffect);
	}

	return Result;
}

FEcoActionResult FEcoAction_MoveToTarget::Tick(FEcoActionContext& Context, const float DeltaSeconds) const
{
	if (!Context.Locomotion)
	{
		return FEcoActionResult::Failed(EcoMoveFailure::NoLocomotion);
	}

	if (!Context.TargetHandle.IsSet())
	{
		return FEcoActionResult::Failed(EcoMoveFailure::NoTarget);
	}

	// The plan ends before this is called with a target that is gone. Only other callers can get here.
	const FEcoTarget* const Target = Context.Simulation ? Context.Simulation->FindTarget(Context.TargetHandle) : nullptr;
	if (!Target)
	{
		return FEcoActionResult::Failed(EcoMoveFailure::TargetGone);
	}

	// Ordered only when the destination changes, as every order replaces the running move and searches its path again.
	FEcoMoveToTargetInstanceData& Data = Context.GetInstanceData<FEcoMoveToTargetInstanceData>();
	if (!Data.MoveId.IsValid() || Data.Destination != Target->Location)
	{
		Data.Destination = Target->Location;
		FEcoMoveRequest Request;
		Request.Location = Data.Destination;
		Data.MoveId = Context.Locomotion->MoveTo(Request);
	}

	// Read right after an order too: an agent already there has arrived, and a refused move has failed.
	const FEcoMoveStatus Status = Context.Locomotion->GetStatus(Data.MoveId);
	switch (Status.State)
	{
	case EEcoMoveState::Moving:
		return FEcoActionResult::Running();
	case EEcoMoveState::Arrived:
		return FEcoActionResult::Succeeded();
	case EEcoMoveState::Failed:
		break;
	}

	if (Status.FailureReason == EcoMoveFailure::Interrupted)
	{
		return FEcoActionResult::Interrupted(Status.FailureReason);
	}

	// The way to another target may be free after these. Any other reason would stop a move to any target.
	const bool bTargetFailed = Status.FailureReason == EcoMoveFailure::NoPath || Status.FailureReason == EcoMoveFailure::Stuck;
	return bTargetFailed ? FEcoActionResult::TargetFailed(Status.FailureReason) : FEcoActionResult::Failed(Status.FailureReason);
}

void FEcoAction_MoveToTarget::End(FEcoActionContext& Context, const EEcoActionEnd How) const
{
	FEcoMoveToTargetInstanceData& Data = Context.GetInstanceData<FEcoMoveToTargetInstanceData>();
	EcoAbilitySystem::RemoveEffect(Context, Data.MoveEffectHandle);

	// Stop ignores a move that has already ended, and the default id if none was ordered.
	if (Context.Locomotion)
	{
		Context.Locomotion->Stop(Data.MoveId);
	}
}
