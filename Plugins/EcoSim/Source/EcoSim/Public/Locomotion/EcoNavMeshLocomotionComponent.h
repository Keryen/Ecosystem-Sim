// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "AITypes.h"
#include "Components/ActorComponent.h"
#include "Containers/Set.h"
#include "Delegates/IDelegateInstance.h"
#include "GameplayTagContainer.h"
#include "Locomotion/EcoLocomotion.h"
#include "Locomotion/EcoMoveTracker.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "EcoNavMeshLocomotionComponent.generated.h"

class AAIController;
class UPathFollowingComponent;
struct FPathFollowingResult;

/** Reasons a move fails that only this locomotion reports. */
namespace EcoNavMeshFailure
{
	/** The creature is not a pawn possessed by an AI controller. */
	ECOSIM_API extern const FName NoController;

	/** The creature's pawn has no movement component, such as Character Movement, for its AI controller to drive. */
	ECOSIM_API extern const FName NoMovement;

	/** The world has no navigation system, so the engine cannot find paths in it. */
	ECOSIM_API extern const FName NoNavigation;
}

/**
 * Moves a ground creature on the NavMesh through its AI controller. Add it to the creature's pawn, which needs an AI
 * controller (Auto Possess AI set to Placed in World or Spawned) and a movement component such as Character Movement.
 * The pawn sets its own speed; the move's gait only states intent, which the animation reads from Get Current Gait.
 */
UCLASS(ClassGroup = (EcoSim), meta = (BlueprintSpawnableComponent))
class ECOSIM_API UEcoNavMeshLocomotionComponent : public UActorComponent, public IEcoLocomotion
{
	GENERATED_BODY()

public:
	UEcoNavMeshLocomotionComponent();

	virtual FEcoMoveId MoveTo(const FEcoMoveRequest& Request) override;
	virtual FEcoMoveStatus GetStatus(const FEcoMoveId Id) const override;
	virtual void Stop(const FEcoMoveId Id) override;

	/** The gait of the move in progress, for the animation to pick how the creature moves; empty when it is not moving or the move gave none. */
	UFUNCTION(BlueprintPure, Category = "EcoSim|Locomotion")
	FGameplayTag GetCurrentGait() const;

	/** How close counts as arrived when an action doesn't say: the gap in centimetres between the creature's body and its destination, measured flat. For a target actor, the gap is to its centre, and bumping into it also counts as arrived. */
	UPROPERTY(EditAnywhere, Category = "Locomotion", meta = (ClampMin = "0", Units = "cm"))
	float DefaultAcceptanceRadius = 50.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Reports the end of the AI controller's move to the tracker, if it is the current move's. */
	void OnRequestFinished(FAIRequestID RequestId, const FPathFollowingResult& Result);

	/** Fails the current move when the actor it follows leaves play. */
	UFUNCTION()
	void OnTargetEndPlay(AActor* Actor, EEndPlayReason::Type Reason);

	/** Listens to this path-following component's results, and stops listening to the previous one. */
	void BindPathFollowing(UPathFollowingComponent* PathFollowing);

	/** Stops listening to the path-following component. */
	void UnbindPathFollowing();

	/** Stops listening to the followed actor leaving play. */
	void UnbindTarget();

	/** Stops the AI controller's move this locomotion started, if it is still the current one, and forgets it. */
	void StopControllerMove();

	/** Logs why the creature cannot move, the first time each reason comes up. */
	void WarnOnce(const FName Reason, const TCHAR* Problem);

	/** The id rules every locomotion shares. */
	FEcoMoveTracker Tracker;

	/** The move the AI controller is running for this locomotion. */
	FEcoMoveId CurrentMove;

	/** The engine's id for the move in progress; invalid when there is none. */
	FAIRequestID CurrentRequestId;

	/** The controller running the move in progress. */
	TWeakObjectPtr<AAIController> MovingController;

	/** The path-following component whose results this locomotion listens to. */
	TWeakObjectPtr<UPathFollowingComponent> BoundPathFollowing;

	/** The listener on BoundPathFollowing's results. */
	FDelegateHandle RequestFinishedHandle;

	/** The actor the move in progress follows, listened to for leaving play. */
	TWeakObjectPtr<AActor> BoundTarget;

	/** The gait the latest move asked for. */
	FGameplayTag CurrentGait;

	/** Reasons already warned about, so a creature set up wrong warns once instead of at every move. */
	TSet<FName> WarnedRefusals;
};
