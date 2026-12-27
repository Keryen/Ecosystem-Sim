// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPriorityCurve.h"
#include "Math/UnrealMathUtility.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoPriorityCurve)

float FEcoPriorityCurve::Evaluate(const float Value) const
{
	// How far the value is into the input range, from 0 to 1. The curve makes it how far into the output range.
	const float Alpha = FMath::Clamp(FMath::GetRangePct(InputRange.Min, InputRange.Max, Value), 0.f, 1.f);
	return FMath::Lerp(OutputRange.Min, OutputRange.Max, FAlphaBlend::AlphaToBlendOption(Alpha, CurveType));
}
