// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoSimSubsystem.h"
#include "EcoGoalSelection.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoSimSubsystem)

FEcoAgentHandle UEcoSimSubsystem::AddAgent(const FEcoAgentDefinitions& Definitions)
{
	const double Now = GetTimeSeconds();
	const FEcoAgentHandle Handle = Agents.Add(Definitions, Now);
	FEcoAgentState* const State = Agents.Find(Handle);
	State->NextEvaluationTime = Now + EcoGoals::GetFirstEvaluationDelay(Handle.Index, Definitions.GoalSelection.EvaluationSeconds);
	return Handle;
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

void UEcoSimSubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	const double Now = GetTimeSeconds();
	Agents.ForEach([Now](FEcoAgentState& State) { EcoGoals::UpdateIfDue(State, Now); });
}

TStatId UEcoSimSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEcoSimSubsystem, STATGROUP_Tickables);
}

bool UEcoSimSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}
