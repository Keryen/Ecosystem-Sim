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
#include "TimerManager.h"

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
	CurrentRequest = Request;
	StartMove(Id, Request);
	return Id;
}

void UEcoNavMeshLocomotionComponent::StartMove(const FEcoMoveId Id, const FEcoMoveRequest Request)
{
	CancelWaitingMove();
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
		return;
	}

	// The engine reports the old move's abort inside MoveTo, before returning the new id;
	// with no id stored, that report is not taken for the new move.
	CurrentRequestId = FAIRequestID::InvalidRequest;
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

	const FAIMoveRequest Goal = Request.HasTargetActor() ? FAIMoveRequest(Request.GetTargetActor()) : FAIMoveRequest(Request.Location);
	const FAIMoveRequest MoveRequest = MakeAIMoveRequest(Goal, AcceptanceRadius, *Controller);

	// Read before the order: the engine reports a refused move as finished, and what listens can unlock it there.
	const bool bWasLocked = IsMovementLocked();
	const FPathFollowingRequestResult Result = Controller->MoveTo(MoveRequest);
	switch (Result.Code)
	{
	case EPathFollowingRequestResult::AlreadyAtGoal:
		Tracker.Arrive(Id);
		break;
	case EPathFollowingRequestResult::RequestSuccessful:
		// The request can end inside MoveTo after its id was stored, on a path update or a custom nav link starting its
		// segment, so its result was reported before this locomotion knew the id.
		if (PathFollowingComponent->GetCurrentRequestId().GetID() == Result.MoveId.GetID())
		{
			CurrentMoveId = Id;
			CurrentRequestId = Result.MoveId;
			MovingController = Controller;
		}
		else
		{
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s's move ended as it started, on a path update or a custom nav link of its AI controller."), *GetOwner()->GetActorNameOrLabel());
			Tracker.Fail(Id, EcoMoveFailure::Interrupted);
		}
		break;
	default:
	{
		// Locked path following refuses every move that needs a path. The engine only pauses a move under way,
		// so a new one waits too.
		if (bWasLocked)
		{
			CurrentMoveId = Id;
			StartMoveNextTick();
			break;
		}

		// The engine does not say why it refused. When the cause is the agent, the reason says so,
		// as every other destination would be refused too. Only the start matters here, so the goal is the agent's
		// own place: the actor to reach can be gone by now, which the engine's query does not check.
		FPathFindingQuery Query;
		FNavLocation Start;
		const FName AgentProblem = BuildPathQuery(Pawn->GetNavAgentLocation(), *Pawn, *Controller, Query, Start);
		Tracker.Fail(Id, AgentProblem.IsNone() ? EcoMoveFailure::NoPath : AgentProblem);
		break;
	}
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
}

