// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "AIController.h"
#include "EcoSimLog.h"
#include "GameFramework/Pawn.h"
#include "Locomotion/EcoPathFollowingResult.h"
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
	UnbindTarget();
	const APawn* const Pawn = Cast<APawn>(GetOwner());
	AAIController* const Controller = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;

	FName Refusal;
	if (!Controller)
	{
		Refusal = EcoNavMeshFailure::NoController;
		WarnOnce(Refusal, TEXT("it is not a pawn possessed by an AI controller. Set its Auto Possess AI to Placed in World or Spawned."));
	}
	else if (!Pawn->GetMovementComponent())
	{
		Refusal = EcoNavMeshFailure::NoMovement;
		WarnOnce(Refusal, TEXT("its pawn has no movement component, such as Character Movement."));
	}
	else if (!GetWorld()->GetNavigationSystem())
	{
		// Without one, the engine's MoveTo replaces the destination with the creature's own spot and reports it reached.
		Refusal = EcoNavMeshFailure::NoNavigation;
		WarnOnce(Refusal, TEXT("its world has no navigation system. Check Enable Navigation System in the level's World Settings."));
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
	UPathFollowingComponent* const PathFollowing = Controller->GetPathFollowingComponent();
	BindPathFollowing(PathFollowing);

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
		if (PathFollowing->GetCurrentRequestId().GetID() == Result.MoveId.GetID())
		{
			CurrentMove = Id;
			CurrentRequestId = Result.MoveId;
			MovingController = Controller;
		}
		else
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s's move was replaced by another move on its AI controller as it started."), *GetOwner()->GetActorNameOrLabel());
			Tracker.Fail(Id, EcoMoveFailure::Interrupted);
		}
		break;
	default:
		Tracker.Fail(Id, EcoMoveFailure::NoPath);
		break;
	}

	if (Request.HasTargetActor() && Tracker.IsMoving())
	{
		// Listening to the target's EndPlay leaves the target as it is, which is what the request's const promises.
		if (AActor* const Target = const_cast<AActor*>(Request.GetTargetActor()))
		{
			Target->OnEndPlay.AddUniqueDynamic(this, &UEcoNavMeshLocomotionComponent::OnTargetEndPlay);
			BoundTarget = Target;
		}
		else if (Tracker.Fail(Id, EcoMoveFailure::TargetGone))
		{
			// Gone during MoveTo, destroyed by something that reacted to the old move's abort.
			StopControllerMove();
		}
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

void UEcoNavMeshLocomotionComponent::BeginPlay()
{
	Super::BeginPlay();
	Tracker.SetOwnerName(GetOwner()->GetActorNameOrLabel());
}

void UEcoNavMeshLocomotionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The tracker keeps answering GetStatus and Stop: the agent component may end its action after this.
	UnbindTarget();
	UnbindPathFollowing();
	CurrentRequestId = FAIRequestID::InvalidRequest;
	MovingController.Reset();
	Super::EndPlay(EndPlayReason);
}

void UEcoNavMeshLocomotionComponent::OnRequestFinished(const FAIRequestID RequestId, const FPathFollowingResult& Result)
{
	// Only the current move's result counts: an older move's abort, or a move that finished inside MoveTo, is ignored.
	if (!CurrentRequestId.IsValid() || RequestId.GetID() != CurrentRequestId.GetID())
	{
		return;
	}

	CurrentRequestId = FAIRequestID::InvalidRequest;
	MovingController.Reset();
	UnbindTarget();

	const FEcoMoveStatus Final = EcoNavMesh::ToMoveStatus(Result);
	const bool bEnded = Final.State == EEcoMoveState::Arrived ? Tracker.Arrive(CurrentMove) : Tracker.Fail(CurrentMove, Final.FailureReason);
	if (bEnded && Final.FailureReason == EcoMoveFailure::Interrupted)
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s's move was interrupted by something else using its AI controller (%s)."), *GetOwner()->GetActorNameOrLabel(), *Result.ToString());
	}
}

void UEcoNavMeshLocomotionComponent::OnTargetEndPlay(AActor* const Actor, const EEndPlayReason::Type Reason)
{
	UnbindTarget();
	if (Tracker.Fail(CurrentMove, EcoMoveFailure::TargetGone))
	{
		StopControllerMove();
	}
}

void UEcoNavMeshLocomotionComponent::BindPathFollowing(UPathFollowingComponent* const PathFollowing)
{
	if (BoundPathFollowing.Get() == PathFollowing)
	{
		return;
	}

	UnbindPathFollowing();
	if (PathFollowing)
	{
		RequestFinishedHandle = PathFollowing->OnRequestFinished.AddUObject(this, &UEcoNavMeshLocomotionComponent::OnRequestFinished);
		BoundPathFollowing = PathFollowing;
	}
}

void UEcoNavMeshLocomotionComponent::UnbindPathFollowing()
{
	if (UPathFollowingComponent* const PathFollowing = BoundPathFollowing.Get())
	{
		PathFollowing->OnRequestFinished.Remove(RequestFinishedHandle);
	}
	BoundPathFollowing.Reset();
	RequestFinishedHandle.Reset();
}

void UEcoNavMeshLocomotionComponent::UnbindTarget()
{
	if (AActor* const Target = BoundTarget.Get())
	{
		Target->OnEndPlay.RemoveDynamic(this, &UEcoNavMeshLocomotionComponent::OnTargetEndPlay);
	}
	BoundTarget.Reset();
}

void UEcoNavMeshLocomotionComponent::StopControllerMove()
{
	UnbindTarget();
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

void UEcoNavMeshLocomotionComponent::WarnOnce(const FName Reason, const TCHAR* const Problem)
{
	bool bAlreadyWarned = false;
	WarnedRefusals.Add(Reason, &bAlreadyWarned);
	if (!bAlreadyWarned)
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s cannot move: %s"), *GetOwner()->GetActorNameOrLabel(), Problem);
	}
}
