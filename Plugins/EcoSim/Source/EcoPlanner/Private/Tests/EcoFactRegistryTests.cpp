// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoFactRegistry.h"
#include "EcoPlannerTests.h"
#include "GameplayTagsManager.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_KnowsWater, "Test.Fact.KnowsWater");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_AtWater, "Test.Fact.AtWater");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_AtBurrow, "Test.Fact.AtBurrow");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_AtFood, "Test.Fact.AtFood");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_Standing, "Test.Fact.Standing");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_Lying, "Test.Fact.Lying");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_AssignsSequentialIds, EcoPlannerTests::FTestBase, "EcoSim.Planner.Registry.AssignsSequentialIds", EcoPlannerTests::TestFlags)

bool FEcoFactRegistryTest_AssignsSequentialIds::RunTest(const FString& Parameters)
{
	FEcoFactRegistry Registry;

	TestEqual(TEXT("First registered fact gets id 0"), Registry.Register(TAG_Test_KnowsWater.GetTag()), 0);
	TestEqual(TEXT("Second registered fact gets id 1"), Registry.Register(TAG_Test_AtWater.GetTag()), 1);
	TestEqual(TEXT("Num counts both facts"), Registry.Num(), 2);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_RegisterIsIdempotent, EcoPlannerTests::FTestBase, "EcoSim.Planner.Registry.RegisterIsIdempotent", EcoPlannerTests::TestFlags)

