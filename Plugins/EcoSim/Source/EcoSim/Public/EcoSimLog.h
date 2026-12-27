// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Logging/LogMacros.h"

/** Log of EcoSim. Wrong agent data or code is logged as a warning every time, while its ensure only fires once. */
ECOSIM_API DECLARE_LOG_CATEGORY_EXTERN(LogEcoSim, Log, All);
