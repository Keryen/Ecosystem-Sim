// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/UnrealString.h"
#include "EcoPlanAction.h"
#include "EcoPlanTypes.h"
#include "EcoWorldState.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Helpers shared by all the planner tests. Test data does not go here: each test holds its own.
 * They are defined only here because unity builds merge the test files, where copies would collide.
 */
namespace EcoPlannerTests
{
	/** Runs in any application context, as a product test. */
	inline constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/**
	 * Base of every planner test, used through IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST.
	 * A warning that the test did not expect with AddExpectedMessage makes it fail.
	 * Every planner ensure also logs a warning, so a failed check is noticed even after its ensure has fired once.
	 */
	class FTestBase : public FAutomationTestBase
	{
	public:
		using FAutomationTestBase::FAutomationTestBase;

		virtual bool ElevateLogWarningsToErrors() override
		{
			return true;
		}

		/** Otherwise the project setting Suppress Log Warnings could hide warnings from the test. */
		virtual bool SuppressLogWarnings() override
		{
			return false;
		}

		/** Otherwise the project setting Suppress Log Errors could hide errors, elevated warnings included. */
		virtual bool SuppressLogErrors() override
		{
			return false;
		}
	};

	/** A state in which only these facts are true. */
	inline FEcoWorldState MakeState(const TArray<FEcoFactId>& TrueFacts)
	{
		FEcoWorldState State;
		for (const FEcoFactId Fact : TrueFacts)
		{
			State.Set(Fact, true);
		}

		return State;
	}

	/** The names of the plan's actions separated by commas, for test messages. */
	inline FString PlanNames(const FEcoPlanResult& Result, const TArray<FEcoPlanAction>& Actions)
	{
		TArray<FString> Names;
		for (const FEcoActionIndex Index : Result.ActionIndices)
		{
			Names.Add(Actions.IsValidIndex(Index) ? Actions[Index].DebugName.ToString() : TEXT("<invalid index>"));
		}

		return FString::Join(Names, TEXT(", "));
	}
}

#endif
