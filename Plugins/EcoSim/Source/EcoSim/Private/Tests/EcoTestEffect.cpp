// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoTestEffect.h"

#if WITH_TESTS

#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoTestEffect)

UE_DEFINE_GAMEPLAY_TAG(TAG_EffectTest_Walking, "Test.Effect.Walking");

UEcoTestMoveEffect::UEcoTestMoveEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	UTargetTagsGameplayEffectComponent* const Tags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("Tags"));
	GEComponents.Add(Tags);
	FInheritedTagContainer Granted;
	Granted.AddTag(TAG_EffectTest_Walking);
	Tags->SetAndApplyTargetTagChanges(Granted);
}

UEcoTestStackingEffect::UEcoTestStackingEffect()
{
	StackLimitCount = 3;

	// The engine deprecates setting this field directly, but does not export its setter.
PRAGMA_DISABLE_DEPRECATION_WARNINGS
	StackingType = EGameplayEffectStackingType::AggregateByTarget;
PRAGMA_ENABLE_DEPRECATION_WARNINGS
}

UEcoTestTimedEffect::UEcoTestTimedEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(10.f));
}

#endif
