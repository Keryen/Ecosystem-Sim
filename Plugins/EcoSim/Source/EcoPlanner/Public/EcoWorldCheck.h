// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoPlanAction.h"

/**
 * A question to the running world, asked on demand for actions flagged bHasWorldCheck before the search uses them.
 * Lets the caller reject an action for reasons facts cannot express, such as no path to a target.
 */
class ECOPLANNER_API IEcoWorldCheck
{
public:
	virtual ~IEcoWorldCheck() = default;

	/**
	 * Whether Action can be used to reach a state where the NeededTrue facts are true and the NeededFalse facts false.
	 * Masks hold bit Id for fact Id. Called during the search, so it must be fast and must not change anything.
	 */
	virtual bool IsValid(FEcoActionIndex Action, uint64 NeededTrue, uint64 NeededFalse) const = 0;
};
