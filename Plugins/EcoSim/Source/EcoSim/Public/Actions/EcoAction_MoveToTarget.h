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

/** What one agent's Move To Target remembers while it runs. */
USTRUCT()
struct ECOSIM_API FEcoMoveToTargetInstanceData
{
	GENERATED_BODY()

	/** The latest move it ordered; default before the first. */
	FEcoMoveId MoveId;

	/** The Move Effect applied to the agent; names no effect while it stands still. */
	FActiveGameplayEffectHandle MoveEffectHandle;

	/** Where the latest move goes; unused before the first order. */
	FVector Destination = FVector::ZeroVector;
};

/**
 * Walks to its target and succeeds when it arrives, at the locomotion's own arrival distance. Goes to where the target
 * is stored, not to its actor, and turns to the new place when that changes on the way. Fails at once when the move
 * fails, with the move's reason. Finds its target through the subsystem, so without one it fails with TargetGone.
 */
USTRUCT(meta = (DisplayName = "Move To Target"))
struct ECOSIM_API FEcoAction_MoveToTarget : public FEcoAction
{
	GENERATED_BODY()

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual bool NeedsTarget() const override;
	virtual bool GoesToTarget() const override;
	virtual FGameplayTag GetArrivalFact() const override;
	virtual float GetExtraCost(const FEcoActionCostContext& Context) const override;
	virtual float GetTargetPriority(const FEcoTargetPriorityContext& Context) const override;
	virtual bool AcceptsNewTarget() const override;
	virtual FEcoActionResult Start(FEcoActionContext& Context) const override;
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;
	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const override;

	/**
	 * How much each centimetre between the agent and its target adds to Cost, so the planner prefers plans whose
	 * targets are nearer. 0 or more; 0 ignores distance.
	 * It changes neither which goal is pursued nor which target is chosen: Priority By Distance chooses the target.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Move To Target", meta = (ClampMin = "0"))
	float CostPerDistance = 0.001f;

	/**
	 * How good a target is by its straight-line distance; the agent goes for the best one it can reach.
	 * Input Range is the distance in centimetres, and Output Range the priority at each end of it.
	 * Only the ratio between two priorities matters: at twice the priority, a target is twice as good.
	 * Equal priorities go to the nearest target, so outside Input Range distance only breaks ties.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Move To Target")
	FEcoPriorityCurve PriorityByDistance = { .CurveType = EAlphaBlendOption::ExpOut, .InputRange = FFloatInterval(100.f, 2000.f), .OutputRange = FFloatInterval(1.f, 0.05f) };

	/**
	 * A fact, under Fact, that is true while the agent stands at the target chosen for this action's Target Kinds,
	 * and false while it does not or while none is chosen. Give it as a precondition to the actions done at the target.
	 * This action makes it true, so it needs no entry in Effects True. It is set again at each goal re-score, whatever
	 * other effects or the starting facts say. Each different set of Target Kinds needs a fact of its own.
	 * Put the facts of different places in one of the agent's Exclusive Fact Groups: without it, a plan that walks
	 * on to a second place counts the agent as still at the first, and can use the wrong one.
	 * If empty, the agent does not know when it is already there.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Move To Target", meta = (Categories = "Fact"))
	FGameplayTag ArrivalFact;

	/**
	 * A Gameplay Effect the agent has from the start of a walk until the walk ends, also while something
	 * that locked the agent's movement pauses it; none if empty.
	 * Its granted tags tell other systems, such as the animation, that the agent is walking and how. Set its
	 * Duration Policy to Infinite, so that it lasts as long as the walk; the log warns otherwise. If other systems
	 * apply the same effect, give it no stack limit: at the limit this walk adds no stack,
	 * but still removes one when it ends.
	 * The agent needs an Ability System Component when it begins play; without one the log warns.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Move To Target")
	TSubclassOf<UGameplayEffect> MoveEffect;
};
