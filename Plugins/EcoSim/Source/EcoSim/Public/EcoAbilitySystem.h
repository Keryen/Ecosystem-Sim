// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "Templates/SubclassOf.h"

class UAbilitySystemComponent;
class UGameplayEffect;
struct FEcoActionContext;

/** How an action uses its agent's Gameplay Ability System, to apply effects, trigger abilities or read tags. */
namespace EcoAbilitySystem
{
	/**
	 * Returns the Ability System Component of the agent's actor, found when the agent was added.
	 * Null if it had none then, or if it is gone. Use it at once and never keep it.
	 */
	ECOSIM_API UAbilitySystemComponent* Find(const FEcoActionContext& Context);

	/**
	 * Applies Effect to the agent and returns its handle.
	 * Keep the handle in the action's instance data, and pass it to RemoveEffect in End at the latest.
	 * The handle names no effect if Effect is None or Instant (which ends at once),
	 * if the agent's Ability System Component refuses it, or if the agent has no such component.
	 * The log warns about the last case, once per agent that has an actor.
	 */
	ECOSIM_API FActiveGameplayEffectHandle ApplyEffect(const FEcoActionContext& Context, const TSubclassOf<UGameplayEffect>& Effect);

	/**
	 * Removes one stack of the effect that ApplyEffect applied to this agent, and resets Handle.
	 * Removes nothing if Handle names no effect, or one that has already ended.
	 */
	ECOSIM_API void RemoveEffect(const FEcoActionContext& Context, FActiveGameplayEffectHandle& Handle);
}
