// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "AIController.h"
#include "EcoSimLog.h"
#include "GameFramework/NavMovementInterface.h"
#include "GameFramework/Pawn.h"
#include "Math/UnrealMathUtility.h"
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
	const FName MovementLocked(TEXT("MovementLocked"));
	const FName TargetOffNavMesh(TEXT("TargetOffNavMesh"));
}

namespace
{
	/** True if something locked the controller's path following, which then refuses every move that needs a path. */
	bool IsMovementLocked(const AAIController& Controller)
	{
		const UPathFollowingComponent* const PathFollowingComponent = Controller.GetPathFollowingComponent();
		return PathFollowingComponent && PathFollowingComponent->IsResourceLocked();
	}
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

	if (!Refusal.IsNone())
	{
		// The engine stops the old move when it gets a new one, but a refused order never gets to it.
		StopControllerMove();
		Tracker.Fail(Id, Refusal);
		return Id;
	}

	// The engine reports the end of the old move inside MoveTo, before it returns the new id.
	// With no id stored, that report is not taken for the new move's.
	CurrentRequestId = FAIRequestID::InvalidRequest;
	UPathFollowingComponent* const PathFollowingComponent = Controller->GetPathFollowingComponent();
	BindPathFollowing(PathFollowingComponent);

	float AcceptanceRadius = Request.AcceptanceRadius.Get(DefaultAcceptanceRadius);
	if (AcceptanceRadius < 0.f)
	{
		// The engine reads -1 as its own default, and any other negative radius as an invalid request.
		const FString Message = FString::Printf(TEXT("EcoSim: %s was given an acceptance radius of %.1f; a radius is 0 or more, so it moves with 0."), *GetOwner()->GetActorNameOrLabel(), AcceptanceRadius);
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
		AcceptanceRadius = 0.f;
	}

	const FAIMoveRequest Goal = Request.HasTargetActor() ? FAIMoveRequest(Request.GetTargetActor()) : FAIMoveRequest(Request.Location);
	const FAIMoveRequest MoveRequest = MakeAIMoveRequest(Goal, AcceptanceRadius, *Controller);

	// Read before the order: the engine reports a refused move as finished, and whatever listens can unlock it then.
	const bool bWasLocked = IsMovementLocked(*Controller);
	const FPathFollowingRequestResult Result = Controller->MoveTo(MoveRequest);
	switch (Result.Code)
	{
	case EPathFollowingRequestResult::AlreadyAtGoal:
		Tracker.Arrive(Id);
		break;
	case EPathFollowingRequestResult::RequestSuccessful:
		// The move can end inside MoveTo after its id was stored, on a path update or
		// when a custom nav link starts its segment. Its result was then reported before this locomotion knew the id.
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
		// The engine does not say why it refused. This finds out whether the cause is the agent,
		// as every other destination would then be refused too.
		// Only the start of the path matters, so the goal is the agent's own place.
		// The actor to reach may be gone by now, which the engine's query does not check.
		FPathFindingQuery Query;
		FNavLocation Start;
		const FName AgentProblem = bWasLocked ? EcoNavMeshFailure::MovementLocked : BuildPathQuery(Pawn->GetNavAgentLocation(), *Pawn, *Controller, Query, Start);
		Tracker.Fail(Id, AgentProblem.IsNone() ? EcoMoveFailure::NoPath : AgentProblem);
		break;
	}
	}

	if (Tracker.IsMoving())
	{
		// Unpossessing clears the controller's move without reporting its end, so the move would never end here.
		Pawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &UEcoNavMeshLocomotionComponent::OnControllerChanged);
		BoundPawn = Pawn;
	}

	if (Request.HasTargetActor() && Tracker.IsMoving())
	{
		// Listening to the target's EndPlay does not change the target, so the request's const still holds.
		if (AActor* const Target = const_cast<AActor*>(Request.GetTargetActor()))
		{
			Target->OnEndPlay.AddUniqueDynamic(this, &UEcoNavMeshLocomotionComponent::OnTargetEndPlay);
			BoundTarget = Target;
		}
		else if (Tracker.Fail(Id, EcoMoveFailure::TargetGone))
		{
			// Gone during MoveTo, destroyed by something that reacted to the end of the old move.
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
		// The agent already counts as arrived everywhere in the circle, so the search below would skip every point.
		static const FName WithinArrival(TEXT("RadiusWithinArrival"));
		if (!WarnedProblems.Contains(WithinArrival))
		{
			WarnedProblems.Add(WithinArrival);
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s was asked for a random point within %.1f cm, which all lies where it already counts as arrived (Default Acceptance Radius %.1f cm, plus 1.1 times its capsule radius with Use Agent Radius on), so it finds none."), *GetOwner()->GetActorNameOrLabel(), Radius, ArrivalRadius);
		}
	}
	else
	{
		// Uses the same NavMesh, start and filter as the controller's moves,
		// so its MoveTo can reach the point found here.
		// The search starts from the agent's place on the NavMesh,
		// as the engine's own search looks for it farther above and below than a move does.
		FPathFindingQuery Query;
		FNavLocation Start;
		const FName AgentProblem = BuildPathQuery(Origin, *Pawn, *Controller, Query, Start);
		if (!AgentProblem.IsNone())
		{
			return FEcoReachablePoint{ .FailureReason = AgentProblem };
		}

		// One query often misses a small circle on large flat ground,
		// as it only samples 4 polygons with 4 tries each (findRandomPointAroundCircle).
		// On open ground, it misses a radius of 300 cm about half the time, and one of 1000 cm 1 time in 100.
		// A point where the agent already counts as arrived is skipped too, as going there would take no step.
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

	// The place where a move there would end: AAIController::MoveTo first takes its goal to the NavMesh,
	// by flat distance. The path search takes the nearest NavMesh in height too, which can be another floor.
	UNavigationSystemV1* const Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Goal;
	const bool bHasGoal = Navigation->ProjectPointToNavigation(Location, Goal, INVALID_NAVEXTENT, &Controller->GetNavAgentPropertiesRef());

	// The engine's test answers the same for an end off the NavMesh as for no path, so both ends are checked first.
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

	// Hierarchical only tests whether both ends are connected through NavMesh clusters, which is cheaper.
	// It needs the NavMesh's default filter, which the query has if the controller has no filter class.
	// With another filter it searches a full path (ARecastNavMesh::TestHierarchicalPath).
	// Without cluster links compiled in, it fails every test, so a full search is used. A partial path counts as none.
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

	// The same steps as the engine's check for a move that is already at its goal (AAIController::MoveTo):
	// the point is taken to the NavMesh, and then tested flat and by height.
	// Without the first step, a point well above the ground would fail the height test.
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
			// The path is no longer valid, which happens when a new search finds none.
			return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::NoPath };
		}

		break;
	default:
		break;
	}

	// Something else is using the controller. This locomotion ends its own moves in the tracker
	// before it stops or replaces them, so it never gets here for those.
	return FEcoMoveStatus{ EEcoMoveState::Failed, EcoMoveFailure::Interrupted };
}

