// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoAction.h"
#include "GameplayTagContainer.h"
#include "Locomotion/EcoGaitTags.h"
#include "Locomotion/EcoMoveTypes.h"
#include "Targets/EcoTargetList.h"
#include "EcoAction_MoveToTarget.generated.h"

/** What one creature's Move To Target remembers while it runs. */
USTRUCT()
struct ECOSIM_API FEcoMoveToTargetInstanceData
{
	GENERATED_BODY()

	/** The target Move goes to; default before the first order. */
	FEcoTargetHandle Target;

	/** The latest move it ordered; default before the first. */
	FEcoMoveId Move;
};

/**
 * Walks to its target and succeeds when it arrives, at the locomotion's own arrival distance. Goes to where the target
 * is stored, not to its actor. Fails at once when the move fails, with the move's reason.
 */
USTRUCT(meta = (DisplayName = "Move To Target"))
struct ECOSIM_API FEcoAction_MoveToTarget : public FEcoAction
{
	GENERATED_BODY()

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual bool NeedsTarget() const override;
	virtual float GetExtraCost(const FEcoActionCostContext& Context) const override;
	virtual FEcoActionResult Start(FEcoActionContext& Context) const override;
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;
	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const override;

	/**
	 * How much each centimetre between the creature and its target adds to Cost, so the planner prefers plans whose
	 * targets are nearer. 0 or more; 0 ignores distance. It changes neither which target is chosen,
	 * always the nearest of the action's Target Kinds, nor which goal the creature pursues.
	 */
	UPROPERTY(EditAnywhere, Category = "Move To Target", meta = (ClampMin = "0"))
	float CostPerDistance = 0.001f;

	/** How the creature moves; its animation reads it. */
	UPROPERTY(EditAnywhere, Category = "Move To Target", meta = (Categories = "Gait"))
	FGameplayTag Gait = TAG_Gait_Walk;
};
