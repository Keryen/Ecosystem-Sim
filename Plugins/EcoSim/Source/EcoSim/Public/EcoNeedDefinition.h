// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Curves/CurveFloat.h"
#include "EcoNeedState.h"
#include "GameplayTagContainer.h"
#include "EcoNeedDefinition.generated.h"

/** A need as designers define it: its name, how fast it grows and how urgent each value feels. */
USTRUCT()
struct ECOSIM_API FEcoNeedDefinition
{
	GENERATED_BODY()

	/** The shortest SecondsToDesperate that the code accepts. The same as its ClampMin in the editor. */
	static constexpr float MinSecondsToDesperate = 1.f;

	/** Starts with a straight urgency curve, from (0, 0) to (1, 1). */
	FEcoNeedDefinition();

	/** Returns how much the need grows per second of simulation time. */
	float GetRatePerSecond() const;

	/** Returns the urgency at Value, read from UrgencyCurve and clamped to 0-1. */
	float GetUrgency(const float Value) const;

	/** Returns one agent's state for this need, at StartingValue from Now. */
	FEcoNeedState MakeState(const double Now) const;

	/** Name of the need, under Need. Goals, actions and the debugger refer to the need by this tag. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Need", meta = (Categories = "Need"))
	FGameplayTag Tag;

	/**
	 * How long this need takes to go from satisfied to desperate if nothing satisfies it,
	 * in seconds of simulation time. At least 1. Lower values make it grow faster.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Need", meta = (ClampMin = "1", Units = "Seconds"))
	float SecondsToDesperate = 180.f;

	/** Value of this need when the agent starts playing, from 0 (satisfied) to 1 (desperate). */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Need", meta = (ClampMin = "0", ClampMax = "1"))
	float StartingValue = 0.f;

	/**
	 * How urgent the need feels at each value. The horizontal axis is the need, from 0 (satisfied) to 1 (desperate).
	 * The vertical axis is the urgency, from 0 (can wait) to 1 (most urgent), and is clamped to that range.
	 * The default straight line makes the urgency equal to the need.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Need")
	FRuntimeFloatCurve UrgencyCurve;

	/**
	 * Fact that is true while this need is satisfied, under Fact. It turns false
	 * when the need reaches Satisfied Threshold, and only an action that lists it as an effect makes it true again.
	 * A goal that requires this fact makes the agent come back to the need. Leave it empty if no goal needs it.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Need", meta = (Categories = "Fact"))
	FGameplayTag SatisfiedFact;

	/**
	 * Value of this need at which Satisfied Fact turns false, from 0.01 to 1, where 0 is satisfied and 1 is desperate.
	 * It cannot be 0, so the fact never turns false right after the need is satisfied.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Need", meta = (ClampMin = "0.01", ClampMax = "1"))
	float SatisfiedThreshold = 0.5f;
};
