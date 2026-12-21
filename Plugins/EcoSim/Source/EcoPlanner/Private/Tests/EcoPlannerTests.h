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
 * Generic helpers shared by all planner tests; never test data, which lives inside each test.
 * Defined once here because unity builds merge test files, where per-file copies collide.
 */
namespace EcoPlannerTests
{
	/** Any application context, product filter. */
	inline constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/**
	 * Every planner test derives from this, through IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST:
	 * a warning the test did not expect (AddExpectedMessage) fails it, so a warning that fires when it shouldn't,
	 * or too often, is caught. Every planner ensure comes with a warning each time its check fails,
	 * so a test still sees the failure after the ensure has reported once.
	 */
	class FTestBase : public FAutomationTestBase
	{
	public:
		using FAutomationTestBase::FAutomationTestBase;

		virtual bool ElevateLogWarningsToErrors() override
		{
			return true;
		}

		/** A project setting (Suppress Log Warnings in the automation settings) would otherwise drop every warning. */
		virtual bool SuppressLogWarnings() override
		{
			return false;
		}

		/**
		 * A project setting (Suppress Log Errors) would otherwise drop every error,
		 * the warnings elevated above included (AutomationTest.cpp, GetAutomationLogLevel).
		 */
		virtual bool SuppressLogErrors() override
		{
			return false;
		}
	};

	/** A state where exactly these facts are true. */
	inline FEcoWorldState MakeState(const TArray<FEcoFactId>& TrueFacts)
	{
		FEcoWorldState State;
		for (const FEcoFactId Fact : TrueFacts)
		{
			State.Set(Fact, true);
		}

		return State;
	}

	/** The plan as "GoToWater, Drink", for readable test messages. */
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
