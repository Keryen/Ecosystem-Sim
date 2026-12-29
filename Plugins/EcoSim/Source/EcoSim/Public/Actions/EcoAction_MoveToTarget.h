// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "EcoAction.h"
#include "EcoPriorityCurve.h"
#include "Locomotion/EcoMoveTypes.h"
#include "Math/Vector.h"
#include "Templates/SubclassOf.h"
#include "EcoAction_MoveToTarget.generated.h"

class UGameplayEffect;

/** What Move To Target keeps for one agent while it runs. */
USTRUCT()
struct ECOSIM_API FEcoMoveToTargetInstanceData
{
	GENERATED_BODY()

	/** The latest move it ordered; default before the first. */
	FEcoMoveId MoveId;

	/** The Move Effect applied to the agent. Names no effect while the agent stands still. */
	FActiveGameplayEffectHandle MoveEffectHandle;

	/** Where the latest move goes. Not used before the first one. */
	FVector Destination = FVector::ZeroVector;
};

/**
 * Walks to its target and succeeds when it arrives, at the locomotion's default arrival distance.
 * It goes to the target's stored location, not to its actor, and turns to the new place if that changes on the way.
 * It fails at once if the move fails, with the move's reason.
 * If something else stopped the move, the action is interrupted instead, which is not a failure.
 * It finds its target through the subsystem, so without one it fails with TargetGone.
 */
USTRUCT(meta = (DisplayName = "Move To Target"))
struct ECOSIM_API FEcoAction_MoveToTarget : public FEcoAction
{
	GENERATED_BODY()

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual bool NeedsTarget() const override;
	virtual bool GoesToTarget() const override;
	virtual float GetExtraCost(const FEcoActionCostContext& Context) const override;
	virtual float GetTargetPriority(const FEcoTargetPriorityContext& Context) const override;
	virtual bool AcceptsNewTarget() const override;
	virtual FEcoActionResult Start(FEcoActionContext& Context) const override;
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;
	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const override;

	/**
	 * How much each centimetre between the agent and its target adds to Cost,
	 * so that the planner prefers plans with nearer targets. 0 or more; 0 ignores the distance.
	 * It never affects which target is chosen: Priority By Distance does that.
	 * It affects which goal is pursued only if goals tie (see Near Tie Margin).
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Move To Target", meta = (ClampMin = "0"))
	float CostPerDistance = 0.001f;

	/**
	 * How good a target is at each straight-line distance. The agent goes for the best one it can reach.
	 * Input Range is the distance in centimetres, and Output Range the priority at each end of it.
	 * Only the ratio between two priorities matters: at twice the priority, a target is twice as good.
	 * Equal priorities go to the nearest target, so outside Input Range the distance only breaks ties.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Move To Target")
	FEcoPriorityCurve PriorityByDistance = { .CurveType = EAlphaBlendOption::ExpOut, .InputRange = FFloatInterval(100.f, 2000.f), .OutputRange = FFloatInterval(1.f, 0.05f) };

	/**
	 * A Gameplay Effect that the agent has from the start of a walk until it ends,
	 * also while something that locked its movement pauses it. Leave it empty for none.
	 * Its granted tags tell other systems that the agent is walking and how.
	 * Set its Duration Policy to Infinite, so that it lasts as long as the walk;
	 * the log warns otherwise. If other systems apply the same effect, give it no stack limit:
	 * at the limit, this walk adds no stack but still removes one when it ends.
	 * The agent needs an Ability System Component when it begins play; without one, the log warns.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Move To Target")
	TSubclassOf<UGameplayEffect> MoveEffect;
};
