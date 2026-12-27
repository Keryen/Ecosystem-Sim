// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "AITypes.h"
#include "Components/ActorComponent.h"
#include "Containers/Set.h"
#include "Delegates/IDelegateInstance.h"
#include "Locomotion/EcoLocomotion.h"
#include "Locomotion/EcoMoveTracker.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "EcoNavMeshLocomotionComponent.generated.h"

class AAIController;
class AController;
class APawn;
class UPathFollowingComponent;
struct FNavLocation;
struct FPathFindingQuery;
struct FPathFollowingResult;

/** Reasons for a failed move that only this locomotion gives. */
namespace EcoNavMeshFailure
{
	/** The agent is not a pawn possessed by an AI controller, or lost its controller during the move. */
	ECOSIM_API extern const FName NoController;

	/** The agent's pawn has no movement component its AI controller can drive. */
	ECOSIM_API extern const FName NoMovement;

	/** The world has no navigation system, so no path can be found. */
	ECOSIM_API extern const FName NoNavigation;

	/**
	 * The world has no NavMesh: none was placed, or the streamed level that holds it has not loaded yet.
	 * If there is one for another agent size, the engine uses that one instead.
	 */
	ECOSIM_API extern const FName NoNavMesh;

	/**
	 * The agent stands off its NavMesh, so no path can start there: too far above,
	 * below or beside it, or on ground that its controller's filter forbids.
	 */
	ECOSIM_API extern const FName OffNavMesh;

	/**
	 * Something locked the agent's path following, so it takes no new move until it is unlocked.
	 * A move already under way only pauses, unless the agent leaves its path meanwhile, which interrupts it.
	 */
	ECOSIM_API extern const FName MovementLocked;

	/**
	 * The point to reach is off the agent's NavMesh, so no path can end there.
	 * It is beyond the NavMesh's Default Query Extent, by default 50 cm beside it
	 * or 250 cm above or below it, or on ground that the controller's filter forbids.
	 * Put the target's pivot on walkable ground.
	 */
	ECOSIM_API extern const FName TargetOffNavMesh;
}

/**
 * Moves a ground agent on the NavMesh through its AI controller. Add it to the agent's pawn.
 * The pawn needs an AI controller (set Auto Possess AI to Placed in World or Spawned)
 * and a movement component that the controller can drive. The pawn sets its own speed.
 */
UCLASS(ClassGroup = (EcoSim), AutoExpandCategories = ("EcoSim|Locomotion"), meta = (BlueprintSpawnableComponent))
class ECOSIM_API UEcoNavMeshLocomotionComponent : public UActorComponent, public IEcoLocomotion
{
	GENERATED_BODY()

public:
	UEcoNavMeshLocomotionComponent();

	virtual FEcoMoveId MoveTo(const FEcoMoveRequest& Request) override;
	virtual FEcoMoveStatus GetStatus(const FEcoMoveId Id) const override;
	virtual FEcoMoveId GetLatestMove() const override;
	virtual void Stop(const FEcoMoveId Id) override;
	virtual FEcoReachablePoint FindRandomReachablePoint(const float Radius) override;

	/**
	 * Tests a path with the query that the controller's moves use, to the place on the NavMesh where a move would end.
	 * With the NavMesh's default filter, it only tests that both ends are connected through NavMesh clusters,
	 * which is cheaper. With another filter, it searches a full path. This search and a move's have different limits,
	 * so on a very large NavMesh either can answer NoPath where the other finds a way.
	 * It still answers while path following is locked, although new moves are refused.
	 */
	virtual FEcoReachTest CanReach(const FVector& Location) override;

	/**
	 * Makes the check that a new move makes before it starts:
	 * whether the location, taken to the NavMesh, is within reach.
	 * A walk can end slightly short of that if its path has a corner, or the border of a nav area,
	 * just before the location. An agent that has just arrived may then not count as being there.
	 */
	virtual bool IsAt(const FVector& Location) const override;

	/** Returns the status of a move that ended with this result of the engine's path following. */
	static FEcoMoveStatus ToMoveStatus(const FPathFollowingResult& Result);

