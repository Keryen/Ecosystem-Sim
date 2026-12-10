// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "AITypes.h"
#include "Components/ActorComponent.h"
#include "Containers/Map.h"
#include "Containers/Set.h"
#include "GameplayTagContainer.h"
#include "Locomotion/EcoLocomotion.h"
#include "Locomotion/EcoMoveTracker.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "EcoNavMeshLocomotionComponent.generated.h"

class AAIController;

/** Reasons a move fails that only this locomotion reports. */
namespace EcoNavMeshFailure
{
	/** The creature is not a pawn possessed by an AI controller. */
	ECOSIM_API extern const FName NoController;

	/** The creature's pawn has no Character Movement component. */
	ECOSIM_API extern const FName NoMovement;

	/** The world has no navigation system, so the engine cannot find paths in it. */
	ECOSIM_API extern const FName NoNavigation;
}

/**
 * Moves a ground creature on the NavMesh through its AI controller and Character Movement. Add it to the creature's pawn,
 * which needs an AI controller (Auto Possess AI set to Placed in World or Spawned) and a Character Movement component.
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

	/** How close counts as arrived when an action doesn't say: the gap in centimetres between the creature's body and its destination, measured flat. For a target actor, the destination is its centre: its size is not subtracted. */
	UPROPERTY(EditAnywhere, Category = "Locomotion", meta = (ClampMin = "0", Units = "cm"))
	float DefaultAcceptanceRadius = 50.f;

	/** How fast the creature moves at each gait, in centimetres per second. An action asking for a gait missing here moves at the default gait's speed. */
	UPROPERTY(EditAnywhere, Category = "Locomotion", meta = (Categories = "Gait"))
	TMap<FGameplayTag, float> GaitSpeeds;

	/** The gait used when an action asks for none, or for one missing from Gait Speeds. */
	UPROPERTY(EditAnywhere, Category = "Locomotion", meta = (Categories = "Gait"))
	FGameplayTag DefaultGait;

private:
	/** Stops the AI controller's move this locomotion started, if it is still the current one, and forgets it. */
	void StopControllerMove();

	/** The speed for Gait, falling back to the default gait's; unset if neither is in Gait Speeds. Warns once per missing gait. */
	TOptional<float> FindSpeed(const FGameplayTag Gait);

	/** The id rules every locomotion shares. */
	FEcoMoveTracker Tracker;

	/** The engine's id for the move in progress; invalid when there is none. */
	FAIRequestID CurrentRequestId;

	/** The controller running the move in progress. */
	TWeakObjectPtr<AAIController> MovingController;

	/** Gaits already warned about as missing from Gait Speeds, so each warns once. */
	TSet<FGameplayTag> WarnedGaits;
};
