// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "AIController.h"
#include "EcoSimLog.h"
#include "GameFramework/NavMovementInterface.h"
#include "GameFramework/Pawn.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationData.h"
#include "NavigationSystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoNavMeshLocomotionComponent)

namespace EcoNavMeshFailure
{
	const FName NoController(TEXT("NoController"));
	const FName NoMovement(TEXT("NoMovement"));
	const FName NoNavigation(TEXT("NoNavigation"));
	const FName NoNavMesh(TEXT("NoNavMesh"));
	const FName OffNavMesh(TEXT("OffNavMesh"));
	const FName TargetOffNavMesh(TEXT("TargetOffNavMesh"));
}

UEcoNavMeshLocomotionComponent::UEcoNavMeshLocomotionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FEcoMoveId UEcoNavMeshLocomotionComponent::MoveTo(const FEcoMoveRequest& Request)
{
	const FEcoMoveId Id = Tracker.Begin();
	UnbindMoveEvents();
	APawn* const Pawn = Cast<APawn>(GetOwner());
	AAIController* const Controller = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;

	FName Refusal = CheckSetup(Pawn, Controller);
	if (Refusal.IsNone() && Request.HasTargetActor() && !Request.GetTargetActor())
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

	// The engine reports the old move's abort inside MoveTo, before returning the new id;
	// with no id stored, that report is not taken for the new move.
	CurrentRequestId = FAIRequestID::InvalidRequest;
	CurrentMovePath.Reset();
	UPathFollowingComponent* const PathFollowingComponent = Controller->GetPathFollowingComponent();
	BindPathFollowing(PathFollowingComponent);

	float AcceptanceRadius = Request.AcceptanceRadius.Get(DefaultAcceptanceRadius);
	if (AcceptanceRadius < 0.f)
	{
		// The engine reads -1 as its own default and any other negative radius as an invalid request.
		const FString Message = FString::Printf(TEXT("EcoSim: %s was given an acceptance radius of %.1f; a radius is 0 or more, so it moves with 0."), *GetOwner()->GetActorNameOrLabel(), AcceptanceRadius);
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
		AcceptanceRadius = 0.f;
	}

	const TOptional<FVector> Destination = Request.HasTargetActor() ? TOptional<FVector>() : Request.Location;
	const FAIMoveRequest Goal = Request.HasTargetActor() ? FAIMoveRequest(Request.GetTargetActor()) : FAIMoveRequest(Request.Location);
	const FAIMoveRequest MoveRequest = MakeAIMoveRequest(Goal, AcceptanceRadius, *Controller);
	const FPathFollowingRequestResult Result = Controller->MoveTo(MoveRequest);
	switch (Result.Code)
	{
	case EPathFollowingRequestResult::AlreadyAtGoal:
		Tracker.Arrive(Id);
		LastArrival = FArrival{ .Destination = Destination, .StoppedAt = Pawn->GetNavAgentLocation() };
		break;
	case EPathFollowingRequestResult::RequestSuccessful:
		// The request can end inside MoveTo after its id was stored, on a path update or a custom nav link starting its
		// segment, so its result was reported before this locomotion knew the id.
		if (PathFollowingComponent->GetCurrentRequestId().GetID() == Result.MoveId.GetID())
		{
			// The path the path-following component runs: set only when a move starts (RequestMove)
			// and refilled on each repath. Read from it, not from MoveTo,
			// which a project's controller can override without handing it back.
			CurrentMoveId = Id;
			CurrentRequestId = Result.MoveId;
			CurrentMoveRequest = MoveRequest;
			CurrentDestination = Destination;
			CurrentMovePath = PathFollowingComponent->GetPath();
			MovingController = Controller;
		}
		else
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s's move ended as it started, on a path update or a custom nav link of its AI controller."), *GetOwner()->GetActorNameOrLabel());
			Tracker.Fail(Id, EcoMoveFailure::Interrupted);
		}
		break;
	default:
		Tracker.Fail(Id, EcoMoveFailure::NoPath);
		break;
	}

	if (Tracker.IsMoving())
	{
		// Unpossessing clears the controller's move without reporting its end, which would leave it moving forever.
		Pawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &UEcoNavMeshLocomotionComponent::OnControllerChanged);
		BoundPawn = Pawn;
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

FEcoMoveStatus UEcoNavMeshLocomotionComponent::GetStatus(const FEcoMoveId Id) const
{
	return Tracker.GetStatus(Id);
}

FEcoMoveId UEcoNavMeshLocomotionComponent::GetLatestMove() const
{
	return Tracker.GetLatest();
}

