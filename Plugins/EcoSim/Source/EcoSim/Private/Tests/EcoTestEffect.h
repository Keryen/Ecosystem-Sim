// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#if WITH_TESTS

#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"
#include "NativeGameplayTags.h"
#include "EcoTestEffect.generated.h"

/** The tag UEcoTestMoveEffect grants. */
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_EffectTest_Walking);

/**
 * An effect that grants a tag until it is removed, as a designer's Move Effect does.
 * Exists only in builds with tests, and is hidden from class pickers.
 */
UCLASS(Hidden, NotBlueprintable)
class UEcoTestMoveEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UEcoTestMoveEffect();
};

/** The same, stacking on its target up to three times. */
UCLASS(Hidden, NotBlueprintable)
class UEcoTestStackingEffect : public UEcoTestMoveEffect
{
	GENERATED_BODY()

public:
	UEcoTestStackingEffect();
};

namespace EcoSimTests
{
	/** The Ability System Component of a new actor, which it is the only component of. */
	inline UAbilitySystemComponent& SpawnWithAbilitySystem(UWorld& World)
	{
		UAbilitySystemComponent* const Abilities = NewObject<UAbilitySystemComponent>(World.SpawnActor<AActor>());
		Abilities->RegisterComponent();
		return *Abilities;
	}
}

#endif
