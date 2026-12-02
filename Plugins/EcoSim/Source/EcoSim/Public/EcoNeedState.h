// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Misc/Optional.h"

/**
 * One creature's need: a deficit from 0 (satisfied) to 1 (desperate) that changes at a constant rate.
 * Stores the value at its last change and computes the value when read, so it needs no tick.
 * Times are game time in seconds and must not go back before the last change.
 */
struct ECOSIM_API FEcoNeedState
{
	/** A need with Value (clamped to 0-1) at Now, changing by Rate per second. */
	FEcoNeedState(float Value, float Rate, double Now);

	/** The deficit at Now: the stored value moved by the rate since the last change, clamped to 0-1. */
	float GetValue(double Now) const;

	/** Lowers the deficit by Amount at Now, never below 0; the rate is unchanged. */
	void Reduce(float Amount, double Now);

	/** Changes the rate from Now on; the value at Now is unchanged. */
	void SetRate(float NewRate, double Now);

	/**
	 * Seconds from Now until the deficit reaches Threshold at the current rate; 0 if it is there now.
	 * Unset if the rate never takes it there: no rate, moving away, or a threshold outside 0-1.
	 */
	TOptional<double> GetSecondsUntil(float Threshold, double Now) const;

private:
	/** Deficit at LastChangeTime, in 0-1. */
	float Value = 0.f;

	/** Deficit change per second; negative while the need recovers. */
	float Rate = 0.f;

	/** Game time of the last change to Value or Rate. */
	double LastChangeTime = 0.0;
};
