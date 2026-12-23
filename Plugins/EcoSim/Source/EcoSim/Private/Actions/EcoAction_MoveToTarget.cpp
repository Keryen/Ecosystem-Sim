// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_MoveToTarget.h"

#include "Curves/RichCurve.h"
#include "EcoAbilitySystem.h"
#include "EcoMoveEffect.h"
#include "EcoSimSubsystem.h"
#include "GameplayEffect.h"
#include "Locomotion/EcoLocomotion.h"
#include "Math/UnrealMathUtility.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoAction_MoveToTarget)

FEcoAction_MoveToTarget::FEcoAction_MoveToTarget()
{
	// 100 / distance at each key, joined by straight lines. Flat before the first key,
	// as targets within a metre are all as good as reached.
	FRichCurve* const Curve = PriorityByDistance.GetRichCurve();
	Curve->AddKey(100.f, 1.f);
	Curve->AddKey(200.f, 0.5f);
	Curve->AddKey(500.f, 0.2f);
	Curve->AddKey(1000.f, 0.1f);
	Curve->AddKey(2000.f, 0.05f);
	Curve->AddKey(5000.f, 0.02f);
	Curve->AddKey(10000.f, 0.01f);
}

const UScriptStruct* FEcoAction_MoveToTarget::GetInstanceDataType() const
{
	return FEcoMoveToTargetInstanceData::StaticStruct();
}

bool FEcoAction_MoveToTarget::NeedsTarget() const
{
	return true;
}

FGameplayTag FEcoAction_MoveToTarget::GetArrivalFact() const
{
	return ArrivalFact;
}

float FEcoAction_MoveToTarget::GetExtraCost(const FEcoActionCostContext& Context) const
{
	return static_cast<float>(CostPerDistance * Context.TargetDistance);
}

float FEcoAction_MoveToTarget::GetTargetPriority(const FEcoTargetPriorityContext& Context) const
{
	// With no keys the curve gives the second value: 1, which leaves the choice to the other actions.
	const float Priority = PriorityByDistance.GetRichCurveConst()->Eval(static_cast<float>(Context.Distance), 1.f);
	return FMath::Max(Priority, 0.f);
}

bool FEcoAction_MoveToTarget::AcceptsNewTarget() const
{
	return true;
}

FEcoActionResult FEcoAction_MoveToTarget::Start(FEcoActionContext& Context) const
{
	// No move ordered yet, so the tick below orders the first.
	const FEcoActionResult Result = Tick(Context, 0.f);

	// Only once it walks: not when the creature is already there or the move was refused.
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

	// The executor never calls it with a target that is gone; code calling it by hand can.
	const FEcoTarget* const Target = Context.Simulation ? Context.Simulation->FindTarget(Context.TargetHandle) : nullptr;
	if (!Target)
	{
		return FEcoActionResult::Failed(EcoMoveFailure::TargetGone);
	}

	// Ordered only when the destination changes, by a new target or by one that was moved:
	// every order replaces the running move and finds its path again.
	FEcoMoveToTargetInstanceData& Data = Context.GetInstanceData<FEcoMoveToTargetInstanceData>();
	if (!Data.MoveId.IsValid() || Data.Destination != Target->Location)
	{
		Data.Destination = Target->Location;
		FEcoMoveRequest Request;
		Request.Location = Data.Destination;
		Data.MoveId = Context.Locomotion->MoveTo(Request);
	}

	// Read right after an order too: a creature already there has arrived, and a refused move has failed.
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

	return FEcoActionResult::Failed(Status.FailureReason);
}

void FEcoAction_MoveToTarget::End(FEcoActionContext& Context, const EEcoActionEnd How) const
{
	FEcoMoveToTargetInstanceData& Data = Context.GetInstanceData<FEcoMoveToTargetInstanceData>();
	EcoAbilitySystem::RemoveEffect(Context, Data.MoveEffectHandle);

	// Stop ignores a move that has already ended, and the default id of one never ordered.
	if (Context.Locomotion)
	{
		Context.Locomotion->Stop(Data.MoveId);
	}
}
