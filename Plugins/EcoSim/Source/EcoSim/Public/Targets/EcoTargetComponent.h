// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Targets/EcoTargetList.h"
#include "EcoTargetComponent.generated.h"

/**
 * Makes an actor something agents can go to and use. The target lives in the world's
 * EcoSim subsystem from the moment the actor begins play until it ends play; the component only holds its handle.
 * The target stays where the actor was when it began play: after moving the actor, call Update Location. Does not tick.
 */
UCLASS(ClassGroup = "EcoSim", AutoExpandCategories = ("EcoSim|Target"), meta = (BlueprintSpawnableComponent))
class ECOSIM_API UEcoTargetComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEcoTargetComponent();

	/**
	 * This target's handle in the world's EcoSim subsystem; unset before BeginPlay, after EndPlay, and with no Kind.
	 */
	const FEcoTargetHandle& GetTargetHandle() const;

	/**
	 * Moves the target to where the actor is now. Agents go to where the actor was when this component began play,
	 * before the actor's own Event BeginPlay, so call this after any later move. Does nothing if the actor is not a
	 * target: no Kind, before it begins play or after it ends play.
	 */
	UFUNCTION(BlueprintCallable, Category = "EcoSim|Target")
	void UpdateLocation();

	/**
	 * What kind of target this is. Agents go to targets of the kind their actions name.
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
	/** Set while the target is in the subsystem. */
	FEcoTargetHandle TargetHandle;
};
