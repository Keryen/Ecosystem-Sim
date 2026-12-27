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
 * An effect that grants a tag until it is removed, as a Move Effect should.
 * It exists only in builds with tests, and class pickers do not show it.
 */
UCLASS(Hidden, NotBlueprintable)
class UEcoTestMoveEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UEcoTestMoveEffect();
};

/** The same effect, stacking on its target up to three times. */
UCLASS(Hidden, NotBlueprintable)
class UEcoTestStackingEffect : public UEcoTestMoveEffect
{
	GENERATED_BODY()

public:
	UEcoTestStackingEffect();
};

/** The same effect, but it ends by itself after a while, as a Move Effect should not. */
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
		// The first component of a session makes the engine look for gameplay cues. In a project that sets no path
		// for them, it then logs a warning, in whichever test runs first. So any number is expected, even none.
		Test.AddExpectedMessagePlain(TEXT("No GameplayCueNotifyPaths were specified"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
		UAbilitySystemComponent* const ASC = NewObject<UAbilitySystemComponent>(&Actor);
		ASC->RegisterComponent();
		return *ASC;
	}

	/** Spawns an actor whose only component is an Ability System Component, and returns that component. */
	inline UAbilitySystemComponent& SpawnWithAbilitySystem(FAutomationTestBase& Test, UWorld& World)
	{
		return AddAbilitySystem(Test, *World.SpawnActor<AActor>());
	}
}

#endif
