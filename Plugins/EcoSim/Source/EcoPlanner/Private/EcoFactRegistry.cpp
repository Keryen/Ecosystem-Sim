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

	const FEcoFactId NewId = Tags.Add(Tag);
	IdsByTag.Add(Tag, NewId);
	return NewId;
}

FEcoFactId FEcoFactRegistry::Find(const FGameplayTag& Tag) const
{
	const FEcoFactId* const FoundId = IdsByTag.Find(Tag);
	return FoundId ? *FoundId : INDEX_NONE;
}

FGameplayTag FEcoFactRegistry::GetTag(const FEcoFactId Id) const
{
	return Tags.IsValidIndex(Id) ? Tags[Id] : FGameplayTag();
}

int32 FEcoFactRegistry::Num() const
{
	return Tags.Num();
}
