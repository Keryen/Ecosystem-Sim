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
	 * Applies Effect with EcoAbilitySystem::ApplyEffect. Warns once per agent if the effect is
	 * not Infinite, as it is still applied but does not last as long as the walk.
	 */
	FActiveGameplayEffectHandle Apply(const FEcoActionContext& Context, const TSubclassOf<UGameplayEffect>& Effect);
}
