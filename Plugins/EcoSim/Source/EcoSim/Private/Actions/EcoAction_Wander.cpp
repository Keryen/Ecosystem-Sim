// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_Wander.h"

#include "EcoAbilitySystem.h"
#include "EcoMoveEffect.h"
#include "GameplayEffect.h"
#include "Locomotion/EcoLocomotion.h"
#include "Math/UnrealMathUtility.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoAction_Wander)

const UScriptStruct* FEcoAction_Wander::GetInstanceDataType() const
{
	return FEcoWanderInstanceData::StaticStruct();
}

FEcoActionResult FEcoAction_Wander::Start(FEcoActionContext& Context) const
{
	if (!Context.Locomotion)
	{
		return FEcoActionResult::Failed(EcoMoveFailure::NoLocomotion);
	}

	// A pause that ends now, so the tick below picks the first point at once.
	FEcoWanderInstanceData& Data = Context.GetInstanceData<FEcoWanderInstanceData>();
	Data.bPausing = true;
	Data.PauseEndTime = Context.Now;
	return Tick(Context, 0.f);
}

FEcoActionResult FEcoAction_Wander::Tick(FEcoActionContext& Context, const float DeltaSeconds) const
{
	IEcoLocomotion* const Locomotion = Context.Locomotion;
	if (!Locomotion)
	{
		return FEcoActionResult::Failed(EcoMoveFailure::NoLocomotion);
	}

	FEcoWanderInstanceData& Data = Context.GetInstanceData<FEcoWanderInstanceData>();
	FName Failure;
	if (Data.bPausing)
	{
		if (Context.Now < Data.PauseEndTime)
		{
			return FEcoActionResult::Running();
		}

		const FEcoReachablePoint Point = Locomotion->FindRandomReachablePoint(Radius);
		if (Point.Location.IsSet())
		{
			FEcoMoveRequest Request;
			Request.Location = Point.Location.GetValue();
			Data.MoveId = Locomotion->MoveTo(Request);
			Data.bPausing = false;

			// Not for a refused move, which the next tick reads as failed: the creature never walks.
			if (Locomotion->GetStatus(Data.MoveId).State == EEcoMoveState::Moving)
			{
				Data.MoveEffectHandle = EcoMoveEffect::Apply(Context, MoveEffect);
			}

			return FEcoActionResult::Running();
		}

		Failure = Point.FailureReason;
	}
	else
	{
		const FEcoMoveStatus Status = Locomotion->GetStatus(Data.MoveId);
		if (Status.State == EEcoMoveState::Moving)
		{
			return FEcoActionResult::Running();
		}

		// The move ended, however it did, so the creature no longer walks.
		EcoAbilitySystem::RemoveEffect(Context, Data.MoveEffectHandle);
		if (Status.State == EEcoMoveState::Arrived)
		{
			Data.FailuresInRow = 0;
			Data.bPausing = true;
			Data.PauseEndTime = Context.Now + FMath::FRandRange(MinPause, MaxPause);
			return FEcoActionResult::Running();
		}

		Failure = Status.FailureReason;
	}

	// Another point may fix these; any other reason means something else drives the creature or it is set up wrong.
	const bool bAnotherPointMayWork = Failure == EcoMoveFailure::NoReachablePoint || Failure == EcoMoveFailure::NoPath || Failure == EcoMoveFailure::Stuck;
	++Data.FailuresInRow;
	if (!bAnotherPointMayWork || Data.FailuresInRow >= MaxFailuresInRow)
	{
		return FEcoActionResult::Failed(Failure);
	}

	Data.bPausing = true;
	Data.PauseEndTime = Context.Now + FMath::FRandRange(MinPause, MaxPause);
	return FEcoActionResult::Running();
}

void FEcoAction_Wander::End(FEcoActionContext& Context, const EEcoActionEnd How) const
{
	FEcoWanderInstanceData& Data = Context.GetInstanceData<FEcoWanderInstanceData>();
	EcoAbilitySystem::RemoveEffect(Context, Data.MoveEffectHandle);

	// Stop ignores a move that has already ended, so this is safe while pausing too.
	if (Context.Locomotion)
	{
		Context.Locomotion->Stop(Data.MoveId);
	}
}
