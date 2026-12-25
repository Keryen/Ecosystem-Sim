// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Misc/Optional.h"

/**
 * One agent's need: a deficit from 0 (satisfied) to 1 (desperate) that changes at a constant rate.
 * Stores the value at its last change and computes the value when read, so it needs no tick.
 * Times are simulation time in seconds (UEcoSimSubsystem::GetTimeSeconds) and must not go back before the last change.
 */
struct ECOSIM_API FEcoNeedState
{
	/** A need with InValue (clamped to 0-1) at Now, changing by InRate per second. */
	FEcoNeedState(const float InValue, const float InRate, const double Now);

	/** The deficit at Now: the stored value moved by the rate since the last change, clamped to 0-1. */
	float GetValue(const double Now) const;

	/**
	 * Lowers the deficit by Amount at Now (a negative Amount raises it);
	 * the result stays in 0-1 and the rate is unchanged.
	 */
	void Reduce(const float Amount, const double Now);

	/** Deficit change per second; negative while the need recovers. */
	float GetRate() const { return Rate; }

	/** Changes the rate from Now on; the value at Now is unchanged. */
	void SetRate(const float NewRate, const double Now);

	/**
	 * Seconds from Now until the deficit reaches Threshold at the current rate; 0 if it is there now.
	 * Unset if the rate never takes it there: no rate, moving away, or a threshold outside 0-1.
	 */
	TOptional<double> GetSecondsUntil(const float Threshold, const double Now) const;

private:
	/** Deficit at LastChangeTime, in 0-1. */
	float Value = 0.f;

	/** Deficit change per second; negative while the need recovers. */
	float Rate = 0.f;

	/** Simulation time of the last change to Value or Rate. */
	double LastChangeTime = 0.0;
};
