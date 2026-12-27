// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Misc/Optional.h"

/**
 * One agent's need: a value from 0 (satisfied) to 1 (desperate) that changes at a constant rate.
 * It keeps the value at its last change and works out the current one when asked, so it needs no tick.
 * Times are simulation time in seconds, and must not be earlier than the last change.
 */
struct ECOSIM_API FEcoNeedState
{
	/** A need with InValue at Now, clamped to 0-1, that changes by InRate per second. */
	FEcoNeedState(const float InValue, const float InRate, const double Now);

	/** Returns the value at Now, from 0 to 1. */
	float GetValue(const double Now) const;

	/** Lowers the value by Amount at Now, within 0-1. A negative Amount raises it. The rate does not change. */
	void Reduce(const float Amount, const double Now);

	/** Returns how much the value changes per second; negative while the need goes down. */
	float GetRate() const { return Rate; }

	/** Changes the rate from Now on. The value at Now stays the same. */
	void SetRate(const float NewRate, const double Now);

	/**
	 * Returns the seconds from Now until the value reaches Threshold at the current rate; 0 if it is there now.
	 * Unset if it never gets there: the rate is 0 or goes the other way, or Threshold is outside 0-1.
	 */
	TOptional<double> GetSecondsUntil(const float Threshold, const double Now) const;

private:
	/** The value at LastChangeTime, from 0 to 1. */
	float Value = 0.f;

	/** How much the value changes per second; negative while the need goes down. */
	float Rate = 0.f;

	/** Simulation time when Value or Rate last changed. */
	double LastChangeTime = 0.0;
};
