// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoSimSubsystem.h"
#include "EcoNeedDefinition.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoSimSubsystem)

FEcoAgentHandle UEcoSimSubsystem::AddAgent(const TConstArrayView<FEcoNeedDefinition> NeedDefinitions)
{
	return Agents.Add(NeedDefinitions, GetTimeSeconds());
}

bool UEcoSimSubsystem::RemoveAgent(const FEcoAgentHandle& Handle)
{
	return Agents.Remove(Handle);
}

FEcoAgentState* UEcoSimSubsystem::FindAgent(const FEcoAgentHandle& Handle)
{
	return Agents.Find(Handle);
}

const FEcoAgentState* UEcoSimSubsystem::FindAgent(const FEcoAgentHandle& Handle) const
{
	return Agents.Find(Handle);
}

double UEcoSimSubsystem::GetTimeSeconds() const
{
	return GetWorld()->GetTimeSeconds();
}

bool UEcoSimSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}