void UEcoNavMeshLocomotionComponent::Stop(const FEcoMoveId Id)
{
	if (Tracker.Stop(Id))
	{
		StopControllerMove();
	}
}

FEcoReachablePoint UEcoNavMeshLocomotionComponent::FindRandomReachablePoint(const float Radius)
{
	const APawn* const Pawn = Cast<APawn>(GetOwner());
	const AAIController* const Controller = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
	const FName Problem = CheckSetup(Pawn, Controller);
	if (!Problem.IsNone())
	{
		return FEcoReachablePoint{ .FailureReason = Problem };
	}

	// The NavMesh, start and filter the controller's moves use (AAIController::BuildPathfindingQuery),
	// so a point found here is one its MoveTo reaches; the engine searches outwards
	// from the creature's polygon, so the point is connected. CheckSetup has found the NavMesh.
	const UNavigationSystemV1* const Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const FVector Origin = Pawn->GetNavAgentLocation();
	const ANavigationData* const NavData = Navigation->GetNavDataForProps(Controller->GetNavAgentPropertiesRef(), Origin);
	const UPathFollowingComponent* const PathFollowingComponent = Controller->GetPathFollowingComponent();
	const float ArrivalRadius = FMath::Max(DefaultAcceptanceRadius, 0.f);
	if (Radius <= 0.f)
	{
		static const FName Misuse(TEXT("RadiusNotPositive"));
		if (!WarnedProblems.Contains(Misuse))
		{
			WarnedProblems.Add(Misuse);
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s was asked for a random point within %.1f cm; a radius is more than 0, so it finds none."), *GetOwner()->GetActorNameOrLabel(), Radius);
		}
	}
	else if (PathFollowingComponent && PathFollowingComponent->HasReached(MakeAIMoveRequest(FAIMoveRequest(Origin + FVector(Radius, 0.0, 0.0)), ArrivalRadius, *Controller)))
	{
		// The creature already counts as at the circle's edge, so at every point in it: each would end a default move
		// without a step, and the search below would skip them all.
		static const FName WithinArrival(TEXT("RadiusWithinArrival"));
		if (!WarnedProblems.Contains(WithinArrival))
		{
			WarnedProblems.Add(WithinArrival);
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s was asked for a random point within %.1f cm, which all lies where it already counts as arrived (Default Acceptance Radius %.1f cm, plus 1.1 times its capsule radius with Use Agent Radius on), so it finds none."), *GetOwner()->GetActorNameOrLabel(), Radius, ArrivalRadius);
		}
	}
	else
	{
		// Pathfinding finds the creature's polygon only within the NavMesh's default query extent (InitPathfinding),
		// but the random point search looks any distance above or below it,
		// so it starts from the creature's projected position.
		const FSharedConstNavQueryFilter Filter = UNavigationQueryFilter::GetQueryFilter(*NavData, Controller, Controller->GetDefaultNavigationFilterClass());
		FNavLocation Start;
		if (!NavData->ProjectPoint(Origin, Start, NavData->GetDefaultQueryExtent(), Filter, Controller))
		{
			return FEcoReachablePoint{ .FailureReason = EcoNavMeshFailure::OffNavMesh };
		}

		// Each query samples at most 4 polygons with 4 tries each (findRandomPointAroundCircle),
		// so on large flat polygons a small circle is often missed: on open ground one query misses 300 cm
		// about half the time, 1000 cm 1 in 100. A point the creature already stands at, as the engine's
		// already-at-goal check on a default move says, would end that move without a step, so it is skipped too.
		constexpr int32 Attempts = 8;
		for (int32 Attempt = 0; Attempt < Attempts; ++Attempt)
		{
			FNavLocation Point;
			if (!NavData->GetRandomReachablePointInRadius(Start.Location, Radius, Point, Filter, Controller))
			{
				continue;
			}

			const FAIMoveRequest DefaultMove = MakeAIMoveRequest(FAIMoveRequest(Point.Location), ArrivalRadius, *Controller);
			const bool bAlreadyThere = PathFollowingComponent && PathFollowingComponent->HasReached(DefaultMove);
			if (!bAlreadyThere)
			{
				return FEcoReachablePoint{ .Location = Point.Location };
			}
		}
	}

	return FEcoReachablePoint{ .FailureReason = EcoMoveFailure::NoReachablePoint };
}