FEcoMoveStatus UEcoNavMeshLocomotionComponent::GetStatus(const FEcoMoveId Id) const
{
	FEcoMoveStatus Status = Tracker.GetStatus(Id);
	if (Status.State == EEcoMoveState::Moving && IsMovementLocked())
	{
		Status.WaitReason = EcoMoveWait::MovementLocked;
	}

	return Status;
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

	const FVector Origin = Pawn->GetNavAgentLocation();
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
		// The agent already counts as at the circle's edge, so at every point in it: each would end a default move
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
		// The NavMesh, start and filter of the controller's moves, so a point found here is one its MoveTo reaches;
		// the engine searches outwards from the agent's polygon, so the point is connected.
		// It looks for that polygon any distance above or below, farther than a move does,
		// so the search starts from the agent's place on the NavMesh.
		FPathFindingQuery Query;
		FNavLocation Start;
		const FName AgentProblem = BuildPathQuery(Origin, *Pawn, *Controller, Query, Start);
		if (!AgentProblem.IsNone())
		{
			return FEcoReachablePoint{ .FailureReason = AgentProblem };
		}

		// Each query samples at most 4 polygons with 4 tries each (findRandomPointAroundCircle),
		// so on large flat polygons a small circle is often missed: on open ground one query misses 300 cm
		// about half the time, 1000 cm 1 in 100. A point the agent already stands at, as the engine's
		// already-at-goal check on a default move says, would end that move without a step, so it is skipped too.
		constexpr int32 Attempts = 8;
		for (int32 Attempt = 0; Attempt < Attempts; ++Attempt)
		{
			FNavLocation Point;
			if (!Query.NavData->GetRandomReachablePointInRadius(Start.Location, Radius, Point, Query.QueryFilter, Controller))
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

FEcoReachTest UEcoNavMeshLocomotionComponent::CanReach(const FVector& Location)
{
	const APawn* const Pawn = Cast<APawn>(GetOwner());
	const AAIController* const Controller = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
	const FName Problem = CheckSetup(Pawn, Controller);
	if (!Problem.IsNone())
	{
		return FEcoReachTest{ .Result = EEcoReach::CannotTell, .FailureReason = Problem };
	}

	// The end is where a move there ends: AAIController::MoveTo takes its goal to the NavMesh first, by flat distance.
	// The path search takes the nearest NavMesh in height too, which can be another floor.
	UNavigationSystemV1* const Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Goal;
	const bool bHasGoal = Navigation->ProjectPointToNavigation(Location, Goal, INVALID_NAVEXTENT, &Controller->GetNavAgentPropertiesRef());

	// The engine's test answers only true or false, and an end off the NavMesh fails it as no path would,
	// so both ends are looked for first.
	FPathFindingQuery Query;
	FNavLocation OnNavMesh;
	const FName AgentProblem = BuildPathQuery(Goal.Location, *Pawn, *Controller, Query, OnNavMesh);
	if (!AgentProblem.IsNone())
	{
		return FEcoReachTest{ .Result = EEcoReach::CannotTell, .FailureReason = AgentProblem };
	}

	if (!bHasGoal || !Query.NavData->ProjectPoint(Goal.Location, OnNavMesh, Query.NavData->GetDefaultQueryExtent(), Query.QueryFilter, Controller))
	{
		return FEcoReachTest{ .Result = EEcoReach::Unreachable, .FailureReason = EcoNavMeshFailure::TargetOffNavMesh };
	}

	// Hierarchical tests whether both ends are connected through NavMesh clusters
	// when the filter is the NavMesh's default one, which the query gets when the controller has no filter class;
	// with another filter it searches a full path (ARecastNavMesh::TestHierarchicalPath). Compiled without
	// cluster links, hierarchical fails every test, so a full search is used. A partial path counts as none.
#if WITH_NAVMESH_CLUSTER_LINKS
	constexpr EPathFindingMode::Type Mode = EPathFindingMode::Hierarchical;
#else
	constexpr EPathFindingMode::Type Mode = EPathFindingMode::Regular;
#endif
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

	// Any other abort comes from something else using the controller: this locomotion ends its own moves
	// in the tracker before it stops or replaces them.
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

void UEcoNavMeshLocomotionComponent::StartMoveNextTick()
{
	WaitTimer = GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UEcoNavMeshLocomotionComponent::StartWaitingMove);
}

void UEcoNavMeshLocomotionComponent::StartWaitingMove()
{
	if (IsMovementLocked())
	{
		StartMoveNextTick();
		return;
	}

	StartMove(CurrentMoveId, CurrentRequest);
}

void UEcoNavMeshLocomotionComponent::CancelWaitingMove()
{
	if (WaitTimer.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(WaitTimer);
	}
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

	// An unlock found the agent moved off the path meanwhile. The same order is given again from where it is,
	// at the next tick, as this move is still ending.
	if (Result.Code == EPathFollowingResult::OffPath)
	{
		StartMoveNextTick();
		return;
	}

	UnbindMoveEvents();

	// The engine keeps a repath that found only part of the way, even with partial paths off, as when a followed
	// target walks out of reach (ANavigationData::TickActor), and ends the move at the end of that part as a success.
	// Its own record then says that the goal was not reached (UPathFollowingComponent::OnPathFinished).
	FEcoMoveStatus Final = ToMoveStatus(Result);
	const UPathFollowingComponent* const PathFollowingComponent = BoundPathFollowingComponent.Get();
	if (Final.State == EEcoMoveState::Arrived && PathFollowingComponent && !PathFollowingComponent->DidMoveReachGoal())
	{
		Final = FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::NoPath };
	}
	const bool bEnded = Final.State == EEcoMoveState::Arrived ? Tracker.Arrive(CurrentMoveId) : Tracker.Fail(CurrentMoveId, Final.FailureReason);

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
	CancelWaitingMove();
	UnbindMoveEvents();
	AAIController* const Controller = MovingController.Get();
	const FAIRequestID RequestId = CurrentRequestId;
	CurrentRequestId = FAIRequestID::InvalidRequest;
	MovingController.Reset();

	const UPathFollowingComponent* const PathFollowingComponent = Controller ? Controller->GetPathFollowingComponent() : nullptr;
	if (PathFollowingComponent && RequestId.IsValid() && PathFollowingComponent->GetCurrentRequestId().GetID() == RequestId.GetID())
	{
		Controller->StopMovement();
	}
}

bool UEcoNavMeshLocomotionComponent::IsMovementLocked() const
{
	const UPathFollowingComponent* const PathFollowingComponent = BoundPathFollowingComponent.Get();
	return PathFollowingComponent && PathFollowingComponent->IsResourceLocked();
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
		// an agent standing there reads as arrived, and anywhere else the move fails with no reason given.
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

FName UEcoNavMeshLocomotionComponent::BuildPathQuery(const FVector& Goal, const APawn& Pawn, const AAIController& Controller, FPathFindingQuery& OutQuery, FNavLocation& OutStart) const
{
	// The acceptance radius takes no part in the query.
	const FVector Origin = Pawn.GetNavAgentLocation();
	if (!Controller.BuildPathfindingQuery(MakeAIMoveRequest(FAIMoveRequest(Goal), 0.f, Controller), Origin, OutQuery))
	{
		return EcoNavMeshFailure::NoNavMesh;
	}

	// Pathfinding looks for both ends in the default extent raised by the NavMesh's height compensation
	// (FPImplRecastNavMesh::InitPathfinding), which ProjectPoint adds itself (ProjectPointToNavMesh).
	const ANavigationData& NavData = *OutQuery.NavData;
	const bool bIsOnNavMesh = NavData.ProjectPoint(Origin, OutStart, NavData.GetDefaultQueryExtent(), OutQuery.QueryFilter, &Controller);
	return bIsOnNavMesh ? FName() : EcoNavMeshFailure::OffNavMesh;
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
