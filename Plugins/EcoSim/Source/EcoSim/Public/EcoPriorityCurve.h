// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "AlphaBlend.h"
#include "Math/Interval.h"
#include "EcoPriorityCurve.generated.h"

/**
 * Turns a value into a priority: Input Range maps onto Output Range along a curve.
 * An action gives one to designers for each value it ranks targets by (FEcoAction::GetTargetPriority).
 */
USTRUCT()
struct ECOSIM_API FEcoPriorityCurve
{
	GENERATED_BODY()

	/**
	 * The priority at Value: Output Range's Min at Input Range's Min or below,
	 * and its Max at Input Range's Max or above.
	 */
	float Evaluate(const float Value) const;

	/** How the priority goes from Output Range's Min to its Max as the value crosses Input Range. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Priority Curve", meta = (InvalidEnumValues = "Custom"))
	EAlphaBlendOption CurveType = EAlphaBlendOption::Linear;

	/** The values between which the priority changes. Outside them it stays at the nearer end of Output Range. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Priority Curve")
	FFloatInterval InputRange = FFloatInterval(0.f, 1.f);

	/**
	 * The priority at each end of Input Range: Min goes with its Min, and Max with its Max. 0 or more.
	 * Min can be above Max, for a priority that falls as the value grows.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Priority Curve", meta = (ClampMin = "0", AllowInvertedInterval))
	FFloatInterval OutputRange = FFloatInterval(0.f, 1.f);
};
