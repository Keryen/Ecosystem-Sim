// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoNeedState.h"
#include "Math/UnrealMathUtility.h"

FEcoNeedState::FEcoNeedState(const float InValue, const float InRate, const double Now)
	: Value(FMath::Clamp(InValue, 0.f, 1.f))
	, Rate(InRate)
	, LastChangeTime(Now)
{
}

float FEcoNeedState::GetValue(const double Now) const
{
	const double Elapsed = Now - LastChangeTime;
	return static_cast<float>(FMath::Clamp(Value + Rate * Elapsed, 0.0, 1.0));
}

void FEcoNeedState::Reduce(const float Amount, const double Now)
{
	Value = FMath::Clamp(GetValue(Now) - Amount, 0.f, 1.f);
	LastChangeTime = Now;
}

void FEcoNeedState::SetRate(const float NewRate, const double Now)
{
	Value = GetValue(Now);
	LastChangeTime = Now;
	Rate = NewRate;
}

TOptional<double> FEcoNeedState::GetSecondsUntil(const float Threshold, const double Now) const
{
	const float Gap = Threshold - GetValue(Now);
	if (Gap == 0.f)
	{
		return 0.0;
	}

	const bool bMovesTowardThreshold = Gap * Rate > 0.f;
	const bool bThresholdInRange = Threshold >= 0.f && Threshold <= 1.f;
	if (!bMovesTowardThreshold || !bThresholdInRange)
	{
		return {};
	}

	return static_cast<double>(Gap) / Rate;
}
