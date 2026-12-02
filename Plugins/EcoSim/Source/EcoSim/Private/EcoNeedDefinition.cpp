// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoNeedDefinition.h"
#include "Curves/RichCurve.h"
#include "Math/UnrealMathUtility.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoNeedDefinition)

FEcoNeedDefinition::FEcoNeedDefinition()
{
	FRichCurve* const Curve = UrgencyCurve.GetRichCurve();
	Curve->AddKey(0.f, 0.f);
	Curve->AddKey(1.f, 1.f);
}

float FEcoNeedDefinition::GetRatePerSecond() const
{
	constexpr float SecondsPerHour = 3600.f;
	return 1.f / (FMath::Max(HoursToDesperate, MinHoursToDesperate) * SecondsPerHour);
}

float FEcoNeedDefinition::GetUrgency(const float Value) const
{
	const float Urgency = UrgencyCurve.GetRichCurveConst()->Eval(Value);
	return FMath::Clamp(Urgency, 0.f, 1.f);
}

FEcoNeedState FEcoNeedDefinition::MakeState(const double Now) const
{
	return FEcoNeedState(StartingValue, GetRatePerSecond(), Now);
}
