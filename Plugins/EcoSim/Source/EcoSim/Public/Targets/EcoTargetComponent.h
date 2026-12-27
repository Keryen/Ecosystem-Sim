// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Targets/EcoTargetList.h"
#include "EcoTargetComponent.generated.h"

/**
 * Makes its actor a target, something agents can go to and use. The target lives in the world's EcoSim subsystem
 * while the actor plays, and this component only holds its handle. Does not tick.
 * The target stays where the actor was when it began play. After moving the actor, call Update Location.
 */
UCLASS(ClassGroup = "EcoSim", AutoExpandCategories = ("EcoSim|Target"), meta = (BlueprintSpawnableComponent))
class ECOSIM_API UEcoTargetComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEcoTargetComponent();

	/** Returns the target's handle in the EcoSim subsystem; unset before BeginPlay, after EndPlay and with no Kind. */
	const FEcoTargetHandle& GetTargetHandle() const;

	/**
	 * Moves the target to where the actor is now. Agents go to where the actor was when this component began play,
	 * before the actor's own Event BeginPlay, so call this after any later move.
	 * Does nothing if the actor is not a target: it has no Kind, has not begun play or has ended play.
	 */
	UFUNCTION(BlueprintCallable, Category = "EcoSim|Target")
	void UpdateLocation();

	/**
	 * The kind of target this is. Agents go to targets of the kinds that their actions name.
	 * Add your own kinds under Target in the project's gameplay tags.
	 * Without a kind, the actor is not a target. Read once, when the actor begins play.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Target", meta = (Categories = "Target"))
	FGameplayTag Kind;

protected:
	/** Adds the target to the world's EcoSim subsystem, where the actor is now. */
	virtual void BeginPlay() override;

	/** Removes the target from the world's EcoSim subsystem. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** The target's handle while it is in the subsystem. */
	FEcoTargetHandle TargetHandle;
};
