// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Logging/LogMacros.h"

/**
 * EcoSim's log: a warning each time creature data or code misbehaves (an action that leaves its need unrelieved,
 * an empty action entry), also where an ensure reports only the first time.
 */
ECOSIM_API DECLARE_LOG_CATEGORY_EXTERN(LogEcoSim, Log, All);
