// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Logging/LogMacros.h"

/** Log of the planner. Invalid requests are logged as warnings every time, while their ensure only fires once. */
ECOPLANNER_API DECLARE_LOG_CATEGORY_EXTERN(LogEcoPlanner, Log, All);
