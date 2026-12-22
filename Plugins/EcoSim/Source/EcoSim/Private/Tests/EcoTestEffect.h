// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#if WITH_TESTS

#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"
#include "Misc/AutomationTest.h"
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

/** The same, ending by itself after a while, as a Move Effect should not. */
UCLASS(Hidden, NotBlueprintable)
class UEcoTestTimedEffect : public UEcoTestMoveEffect
{
	GENERATED_BODY()

public:
	UEcoTestTimedEffect();
};

namespace EcoSimTests
{
	/** Gives Actor an Ability System Component. */
	inline UAbilitySystemComponent& AddAbilitySystem(FAutomationTestBase& Test, AActor& Actor)
	{
		// The first component of the session makes the engine look for gameplay cues, and warn in a project that sets
		// no path for them, whichever test comes first; so any number is expected, none included.
		Test.AddExpectedMessagePlain(TEXT("No GameplayCueNotifyPaths were specified"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
		UAbilitySystemComponent* const Abilities = NewObject<UAbilitySystemComponent>(&Actor);
		Abilities->RegisterComponent();
		return *Abilities;
	}

	/** The Ability System Component of a new actor, which it is the only component of. */
	inline UAbilitySystemComponent& SpawnWithAbilitySystem(FAutomationTestBase& Test, UWorld& World)
	{
		return AddAbilitySystem(Test, *World.SpawnActor<AActor>());
	}
}

#endif
