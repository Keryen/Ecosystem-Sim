// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "AI/Navigation/NavigationTypes.h"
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
struct FPathFollowingResult;

/** Reasons a move fails that only this locomotion reports. */
namespace EcoNavMeshFailure
{
	/** The creature is not a pawn possessed by an AI controller, or lost its controller during the move. */
	ECOSIM_API extern const FName NoController;

	/** The creature's pawn has no movement component its AI controller can drive. */
	ECOSIM_API extern const FName NoMovement;

	/** The world has no navigation system, so the engine cannot find paths in it. */
	ECOSIM_API extern const FName NoNavigation;

	/**
	 * The world has no NavMesh: none was placed, or the streamed level that holds it has not loaded yet.
	 * With one built for another agent size, the engine uses that one instead.
	 */
	ECOSIM_API extern const FName NoNavMesh;

	/**
	 * The creature stands where its NavMesh does not reach (too far above, below or beside it,
	 * or on ground its controller's filter forbids), so no path can start from there.
	 */
	ECOSIM_API extern const FName OffNavMesh;

	/**
	 * The point to reach lies where the creature's NavMesh does not reach (beyond the NavMesh's Default Query Extent,
	 * by default 50 cm beside it or 250 cm above or below it, or on ground its controller's filter forbids),
	 * so no path can end there. Put the target's pivot on walkable ground.
	 */
	ECOSIM_API extern const FName TargetOffNavMesh;
}

/**
 * Moves a ground creature on the NavMesh through its AI controller. Add it to the creature's pawn, which needs an AI
 * controller (Auto Possess AI set to Placed in World or Spawned) and a movement component the controller can drive.
 * The pawn sets its own speed.
 */
UCLASS(ClassGroup = (EcoSim), meta = (BlueprintSpawnableComponent))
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
	 * The pawn's own nav agent location: a Character's feet,
	 * another pawn's pivot lowered by its Base Eye Height; unset on an actor that is not a pawn.
	 */
	virtual TOptional<FVector> GetLocation() const override;

	/**
	 * Tests a path on the NavMesh and with the filter the controller's moves use.
	 * With the NavMesh's default filter it tests only that both ends are connected through NavMesh clusters,
	 * which is cheaper but skips the node budget a move's search has, so a move may still fail NoPath;
	 * with a filter of the controller's own, it searches a full path.
	 */
	virtual FEcoReachTest CanReach(const FVector& Location) override;
	virtual bool IsAt(const FVector& Location) const override;

	/**
	 * How this locomotion reads the result the engine's path following ends a move with:
	 * Arrived, or Failed with the reason the debugger shows.
	 */
	static FEcoMoveStatus ToMoveStatus(const FPathFollowingResult& Result);

	/**
	 * How close counts as arrived when an action doesn't say: the gap in centimetres between the creature's body
	 * (its centre, with Use Agent Radius off) and its destination. A target Character is reached at its feet,
	 * another pawn at its pivot lowered by its Base Eye Height, and any other actor at its pivot;
	 * that point must be within about the moving creature's half-height above or below its feet.
	 * Bumping into a target also counts as arrived, unless the target has moved where no path reaches it.
	 * For an actor whose pivot is off walkable ground, move to a chosen point on the ground.
	 */
	UPROPERTY(EditAnywhere, Category = "Locomotion", meta = (ClampMin = "0", Units = "cm"))
	float DefaultAcceptanceRadius = 50.f;

	/**
	 * Whether arrival counts the creature's size: on, the acceptance radius is measured from the edge of its body
	 * (its capsule's radius); off, from its centre, so it walks closer by its radius. Only arrival: how far paths
	 * keep from walls is the NavMesh's agent radius, in Project Settings > Navigation System > Supported Agents.
	 */
	UPROPERTY(EditAnywhere, Category = "Locomotion")
	bool bUseAgentRadius = true;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Reports the end of the AI controller's move to the tracker, if it is the current move's. */
	void OnRequestFinished(FAIRequestID RequestId, const FPathFollowingResult& Result);

	/** Fails the current move when the actor it follows leaves play. */
	UFUNCTION()
	void OnTargetEndPlay(AActor* Actor, EEndPlayReason::Type Reason);

	/** Fails the current move when the creature's pawn loses its AI controller. */
	UFUNCTION()
	void OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	/** Listens to this path-following component's results, and stops listening to the previous one. */
	void BindPathFollowing(UPathFollowingComponent* PathFollowingComponent);

	/** Stops listening to the path-following component. */
	void UnbindPathFollowing();

	/** Stops listening to the followed actor leaving play and to the pawn changing controller. */
	void UnbindMoveEvents();

	/** Stops the AI controller's move this locomotion started, if it is still the current one, and forgets it. */
	void StopControllerMove();

	/**
	 * Why the creature cannot move or find points, warned once per reason;
	 * None when it is set up right. Pawn is the owner as a pawn, Controller its AI controller.
	 */
	FName CheckSetup(const APawn* Pawn, const AAIController* Controller);

	/**
	 * The AI move request this locomotion sends for a move to Goal:
	 * arrival within AcceptanceRadius, the controller's default filter, no partial paths.
	 */
	FAIMoveRequest MakeAIMoveRequest(FAIMoveRequest Goal, const float AcceptanceRadius, const AAIController& Controller) const;

	/** Where a move that arrived was sent, and where the creature stopped. */
	struct FArrival
	{
		/** The location its request gave; unset for a move to an actor. */
		TOptional<FVector> Destination;

		/** Where the creature stood when the move arrived. */
		FVector StoppedAt = FVector::ZeroVector;
	};

	/** How far from where it stopped a creature still counts as standing there, in centimetres. */
	static constexpr double StoppedTolerance = 50.0;

	/** The id rules every locomotion shares. */
	FEcoMoveTracker Tracker;

	/** The move the AI controller is running for this locomotion. */
	FEcoMoveId CurrentMoveId;

	/** The engine's id for the move in progress; invalid when there is none. */
	FAIRequestID CurrentRequestId;

	/** The engine request of the latest move the controller took, for the already-at-goal check when it ends. */
	FAIMoveRequest CurrentMoveRequest;

	/** The location the move in progress was given, before the engine takes it to the NavMesh; unset for an actor. */
	TOptional<FVector> CurrentDestination;

	/** The latest move that arrived; unset before the first. */
	TOptional<FArrival> LastArrival;

	/**
	 * The path of the move in progress, which the engine refills on each repath,
	 * to tell when it ends whether it was partial.
	 */
	FNavPathSharedPtr CurrentMovePath;

	/** The controller running the move in progress. */
	TWeakObjectPtr<AAIController> MovingController;

	/** The path-following component whose results this locomotion listens to. */
	TWeakObjectPtr<UPathFollowingComponent> BoundPathFollowingComponent;

	/** The listener on BoundPathFollowingComponent's results. */
	FDelegateHandle RequestFinishedHandle;

	/** The actor the move in progress follows, listened to for leaving play. */
	TWeakObjectPtr<AActor> BoundTarget;

	/** The pawn listened to for changing controller while a move is in progress. */
	TWeakObjectPtr<APawn> BoundPawn;

	/** Problems already warned about, so a creature set up wrong warns once instead of at every move. */
	TSet<FName> WarnedProblems;

	/** True once the pawn was found to have a movement component, which it is assumed to keep. */
	bool bHasMovement = false;
};