TOptional<FVector> UEcoNavMeshLocomotionComponent::GetLocation() const
{
	// The pawn's own, as everywhere in this locomotion: the controller's reads (0,0,0) without a pawn,
	// and while it possesses one, until it sets it (AController::OnPossess calls PossessedBy before SetPawn).
	const APawn* const Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Pawn->GetNavAgentLocation() : TOptional<FVector>();
}

FEcoReachTest UEcoNavMeshLocomotionComponent::CanReach(const FVector& Location)
{
	const APawn* const Pawn = Cast<APawn>(GetOwner());
	const AAIController* const Controller = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
	const FName Problem = CheckSetup(Pawn, Controller);
	if (!Problem.IsNone())
	{
		return FEcoReachTest{ .Result = EEcoReach::CannotTell, .FailureReason = Problem };
	}

	// The NavMesh and filter the controller's moves use, as for the point query; CheckSetup has found the NavMesh.
	UNavigationSystemV1* const Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const FVector Origin = Pawn->GetNavAgentLocation();
	const ANavigationData* const NavData = Navigation->GetNavDataForProps(Controller->GetNavAgentPropertiesRef(), Origin);
	const FSharedConstNavQueryFilter Filter = UNavigationQueryFilter::GetQueryFilter(*NavData, Controller, Controller->GetDefaultNavigationFilterClass());

	// The engine's test answers only true or false, and an end off the NavMesh fails it as no path would,
	// so both ends are looked for first. Pathfinding looks in the default extent raised by the NavMesh's height
	// compensation (FPImplRecastNavMesh::InitPathfinding), which ProjectPoint adds itself (ProjectPointToNavMesh).
	FNavLocation OnNavMesh;
	if (!NavData->ProjectPoint(Origin, OnNavMesh, NavData->GetDefaultQueryExtent(), Filter, Controller))
	{
		return FEcoReachTest{ .Result = EEcoReach::CannotTell, .FailureReason = EcoNavMeshFailure::OffNavMesh };
	}

	if (!NavData->ProjectPoint(Location, OnNavMesh, NavData->GetDefaultQueryExtent(), Filter, Controller))
	{
		return FEcoReachTest{ .Result = EEcoReach::Unreachable, .FailureReason = EcoNavMeshFailure::TargetOffNavMesh };
	}

	// Hierarchical tests whether both ends are connected through NavMesh clusters, with no node budget,
	// when the filter is the NavMesh's default one, which the query gets when the controller has no filter class;
	// with another filter it searches a full path (ARecastNavMesh::TestHierarchicalPath). Compiled without
	// cluster links, hierarchical fails every test, so a full search is used. A partial path counts as none.
#if WITH_NAVMESH_CLUSTER_LINKS
	constexpr EPathFindingMode::Type Mode = EPathFindingMode::Hierarchical;
#else
	constexpr EPathFindingMode::Type Mode = EPathFindingMode::Regular;
#endif
	const FPathFindingQuery Query(Controller, *NavData, Origin, Location, Filter);
	if (!Navigation->TestPathSync(Query, Mode))
	{
		return FEcoReachTest{ .Result = EEcoReach::Unreachable, .FailureReason = EcoMoveFailure::NoPath };
	}

	return FEcoReachTest{ .Result = EEcoReach::Reachable };
}

bool UEcoNavMeshLocomotionComponent::IsAt(const FVector& Location) const
{
	const APawn* const Pawn = Cast<APawn>(GetOwner());
	const AAIController* const Controller = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
	const UPathFollowingComponent* const PathFollowingComponent = Controller ? Controller->GetPathFollowingComponent() : nullptr;
	UNavigationSystemV1* const Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!PathFollowingComponent || !Navigation)
	{
		return false;
	}

	// The engine can end a walk farther from its goal than the check below accepts: within reach of the last path point
	// before it, a corner or the border of a nav area. A request can also have a wider radius of its own.
	// So the place its last move arrived at counts until the creature leaves where it stopped.
	const bool bArrivedThere = LastArrival.IsSet() && LastArrival->Destination == Location;
	if (bArrivedThere && FVector::Dist(LastArrival->StoppedAt, Pawn->GetNavAgentLocation()) <= StoppedTolerance)
	{
		return true;
	}

	// The same steps as the engine's already-at-goal check (AAIController::MoveTo): the point is taken to the NavMesh,
	// then tested flat and by height. A point well above the ground would fail the height test if tested as it is.
	FNavLocation OnNavMesh;
	if (!Navigation->ProjectPointToNavigation(Location, OnNavMesh, INVALID_NAVEXTENT, &Controller->GetNavAgentPropertiesRef()))
	{
		return false;
	}

	return PathFollowingComponent->HasReached(MakeAIMoveRequest(FAIMoveRequest(OnNavMesh.Location), FMath::Max(DefaultAcceptanceRadius, 0.f), *Controller));
}

