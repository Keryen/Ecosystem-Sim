// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoFactRegistry.h"
#include "GameplayTagsManager.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_KnowsWater, "Test.Fact.KnowsWater");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_AtWater, "Test.Fact.AtWater");

	constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_AssignsSequentialIds, "EcoSim.Planner.Registry.AssignsSequentialIds", TestFlags)

bool FEcoFactRegistryTest_AssignsSequentialIds::RunTest(const FString& Parameters)
{
	FEcoFactRegistry Registry;

	TestEqual(TEXT("First registered fact gets id 0"), Registry.Register(TAG_Test_KnowsWater.GetTag()), 0);
	TestEqual(TEXT("Second registered fact gets id 1"), Registry.Register(TAG_Test_AtWater.GetTag()), 1);
	TestEqual(TEXT("Num counts both facts"), Registry.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_RegisterIsIdempotent, "EcoSim.Planner.Registry.RegisterIsIdempotent", TestFlags)

bool FEcoFactRegistryTest_RegisterIsIdempotent::RunTest(const FString& Parameters)
{
	FEcoFactRegistry Registry;

	const FEcoFactId First = Registry.Register(TAG_Test_KnowsWater.GetTag());
	const FEcoFactId Second = Registry.Register(TAG_Test_KnowsWater.GetTag());

	TestEqual(TEXT("Registering the same tag twice returns the same id"), Second, First);
	TestEqual(TEXT("Num does not grow on a repeated registration"), Registry.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_FindUnknownReturnsNone, "EcoSim.Planner.Registry.FindUnknownReturnsNone", TestFlags)

bool FEcoFactRegistryTest_FindUnknownReturnsNone::RunTest(const FString& Parameters)
{
	const FEcoFactRegistry Registry;

	TestEqual(TEXT("Find on an empty registry returns INDEX_NONE"), Registry.Find(TAG_Test_AtWater.GetTag()), INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_GetTagRoundTrips, "EcoSim.Planner.Registry.GetTagRoundTrips", TestFlags)

bool FEcoFactRegistryTest_GetTagRoundTrips::RunTest(const FString& Parameters)
{
	FEcoFactRegistry Registry;

	const FEcoFactId Id = Registry.Register(TAG_Test_KnowsWater.GetTag());

	TestEqual(TEXT("GetTag returns the registered tag"), Registry.GetTag(Id), TAG_Test_KnowsWater.GetTag());
	TestFalse(TEXT("GetTag with an out-of-range id returns an invalid tag"), Registry.GetTag(99).IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEcoFactRegistryTest_RefusesMoreThanMaxFacts, "EcoSim.Planner.Registry.RefusesMoreThanMaxFacts", TestFlags)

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

#endif
