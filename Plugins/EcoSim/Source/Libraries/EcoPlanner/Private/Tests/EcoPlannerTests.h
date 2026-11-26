// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Shared by all planner tests; defined once because unity builds merge test files, where per-file copies collide. */
namespace EcoPlannerTests
{
	/** Any application context, product filter. */
	inline constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

#endif
