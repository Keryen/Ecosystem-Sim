// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Logging/LogMacros.h"

/**
 * The planner's log: a warning each time a request is malformed (a negative budget,
 * an action that costs 0 or less), also where an ensure reports only the first time.
 */
ECOPLANNER_API DECLARE_LOG_CATEGORY_EXTERN(LogEcoPlanner, Log, All);
