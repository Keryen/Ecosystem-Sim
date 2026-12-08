// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Curves/CurveFloat.h"
#include "EcoNeedState.h"
#include "GameplayTagContainer.h"
#include "EcoNeedDefinition.generated.h"

/** A need as designers define it in a species: its name, how fast it grows, and how urgent each value feels. */
USTRUCT()
struct ECOSIM_API FEcoNeedDefinition
{
	GENERATED_BODY()

	/** Shortest time to desperate the code accepts, in seconds; matches the editor's ClampMin on SecondsToDesperate. */
	static constexpr float MinSecondsToDesperate = 1.f;

	/** Starts with a straight urgency line from (0, 0) to (1, 1). */
	FEcoNeedDefinition();

	/** Deficit added per second of simulation time. */
	float GetRatePerSecond() const;

	/** Urgency at Value (0 satisfied, 1 desperate), read from UrgencyCurve and clamped to 0-1. */
	float GetUrgency(const float Value) const;

	/** One creature's state for this need, at StartingValue from Now. */
	FEcoNeedState MakeState(const double Now) const;

	/** Name of the need, under Need (for example Need.Thirst). Goals, actions and the debugger refer to the need by this tag. */
	UPROPERTY(EditAnywhere, Category = "Need", meta = (Categories = "Need"))
	FGameplayTag Tag;

	/** Seconds of simulation time for this need to go from satisfied to desperate when nothing satisfies it. Smaller values make it grow faster. */
	UPROPERTY(EditAnywhere, Category = "Need", meta = (ClampMin = "1", Units = "Seconds"))
	float SecondsToDesperate = 180.f;

	/** Value of this need when a creature is spawned: 0 is satisfied, 1 is desperate. */
	UPROPERTY(EditAnywhere, Category = "Need", meta = (ClampMin = "0", ClampMax = "1"))
	float StartingValue = 0.f;

	/**
	 * How urgent the need feels at each value. Horizontal axis: the need, from 0 (satisfied) to 1 (desperate).
	 * Vertical axis: urgency, from 0 (can wait) to 1 (most urgent). The default straight line makes urgency equal
	 * to the need. Urgency outside 0-1 is clamped.
	 */
	UPROPERTY(EditAnywhere, Category = "Need")
	FRuntimeFloatCurve UrgencyCurve;

	/**
	 * Fact that is true while this need is satisfied, under Fact (for example Fact.Hydrated). It turns false when the
	 * need reaches Satisfied Threshold, and only an action that lists it as an effect makes it true again. A goal that
	 * requires this fact is how a creature comes back to the need. Leave empty if no goal needs it.
	 */
	UPROPERTY(EditAnywhere, Category = "Need", meta = (Categories = "Fact"))
	FGameplayTag SatisfiedFact;

	/**
	 * Value of this need at which Satisfied Fact turns false: 0 is satisfied, 1 is desperate. The smallest value is
	 * 0.01, so the fact never turns false right after the need is satisfied.
	 */
	UPROPERTY(EditAnywhere, Category = "Need", meta = (ClampMin = "0.01", ClampMax = "1"))
	float SatisfiedThreshold = 0.5f;
};