FEcoMoveStatus UEcoNavMeshLocomotionComponent::ToMoveStatus(const FPathFollowingResult& Result)
{
	switch (Result.Code)
	{
	case EPathFollowingResult::Success:
		return FEcoMoveStatus{ EEcoMoveState::Arrived, NAME_None };
	case EPathFollowingResult::Blocked:
		return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::Stuck };
	case EPathFollowingResult::Invalid:
		return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::NoPath };
	case EPathFollowingResult::Aborted:
		if (Result.HasFlag(FPathFollowingResultFlags::InvalidPath))
		{
			// The path became unusable, as when a repath finds no path at all.
			return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::NoPath };
		}
		break;
	default:
		break;
	}

	// Any other abort, and OffPath, come from something else using the controller: this locomotion ends its own
	// moves in the tracker before it stops or replaces them.
	return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::Interrupted };
}

void UEcoNavMeshLocomotionComponent::BeginPlay()
{
	Super::BeginPlay();
	Tracker.SetOwnerName(GetOwner()->GetActorNameOrLabel());
}

void UEcoNavMeshLocomotionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// A move nobody tracks any more would drive the pawn on, so it is ended and stopped; a dying pawn's controller was
	// unpossessed before this, so there is nothing left to stop.
	// The tracker keeps answering GetStatus and Stop: the agent component may end its action after this.
	if (Tracker.IsMoving())
	{
		Tracker.Fail(CurrentMoveId, EcoMoveFailure::Interrupted);
	}
	StopControllerMove();
	UnbindPathFollowing();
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
	const FNavPathSharedPtr MovePath = MoveTemp(CurrentMovePath);
	MovingController.Reset();
	UnbindMoveEvents();

	// The engine keeps a repath that found only part of the way, even with partial paths off, as when a followed
	// target walks out of reach (ANavigationData::TickActor), and ends the move at the end of that part. Its own rule,
	// success on a path that is not partial (UPathFollowingComponent::OnPathFinished), is read from this move's path:
	// the component's copy may already describe a move another listener of this result started.
	// Within the radius it still counts as arrived, as the next order's already-at-goal check would say.
	FEcoMoveStatus Final = ToMoveStatus(Result);
	const UPathFollowingComponent* const PathFollowingComponent = BoundPathFollowingComponent.Get();
	const bool bEndedShortOfGoal = Final.State == EEcoMoveState::Arrived && MovePath.IsValid() && MovePath->IsPartial();
	if (bEndedShortOfGoal && !(PathFollowingComponent && PathFollowingComponent->HasReached(CurrentMoveRequest)))
	{
		Final = FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::NoPath };
	}
	const bool bEnded = Final.State == EEcoMoveState::Arrived ? Tracker.Arrive(CurrentMoveId) : Tracker.Fail(CurrentMoveId, Final.FailureReason);
	const APawn* const Pawn = Cast<APawn>(GetOwner());
	if (bEnded && Final.State == EEcoMoveState::Arrived && Pawn)
	{
		LastArrival = FArrival{ .Destination = CurrentDestination, .StoppedAt = Pawn->GetNavAgentLocation() };
	}

	if (bEnded && Final.FailureReason == EcoMoveFailure::Interrupted)
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s's move was interrupted by something else using its AI controller (%s)."), *GetOwner()->GetActorNameOrLabel(), *Result.ToString());
	}
}

void UEcoNavMeshLocomotionComponent::OnTargetEndPlay(AActor* const Actor, const EEndPlayReason::Type Reason)
{
	UnbindMoveEvents();
	if (Tracker.Fail(CurrentMoveId, EcoMoveFailure::TargetGone))
	{
		StopControllerMove();
	}
}

void UEcoNavMeshLocomotionComponent::OnControllerChanged(APawn* const Pawn, AController* const OldController, AController* const NewController)
{
	// Every dying or streamed-out pawn is unpossessed first, so this is no warning; the reason says what happened.
	UnbindMoveEvents();
	if (Tracker.Fail(CurrentMoveId, EcoNavMeshFailure::NoController))
	{
		StopControllerMove();
	}
}

void UEcoNavMeshLocomotionComponent::BindPathFollowing(UPathFollowingComponent* const PathFollowingComponent)
{
	if (BoundPathFollowingComponent.Get() == PathFollowingComponent)
	{
		return;
	}

	UnbindPathFollowing();
	if (PathFollowingComponent)
	{
		RequestFinishedHandle = PathFollowingComponent->OnRequestFinished.AddUObject(this, &UEcoNavMeshLocomotionComponent::OnRequestFinished);
		BoundPathFollowingComponent = PathFollowingComponent;
	}
}

