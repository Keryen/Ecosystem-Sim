// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "Templates/SubclassOf.h"

class UGameplayEffect;
struct FEcoActionContext;

/** What the actions that walk share about their Move Effect. */
namespace EcoMoveEffect
{
	/**
	 * Applies Effect as EcoAbilitySystem::ApplyEffect does. Warns, once per creature, when it is not Infinite:
	 * it is applied all the same, but does not last as long as the walk.
	 */
	FActiveGameplayEffectHandle Apply(const FEcoActionContext& Context, const TSubclassOf<UGameplayEffect>& Effect);
}
