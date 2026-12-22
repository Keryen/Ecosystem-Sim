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
	 * The Ability System Component of the creature's actor, the one its locomotion belongs to;
	 * null if the creature has no locomotion or its actor has no such component. Use it at once: never keep it.
	 */
	ECOSIM_API UAbilitySystemComponent* Find(const FEcoActionContext& Context);

	/**
	 * Applies Effect to the creature and returns its handle, for RemoveEffect; keep it in the action's instance data and
	 * remove it in End at the latest. Applies nothing, and returns a handle that names no effect, when Effect is None or
	 * the creature has no actor, and with a warning when its actor has no Ability System Component.
	 */
	ECOSIM_API FActiveGameplayEffectHandle ApplyEffect(const FEcoActionContext& Context, const TSubclassOf<UGameplayEffect>& Effect);

	/**
	 * Removes what ApplyEffect applied, one stack of it, and resets Handle.
	 * Does nothing if Handle names no effect, or one that already ended.
	 */
	ECOSIM_API void RemoveEffect(FActiveGameplayEffectHandle& Handle);
}