void UEcoNavMeshLocomotionComponent::UnbindPathFollowing()
{
	if (UPathFollowingComponent* const PathFollowingComponent = BoundPathFollowingComponent.Get())
	{
		PathFollowingComponent->OnRequestFinished.Remove(RequestFinishedHandle);
	}
	BoundPathFollowingComponent.Reset();
	RequestFinishedHandle.Reset();
}

void UEcoNavMeshLocomotionComponent::UnbindMoveEvents()
{
	if (AActor* const Target = BoundTarget.Get())
	{
		Target->OnEndPlay.RemoveDynamic(this, &UEcoNavMeshLocomotionComponent::OnTargetEndPlay);
	}
	BoundTarget.Reset();

	if (APawn* const Pawn = BoundPawn.Get())
	{
		Pawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UEcoNavMeshLocomotionComponent::OnControllerChanged);
	}
	BoundPawn.Reset();
}

void UEcoNavMeshLocomotionComponent::StopControllerMove()
{
	UnbindMoveEvents();
	AAIController* const Controller = MovingController.Get();
	const FAIRequestID RequestId = CurrentRequestId;
	CurrentRequestId = FAIRequestID::InvalidRequest;
	CurrentMovePath.Reset();
	MovingController.Reset();

	const UPathFollowingComponent* const PathFollowingComponent = Controller ? Controller->GetPathFollowingComponent() : nullptr;
	if (PathFollowingComponent && RequestId.IsValid() && PathFollowingComponent->GetCurrentRequestId().GetID() == RequestId.GetID())
	{
		Controller->StopMovement();
	}
}

FName UEcoNavMeshLocomotionComponent::CheckSetup(const APawn* const Pawn, const AAIController* const Controller)
{
	// Looked for only until found, as finding a component is too slow for every move.
	bHasMovement = bHasMovement || (Pawn && Pawn->FindComponentByInterface<INavMovementInterface>());

	FName Reason;
	const TCHAR* Problem = nullptr;
	if (!Controller)
	{
		Reason = EcoNavMeshFailure::NoController;
		Problem = TEXT("it is not a pawn possessed by an AI controller. Set its Auto Possess AI to Placed in World or Spawned.");
	}
	else if (!bHasMovement)
	{
		Reason = EcoNavMeshFailure::NoMovement;
		Problem = TEXT("its pawn has no movement component its AI controller can drive.");
	}
	else if (!GetWorld()->GetNavigationSystem())
	{
		// Without one, the engine's MoveTo replaces the destination with the world origin:
		// a creature standing there reads as arrived, and anywhere else the move fails with no reason given.
		Reason = EcoNavMeshFailure::NoNavigation;
		Problem = TEXT("its world has no navigation system. Check Enable Navigation System in the level's World Settings.");
	}
	else if (const UNavigationSystemV1* const Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		!Navigation || !Navigation->GetNavDataForProps(Controller->GetNavAgentPropertiesRef(), Pawn->GetNavAgentLocation()))
	{
		// Without one, the engine's MoveTo fails with no reason given and the point query finds nothing.
		// The engine falls back to the best-fitting or main NavMesh,
		// even one built for a smaller agent, so only a world with none gets here.
		Reason = EcoNavMeshFailure::NoNavMesh;
		Problem = TEXT("its world has no NavMesh, or the streamed level that holds it has not loaded yet. Place a Nav Mesh Bounds Volume over the ground it walks on.");
	}

	if (!Reason.IsNone() && !WarnedProblems.Contains(Reason))
	{
		WarnedProblems.Add(Reason);
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s cannot move: %s"), *GetOwner()->GetActorNameOrLabel(), Problem);
	}

	return Reason;
}

FAIMoveRequest UEcoNavMeshLocomotionComponent::MakeAIMoveRequest(FAIMoveRequest Goal, const float AcceptanceRadius, const AAIController& Controller) const
{
	// The engine's MoveToLocation and MoveToActor use the controller's default filter when given none; MoveTo doesn't.
	Goal.SetAcceptanceRadius(AcceptanceRadius)
		.SetNavigationFilter(Controller.GetDefaultNavigationFilterClass())
		.SetAllowPartialPath(false)
		.SetReachTestIncludesAgentRadius(bUseAgentRadius)
		.SetReachTestIncludesGoalRadius(false);
	return Goal;
}
