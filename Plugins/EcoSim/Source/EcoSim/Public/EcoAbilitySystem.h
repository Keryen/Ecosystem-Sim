// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "Templates/SubclassOf.h"

class UAbilitySystemComponent;
class UGameplayEffect;
struct FEcoActionContext;

/** How an action reaches its creature's Gameplay Ability System, to apply effects, trigger abilities or read tags. */
namespace EcoAbilitySystem
{
	/**
	 * The Ability System Component of the creature's actor, found when the creature was added;
	 * null if it had none then or it is gone. Use it at once: never keep it.
	 */
	ECOSIM_API UAbilitySystemComponent* Find(const FEcoActionContext& Context);

	/**
	 * Applies Effect to the creature and returns its handle, for RemoveEffect; keep it in the action's
	 * instance data and remove it in End at the latest. The handle names no effect when Effect is None,
	 * when it is Instant (it is applied and over at once), when the creature's Ability System Component refuses it,
	 * and when the creature has no such component, which the log warns about once per creature that has an actor.
	 */
	ECOSIM_API FActiveGameplayEffectHandle ApplyEffect(const FEcoActionContext& Context, const TSubclassOf<UGameplayEffect>& Effect);

	/**
	 * Removes what ApplyEffect applied to this creature, one stack of it, and resets Handle.
	 * Removes nothing if Handle names no effect, or one that already ended.
	 */
	ECOSIM_API void RemoveEffect(const FEcoActionContext& Context, FActiveGameplayEffectHandle& Handle);
}