	/**
	 * How close to its destination the agent must get to arrive, in centimetres, 0 or more,
	 * if the action does not say. Measured from the edge of its body, or from its centre with Use Agent Radius off.
	 * A target Character is reached at its feet, another pawn at its pivot lowered by its Base Eye Height, and any
	 * other actor at its pivot. That point must be within about the moving agent's half-height above or below its feet.
	 * Bumping into a target also counts as arriving, unless the target has moved to where no path reaches it.
	 * For an actor whose pivot is off walkable ground, move to a chosen point on the ground.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Locomotion", meta = (ClampMin = "0", Units = "Centimeters"))
	float DefaultAcceptanceRadius = 50.f;

	/**
	 * Whether arriving counts the agent's size. If on, the acceptance radius is measured from the edge of its
	 * body (its capsule's radius). If off, it is measured from its centre, so the agent gets closer by its radius.
	 * This only affects arriving. How far paths keep from walls is the NavMesh's agent radius,
	 * in Project Settings > Navigation System > Supported Agents.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Locomotion")
	bool bUseAgentRadius = true;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Passes the result of the AI controller's move to the tracker, if it is the current move's. */
	void OnRequestFinished(FAIRequestID RequestId, const FPathFollowingResult& Result);

	/** Fails the current move when the actor it follows leaves play. */
	UFUNCTION()
	void OnTargetEndPlay(AActor* Actor, EEndPlayReason::Type Reason);

	/** Fails the current move when the agent's pawn loses its AI controller. */
	UFUNCTION()
	void OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	/** Listens to the results of this path-following component, and stops listening to the previous one. */
	void BindPathFollowing(UPathFollowingComponent* PathFollowingComponent);

	/** Stops listening to the path-following component. */
	void UnbindPathFollowing();

	/** Stops listening to the followed actor leaving play and to the pawn changing controller. */
	void UnbindMoveEvents();

	/** Stops the AI controller's move that this locomotion started, if it is still the current one, and forgets it. */
	void StopControllerMove();

	/**
	 * Returns why the agent cannot move or find points, or None if it is set up right.
	 * The log warns once per reason. Pawn is the owner as a pawn, and Controller its AI controller.
	 */
	FName CheckSetup(const APawn* Pawn, const AAIController* Controller);

	/**
	 * Builds the engine's query for a path to Goal, as the controller's moves do,
	 * and finds the agent's place on the NavMesh, OutStart.
	 * Returns why no path can start there now, or None if one can.
	 * OutQuery can only be used if it returns None. Call it only if CheckSetup returned None.
	 */
	FName BuildPathQuery(const FVector& Goal, const APawn& Pawn, const AAIController& Controller, FPathFindingQuery& OutQuery, FNavLocation& OutStart) const;

	/**
	 * Returns the AI move request for a move to Goal: arrival within AcceptanceRadius,
	 * the controller's default filter and no partial paths.
	 */
	FAIMoveRequest MakeAIMoveRequest(FAIMoveRequest Goal, const float AcceptanceRadius, const AAIController& Controller) const;

	/** Keeps the ids and status of the moves. */
	FEcoMoveTracker Tracker;

	/** The move the AI controller is running for this locomotion. */
	FEcoMoveId CurrentMoveId;

	/** The engine's id for the current move; invalid if there is none. */
	FAIRequestID CurrentRequestId;

	/** The controller that runs the current move. */
	TWeakObjectPtr<AAIController> MovingController;

	/** The path-following component whose results this locomotion listens to. */
	TWeakObjectPtr<UPathFollowingComponent> BoundPathFollowingComponent;

	/** Handle of the binding to the results of BoundPathFollowingComponent. */
	FDelegateHandle RequestFinishedHandle;

	/** The actor the current move follows, listened to in case it leaves play. */
	TWeakObjectPtr<AActor> BoundTarget;

	/** The pawn, listened to during a move in case it changes controller. */
	TWeakObjectPtr<APawn> BoundPawn;

	/** The problems already logged, so that each is logged once and not at every move. */
	TSet<FName> WarnedProblems;

	/** True once the pawn was found to have a movement component. It is assumed to keep it. */
	bool bHasMovement = false;
};
