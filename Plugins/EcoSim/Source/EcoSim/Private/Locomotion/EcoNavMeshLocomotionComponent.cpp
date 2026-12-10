// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "AIController.h"
#include "EcoSimLog.h"
#include "GameFramework/Pawn.h"
#include "Navigation/PathFollowingComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoNavMeshLocomotionComponent)

namespace EcoNavMeshFailure
{
	const FName NoController(TEXT("NoController"));
	const FName NoMovement(TEXT("NoMovement"));
	const FName NoNavigation(TEXT("NoNavigation"));
}

UEcoNavMeshLocomotionComponent::UEcoNavMeshLocomotionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FEcoMoveId UEcoNavMeshLocomotionComponent::MoveTo(const FEcoMoveRequest& Request)
{
	const FEcoMoveId Id = Tracker.Begin();
	CurrentGait = Request.Gait;
	AActor* const Owner = GetOwner();
	const APawn* const Pawn = Cast<APawn>(Owner);
	AAIController* const Controller = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;

	FName Refusal;
	if (!Controller)
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s cannot move: it is not a pawn possessed by an AI controller. Set its Auto Possess AI to Placed in World or Spawned."), *Owner->GetActorNameOrLabel());
		Refusal = EcoNavMeshFailure::NoController;
	}
	else if (!Pawn->GetMovementComponent())
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s cannot move: its pawn has no movement component, such as Character Movement."), *Owner->GetActorNameOrLabel());
		Refusal = EcoNavMeshFailure::NoMovement;
	}
	else if (!GetWorld()->GetNavigationSystem())
	{
		// Without one, the engine's MoveTo replaces the destination with the creature's own spot and reports it reached.
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s cannot move: its world has no navigation system. Check Enable Navigation System in the level's World Settings."), *Owner->GetActorNameOrLabel());
		Refusal = EcoNavMeshFailure::NoNavigation;
	}
	else if (Request.HasTargetActor() && !Request.GetTargetActor())
	{
		Refusal = EcoMoveFailure::TargetGone;
	}

	// The engine replaces a move on the same controller by itself; anything else leaves the old move running.
	if (!Refusal.IsNone() || Controller != MovingController.Get())
	{
		StopControllerMove();
	}

	if (!Refusal.IsNone())
	{
		Tracker.Fail(Id, Refusal);
		return Id;
	}

	// The engine reports the old move's abort inside MoveTo, before returning the new id; with no id stored, that
	// report is not taken for the new move.
	CurrentRequestId = FAIRequestID::InvalidRequest;

	FAIMoveRequest MoveRequest = Request.HasTargetActor() ? FAIMoveRequest(Request.GetTargetActor()) : FAIMoveRequest(Request.Location);
	MoveRequest.SetAcceptanceRadius(Request.AcceptanceRadius.Get(DefaultAcceptanceRadius))
		.SetAllowPartialPath(false)
		.SetReachTestIncludesAgentRadius(true)
		.SetReachTestIncludesGoalRadius(false);

	const FPathFollowingRequestResult Result = Controller->MoveTo(MoveRequest);
	switch (Result.Code)
	{
	case EPathFollowingRequestResult::AlreadyAtGoal:
		Tracker.Arrive(Id);
		break;
	case EPathFollowingRequestResult::RequestSuccessful:
		// Something listening to the old move's abort may have started another move inside MoveTo, replacing ours.
		if (Controller->GetPathFollowingComponent()->GetCurrentRequestId().GetID() == Result.MoveId.GetID())
		{
			CurrentRequestId = Result.MoveId;
			MovingController = Controller;
		}
		else
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s's move was replaced by another move on its AI controller as it started."), *Owner->GetActorNameOrLabel());
			Tracker.Fail(Id, EcoMoveFailure::Interrupted);
		}
		break;
	default:
		Tracker.Fail(Id, EcoMoveFailure::NoPath);
		break;
	}
	return Id;
}

FGameplayTag UEcoNavMeshLocomotionComponent::GetCurrentGait() const
{
	return Tracker.IsMoving() ? CurrentGait : FGameplayTag();
}

FEcoMoveStatus UEcoNavMeshLocomotionComponent::GetStatus(const FEcoMoveId Id) const
{
	return Tracker.GetStatus(Id);
}

void UEcoNavMeshLocomotionComponent::Stop(const FEcoMoveId Id)
{
	if (Tracker.Stop(Id))
	{
		StopControllerMove();
	}
}

void UEcoNavMeshLocomotionComponent::StopControllerMove()
{
	AAIController* const Controller = MovingController.Get();
	const FAIRequestID RequestId = CurrentRequestId;
	CurrentRequestId = FAIRequestID::InvalidRequest;
	MovingController.Reset();

	const UPathFollowingComponent* const PathFollowing = Controller ? Controller->GetPathFollowingComponent() : nullptr;
	if (PathFollowing && RequestId.IsValid() && PathFollowing->GetCurrentRequestId().GetID() == RequestId.GetID())
	{
		Controller->StopMovement();
	}
}
