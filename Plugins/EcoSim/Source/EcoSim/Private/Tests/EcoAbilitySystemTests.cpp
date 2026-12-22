// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "AbilitySystemComponent.h"
#include "ActiveGameplayEffectHandle.h"
#include "EcoAbilitySystem.h"
#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoFakeLocomotion.h"
#include "EcoSimTests.h"
#include "EcoTestEffect.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "StructUtils/InstancedStruct.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAbilitySystemTest_EffectLastsUntilRemoved, EcoSimTests::FTestBase, "EcoSim.Actions.AbilitySystem.EffectLastsUntilRemoved", EcoSimTests::TestFlags)

bool FEcoAbilitySystemTest_EffectLastsUntilRemoved::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UAbilitySystemComponent& Abilities = EcoSimTests::SpawnWithAbilitySystem(*this, *TestWorld.World);
	FEcoAgentState Rabbit;
	Rabbit.Abilities = &Abilities;
	FInstancedStruct Data;
	const FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0 };

	TestTrue(TEXT("An action finds its creature's Ability System Component"), EcoAbilitySystem::Find(Context) == &Abilities);
	FActiveGameplayEffectHandle Effect = EcoAbilitySystem::ApplyEffect(Context, UEcoTestMoveEffect::StaticClass());
	TestTrue(TEXT("Applying an effect returns its handle"), Effect.IsValid());
	TestTrue(TEXT("The creature has the tag the effect grants"), Abilities.HasMatchingGameplayTag(TAG_EffectTest_Walking));

	EcoAbilitySystem::RemoveEffect(Context, Effect);
	TestFalse(TEXT("Removing it takes the tag back"), Abilities.HasMatchingGameplayTag(TAG_EffectTest_Walking));
	TestFalse(TEXT("And resets the handle"), Effect.IsValid());
	EcoAbilitySystem::RemoveEffect(Context, Effect);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAbilitySystemTest_NothingToApplyOrToApplyItTo, EcoSimTests::FTestBase, "EcoSim.Actions.AbilitySystem.NothingToApplyOrToApplyItTo", EcoSimTests::TestFlags)

bool FEcoAbilitySystemTest_NothingToApplyOrToApplyItTo::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	AActor* const Plain = TestWorld.World->SpawnActor<AActor>();
	FEcoAgentState Rabbit;
	FInstancedStruct Data;

	// These three log nothing: an unexpected warning fails the test.
	const FEcoActionContext NoLegs{ Rabbit, Data, nullptr, 0.0 };
	TestNull(TEXT("A creature with no Ability System Component has none to find"), EcoAbilitySystem::Find(NoLegs));
	TestFalse(TEXT("One with no actor either gets no effect, and nothing is wrong"), EcoAbilitySystem::ApplyEffect(NoLegs, UEcoTestMoveEffect::StaticClass()).IsValid());
	const FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0, NewObject<UEcoFakeLocomotion>(Plain) };
	TestFalse(TEXT("With no effect set there is nothing to apply"), EcoAbilitySystem::ApplyEffect(Context, nullptr).IsValid());

	AddExpectedMessagePlain(TEXT("has no Ability System Component, so EcoTestMoveEffect is not applied"), ELogVerbosity::Warning);
	TestFalse(TEXT("An actor with no Ability System Component gets no effect, and the log says so"), EcoAbilitySystem::ApplyEffect(Context, UEcoTestMoveEffect::StaticClass()).IsValid());
	TestFalse(TEXT("The next time too, but the log says it once per creature"), EcoAbilitySystem::ApplyEffect(Context, UEcoTestMoveEffect::StaticClass()).IsValid());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAbilitySystemTest_RemovingAfterTheActorIsGone, EcoSimTests::FTestBase, "EcoSim.Actions.AbilitySystem.RemovingAfterTheActorIsGone", EcoSimTests::TestFlags)

bool FEcoAbilitySystemTest_RemovingAfterTheActorIsGone::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UAbilitySystemComponent& Abilities = EcoSimTests::SpawnWithAbilitySystem(*this, *TestWorld.World);
	FEcoAgentState Rabbit;
	Rabbit.Abilities = &Abilities;
	FInstancedStruct Data;
	const FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0 };
	FActiveGameplayEffectHandle Effect = EcoAbilitySystem::ApplyEffect(Context, UEcoTestMoveEffect::StaticClass());
	TestTrue(TEXT("The effect is applied"), Effect.IsValid());

	// As when a creature is destroyed while it walks, before its action ends.
	Abilities.GetOwner()->Destroy();
	EcoAbilitySystem::RemoveEffect(Context, Effect);
	TestFalse(TEXT("Removing its effect is safe and resets the handle"), Effect.IsValid());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoAbilitySystemTest_RemovesOnlyItsOwnStack, EcoSimTests::FTestBase, "EcoSim.Actions.AbilitySystem.RemovesOnlyItsOwnStack", EcoSimTests::TestFlags)

bool FEcoAbilitySystemTest_RemovesOnlyItsOwnStack::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UAbilitySystemComponent& Abilities = EcoSimTests::SpawnWithAbilitySystem(*this, *TestWorld.World);
	FEcoAgentState Rabbit;
	Rabbit.Abilities = &Abilities;
	FInstancedStruct Data;
	const FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0 };

	// Another system applies the same effect, which stacks.
	Abilities.BP_ApplyGameplayEffectToSelf(UEcoTestStackingEffect::StaticClass(), 1.f, FGameplayEffectContextHandle());
	FActiveGameplayEffectHandle Effect = EcoAbilitySystem::ApplyEffect(Context, UEcoTestStackingEffect::StaticClass());
	TestEqual(TEXT("Both stacks count"), Abilities.GetGameplayEffectCount(UEcoTestStackingEffect::StaticClass(), nullptr), 2);

	EcoAbilitySystem::RemoveEffect(Context, Effect);
	TestEqual(TEXT("The action takes back its own and leaves the other"), Abilities.GetGameplayEffectCount(UEcoTestStackingEffect::StaticClass(), nullptr), 1);
	return true;
}

#endif
