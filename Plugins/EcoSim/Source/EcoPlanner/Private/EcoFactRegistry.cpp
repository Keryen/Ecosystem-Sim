// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoFactRegistry.h"

FEcoFactId FEcoFactRegistry::Register(const FGameplayTag& Tag)
{
	if (!Tag.IsValid())
	{
		return INDEX_NONE;
	}

	const FEcoFactId ExistingId = Find(Tag);
	if (ExistingId != INDEX_NONE)
	{
		return ExistingId;
	}

	const bool bIsFull = Tags.Num() >= MaxFacts;
	if (bIsFull)
	{
		return INDEX_NONE;
	}

	return Tags.Add(Tag);
}

FEcoFactId FEcoFactRegistry::AddUntagged()
{
	const bool bIsFull = Tags.Num() >= MaxFacts;
	return bIsFull ? INDEX_NONE : Tags.Add(FGameplayTag());
}

FEcoFactId FEcoFactRegistry::Find(const FGameplayTag& Tag) const
{
	// The empty tag would match the first untagged fact.
	return Tag.IsValid() ? Tags.Find(Tag) : INDEX_NONE;
}

FGameplayTag FEcoFactRegistry::GetTag(const FEcoFactId Id) const
{
	return Tags.IsValidIndex(Id) ? Tags[Id] : FGameplayTag();
}

int32 FEcoFactRegistry::Num() const
{
	return Tags.Num();
}

void FEcoFactRegistry::AddExclusiveGroup(const TConstArrayView<FEcoFactId> Members)
{
	uint64 Group = 0;
	for (const FEcoFactId Member : Members)
	{
		if (Tags.IsValidIndex(Member))
		{
			Group |= static_cast<uint64>(1) << Member;
		}
	}

	ExclusiveGroups.Add(Group);
}

TArray<FEcoFactId> FEcoFactRegistry::GetExclusiveEffectsFalse(const TConstArrayView<FEcoFactId> EffectsTrue) const
{
	uint64 TrueBits = 0;
	for (const FEcoFactId Effect : EffectsTrue)
	{
		if (Tags.IsValidIndex(Effect))
		{
			TrueBits |= static_cast<uint64>(1) << Effect;
		}
	}

	uint64 FalseBits = 0;
	for (const uint64 Group : ExclusiveGroups)
	{
		if ((Group & TrueBits) != 0)
		{
			FalseBits |= Group;
		}
	}

	FalseBits &= ~TrueBits;

	TArray<FEcoFactId> EffectsFalse;
	for (FEcoFactId Id = 0; Id < Tags.Num(); ++Id)
	{
		if ((FalseBits & (static_cast<uint64>(1) << Id)) != 0)
		{
			EffectsFalse.Add(Id);
		}
	}

	return EffectsFalse;
}
