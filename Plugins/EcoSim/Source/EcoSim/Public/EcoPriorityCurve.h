// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "AlphaBlend.h"
#include "Math/Interval.h"
#include "EcoPriorityCurve.generated.h"

/**
 * Turns a value into a priority along a curve, from Input Range to Output Range.
 * Actions use it to let designers set how a value ranks their targets (FEcoAction::GetTargetPriority).
 */
USTRUCT()
struct ECOSIM_API FEcoPriorityCurve
{
	GENERATED_BODY()

	/** Returns the priority at Value. Below or above Input Range, it is the priority at the nearest end. */
	float Evaluate(const float Value) const;

	/** How the priority goes from Output Range's Min to its Max as the value crosses Input Range. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Priority Curve", meta = (InvalidEnumValues = "Custom"))
	EAlphaBlendOption CurveType = EAlphaBlendOption::Linear;

	/** The values between which the priority changes. Outside them, it stays at the nearest end of Output Range. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Priority Curve")
	FFloatInterval InputRange = FFloatInterval(0.f, 1.f);

	/**
	 * The priority at each end of Input Range: Min at its Min, and Max at its Max.
	 * 0 or more. Min can be above Max, for a priority that falls as the value grows.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Priority Curve", meta = (ClampMin = "0", AllowInvertedInterval))
	FFloatInterval OutputRange = FFloatInterval(0.f, 1.f);
};
