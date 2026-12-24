// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanCheck.h"

#include "EcoPlanTypes.h"

void EcoPlanner::ApplyEffects(FEcoWorldState& Facts, const FEcoPlanAction& Action)
{
	for (const FEcoFactId Fact : Action.EffectsFalse)
	{
		Facts.Set(Fact, false);
	}

	for (const FEcoFactId Fact : Action.EffectsTrue)
	{
		Facts.Set(Fact, true);
	}
}

TOptional<FEcoUnmetFact> EcoPlanner::FindUnmetFact(const FEcoWorldState& Current, const FEcoPlanGoal& Goal, TConstArrayView<FEcoPlanAction> Actions, TConstArrayView<FEcoActionIndex> StepsLeft, const EEcoFirstStep FirstStep, const FEcoWorldState& NotChecked)
{
	const auto IsMet = [&NotChecked](const FEcoWorldState& Facts, const FEcoFactId Fact, const bool bNeededValue)
	{
		return Facts.Get(Fact) == bNeededValue || NotChecked.Get(Fact);
	};

	FEcoWorldState Facts = Current;
	for (int32 Step = 0; Step < StepsLeft.Num(); ++Step)
	{
		const FEcoActionIndex Index = StepsLeft[Step];
		const FEcoPlanAction& Action = Actions[Index];
		const bool bHasStarted = Step == 0 && FirstStep == EEcoFirstStep::Started;
		if (!bHasStarted)
		{
			for (const FEcoFactId Fact : Action.PreconditionsTrue)
			{
				if (!IsMet(Facts, Fact, true))
				{
					return FEcoUnmetFact{ .Action = Index, .Fact = Fact, .bNeededValue = true };
				}
			}

			for (const FEcoFactId Fact : Action.PreconditionsFalse)
			{
				if (!IsMet(Facts, Fact, false))
				{
					return FEcoUnmetFact{ .Action = Index, .Fact = Fact, .bNeededValue = false };
				}
			}
		}

		ApplyEffects(Facts, Action);
	}

	for (const FEcoFactId Fact : Goal.RequiredTrue)
	{
		if (!IsMet(Facts, Fact, true))
		{
			return FEcoUnmetFact{ .Action = INDEX_NONE, .Fact = Fact, .bNeededValue = true };
		}
	}

	return {};
}