bool FEcoFactRegistryTest_RegisterIsIdempotent::RunTest(const FString& Parameters)
{
	FEcoFactRegistry Registry;

	const FEcoFactId First = Registry.Register(TAG_Test_KnowsWater.GetTag());
	const FEcoFactId Second = Registry.Register(TAG_Test_KnowsWater.GetTag());

	TestEqual(TEXT("Registering the same tag twice returns the same id"), Second, First);
	TestEqual(TEXT("Num does not grow on a repeated registration"), Registry.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_FindUnknownReturnsNone, EcoPlannerTests::FTestBase, "EcoSim.Planner.Registry.FindUnknownReturnsNone", EcoPlannerTests::TestFlags)

bool FEcoFactRegistryTest_FindUnknownReturnsNone::RunTest(const FString& Parameters)
{
	const FEcoFactRegistry Registry;

	TestEqual(TEXT("Find on an empty registry returns INDEX_NONE"), Registry.Find(TAG_Test_AtWater.GetTag()), INDEX_NONE);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_GetTagRoundTrips, EcoPlannerTests::FTestBase, "EcoSim.Planner.Registry.GetTagRoundTrips", EcoPlannerTests::TestFlags)

bool FEcoFactRegistryTest_GetTagRoundTrips::RunTest(const FString& Parameters)
{
	FEcoFactRegistry Registry;

	const FEcoFactId Id = Registry.Register(TAG_Test_KnowsWater.GetTag());

	TestEqual(TEXT("GetTag returns the registered tag"), Registry.GetTag(Id), TAG_Test_KnowsWater.GetTag());
	TestFalse(TEXT("GetTag with an out-of-range id returns an invalid tag"), Registry.GetTag(99).IsValid());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_UntaggedFactsAreFoundByNoTag, EcoPlannerTests::FTestBase, "EcoSim.Planner.Registry.UntaggedFactsAreFoundByNoTag", EcoPlannerTests::TestFlags)

bool FEcoFactRegistryTest_UntaggedFactsAreFoundByNoTag::RunTest(const FString& Parameters)
{
	FEcoFactRegistry Registry;
	Registry.Register(TAG_Test_KnowsWater.GetTag());

	TestEqual(TEXT("An untagged fact gets the next id"), Registry.AddUntagged(), 1);
	TestEqual(TEXT("Each one is a fact of its own"), Registry.AddUntagged(), 2);
	TestEqual(TEXT("A tag registered after them gets the id after theirs"), Registry.Register(TAG_Test_AtWater.GetTag()), 3);
	TestFalse(TEXT("It has no tag"), Registry.GetTag(1).IsValid());
	TestEqual(TEXT("So the empty tag does not find it"), Registry.Find(FGameplayTag()), INDEX_NONE);
	TestEqual(TEXT("And the empty tag cannot be registered"), Registry.Register(FGameplayTag()), INDEX_NONE);
	TestEqual(TEXT("Which adds no fact"), Registry.Num(), 4);

	for (int32 Index = Registry.Num(); Index < FEcoFactRegistry::MaxFacts; ++Index)
	{
		Registry.AddUntagged();
	}

	TestEqual(TEXT("Past the limit it is refused, as a tag is"), Registry.AddUntagged(), INDEX_NONE);
	TestEqual(TEXT("And the registry stays at its limit"), Registry.Num(), FEcoFactRegistry::MaxFacts);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_RefusesMoreThanMaxFacts, EcoPlannerTests::FTestBase, "EcoSim.Planner.Registry.RefusesMoreThanMaxFacts", EcoPlannerTests::TestFlags)

bool FEcoFactRegistryTest_RefusesMoreThanMaxFacts::RunTest(const FString& Parameters)
{
	UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	FEcoFactRegistry Registry;

	for (int32 Index = 0; Index < FEcoFactRegistry::MaxFacts; ++Index)
	{
		const FName TagName(*FString::Printf(TEXT("Test.Fact.Bulk.%02d"), Index));
		const FGameplayTag Tag = Manager.AddNativeGameplayTag(TagName);
		TestTrue(TEXT("Registering within capacity succeeds"), Registry.Register(Tag) != INDEX_NONE);
	}

	const FGameplayTag Overflow = Manager.AddNativeGameplayTag(FName(TEXT("Test.Fact.Bulk.Overflow")));

	TestEqual(TEXT("Registering past capacity returns INDEX_NONE"), Registry.Register(Overflow), INDEX_NONE);
	TestEqual(TEXT("Num stays at MaxFacts"), Registry.Num(), FEcoFactRegistry::MaxFacts);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_ExclusiveGroupMakesOthersFalse, EcoPlannerTests::FTestBase, "EcoSim.Planner.Registry.ExclusiveGroupMakesOthersFalse", EcoPlannerTests::TestFlags)

bool FEcoFactRegistryTest_ExclusiveGroupMakesOthersFalse::RunTest(const FString& Parameters)
{
	FEcoFactRegistry Registry;
	const FEcoFactId AtBurrow = Registry.Register(TAG_Test_AtBurrow.GetTag());
	const FEcoFactId AtWater = Registry.Register(TAG_Test_AtWater.GetTag());

	// AtFood is 32 places after AtWater, so a 32-bit mask would confuse them.
	while (Registry.Num() < AtWater + 32)
	{
		Registry.AddUntagged();
	}

	const FEcoFactId AtFood = Registry.Register(TAG_Test_AtFood.GetTag());
	const FEcoFactId KnowsWater = Registry.Register(TAG_Test_KnowsWater.GetTag());
	Registry.AddExclusiveGroup({ AtBurrow, AtWater, AtFood });

	TestEqual(TEXT("Arriving at the water leaves the burrow and the food"), Registry.GetExclusiveEffectsFalse({ AtWater }), TArray<FEcoFactId>{ AtBurrow, AtFood });
	TestTrue(TEXT("A fact outside every group makes nothing false"), Registry.GetExclusiveEffectsFalse({ KnowsWater }).IsEmpty());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_ExclusiveGroupsCombine, EcoPlannerTests::FTestBase, "EcoSim.Planner.Registry.ExclusiveGroupsCombine", EcoPlannerTests::TestFlags)

bool FEcoFactRegistryTest_ExclusiveGroupsCombine::RunTest(const FString& Parameters)
{
	FEcoFactRegistry Registry;
	const FEcoFactId Standing = Registry.Register(TAG_Test_Standing.GetTag());
	const FEcoFactId AtFood = Registry.Register(TAG_Test_AtFood.GetTag());
	const FEcoFactId Lying = Registry.Register(TAG_Test_Lying.GetTag());
	const FEcoFactId AtBurrow = Registry.Register(TAG_Test_AtBurrow.GetTag());
	Registry.AddExclusiveGroup({ AtFood, AtBurrow });
	Registry.AddExclusiveGroup({ Standing, Lying });

	TestEqual(TEXT("Effects in two groups make the other members of both false, never the effects themselves"),
		Registry.GetExclusiveEffectsFalse({ Lying, AtBurrow }), TArray<FEcoFactId>{ Standing, AtFood });
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_ExclusiveGroupIgnoresUnknownIds, EcoPlannerTests::FTestBase, "EcoSim.Planner.Registry.ExclusiveGroupIgnoresUnknownIds", EcoPlannerTests::TestFlags)

bool FEcoFactRegistryTest_ExclusiveGroupIgnoresUnknownIds::RunTest(const FString& Parameters)
{
	FEcoFactRegistry Registry;
	const FEcoFactId AtWater = Registry.Register(TAG_Test_AtWater.GetTag());
	const FEcoFactId AtFood = Registry.Register(TAG_Test_AtFood.GetTag());
	constexpr FEcoFactId NeverRegistered = 7;
	Registry.AddExclusiveGroup({ AtWater, INDEX_NONE, NeverRegistered, AtFood });

	TestEqual(TEXT("Ids that were never registered are left out of the group"), Registry.GetExclusiveEffectsFalse({ AtWater }), TArray<FEcoFactId>{ AtFood });
	TestTrue(TEXT("An unknown effect makes nothing false"), Registry.GetExclusiveEffectsFalse({ INDEX_NONE, NeverRegistered }).IsEmpty());
	return true;
}

#endif