void UEcoNavMeshLocomotionComponent::BeginPlay()
{
	Super::BeginPlay();
	Tracker.SetOwnerName(GetOwner()->GetActorNameOrLabel());
}

void UEcoNavMeshLocomotionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Nobody would follow the move any more, so it is ended and stopped.
	// The controller of a dying pawn was unpossessed before this, so there is nothing left to stop.
	// The tracker still answers GetStatus and Stop, as the agent component may end its action after this.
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
	// Ignores the result of an older move, and of one that finished inside MoveTo.
	if (!CurrentRequestId.IsValid() || RequestId.GetID() != CurrentRequestId.GetID())
	{
		return;
	}

	CurrentRequestId = FAIRequestID::InvalidRequest;
	MovingController.Reset();
	UnbindMoveEvents();

	// The engine keeps a new path that only goes part of the way, even with partial paths off,
	// and ends the move at the end of that part as a success (ANavigationData::TickActor).
	// This happens when a followed target walks out of reach.
	// The path-following component still knows that the goal was not reached (UPathFollowingComponent::OnPathFinished).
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
	// Every pawn that dies or is streamed out is unpossessed first, so this is not worth a warning.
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
	MovingController.Reset();

	const UPathFollowingComponent* const PathFollowingComponent = Controller ? Controller->GetPathFollowingComponent() : nullptr;
	if (PathFollowingComponent && RequestId.IsValid() && PathFollowingComponent->GetCurrentRequestId().GetID() == RequestId.GetID())
	{
		Controller->StopMovement();
	}
}

FName UEcoNavMeshLocomotionComponent::CheckSetup(const APawn* const Pawn, const AAIController* const Controller)
{
	// Only looked for until it is found, as finding a component is too slow to do at every move.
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
		// Without one, the engine's MoveTo changes the destination to the world origin.
		// An agent there would count as arrived, and any other move would fail with no reason.
		Reason = EcoNavMeshFailure::NoNavigation;
		Problem = TEXT("its world has no navigation system. Check Enable Navigation System in the level's World Settings.");
	}
	else if (const UNavigationSystemV1* const Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		!Navigation || !Navigation->GetNavDataForProps(Controller->GetNavAgentPropertiesRef(), Pawn->GetNavAgentLocation()))
	{
		// Without one, the engine's MoveTo fails with no reason and no point is found.
		// If no NavMesh fits the agent, the engine uses the closest or main one,
		// so this only happens in a world with none.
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

	// A path search looks for both ends within the default extent, raised by the NavMesh's height compensation
	// (FPImplRecastNavMesh::InitPathfinding). ProjectPoint adds that compensation itself (ProjectPointToNavMesh).
	const ANavigationData& NavData = *OutQuery.NavData;
	const bool bIsOnNavMesh = NavData.ProjectPoint(Origin, OutStart, NavData.GetDefaultQueryExtent(), OutQuery.QueryFilter, &Controller);
	return bIsOnNavMesh ? FName() : EcoNavMeshFailure::OffNavMesh;
}

FAIMoveRequest UEcoNavMeshLocomotionComponent::MakeAIMoveRequest(FAIMoveRequest Goal, const float AcceptanceRadius, const AAIController& Controller) const
{
	// MoveToLocation and MoveToActor use the controller's default filter if they get none, but MoveTo does not.
	Goal.SetAcceptanceRadius(AcceptanceRadius)
		.SetNavigationFilter(Controller.GetDefaultNavigationFilterClass())
		.SetAllowPartialPath(false)
		.SetReachTestIncludesAgentRadius(bUseAgentRadius)
		.SetReachTestIncludesGoalRadius(false);
	return Goal;
}
