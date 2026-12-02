// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Generic helpers shared by all EcoSim tests; never test data, which lives inside each test.
 * Defined once here because unity builds merge test files, where per-file copies collide.
 */
namespace EcoSimTests
{
	/** Any application context, product filter. */
	inline constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

#endif
