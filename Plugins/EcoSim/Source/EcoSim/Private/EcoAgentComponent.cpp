// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentComponent.h"
#include "EcoSimSubsystem.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoAgentComponent)

UEcoAgentComponent::UEcoAgentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

const FEcoAgentHandle& UEcoAgentComponent::GetAgentHandle() const
{
	return AgentHandle;
}

void UEcoAgentComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UEcoSimSubsystem* const Simulation = GetWorld()->GetSubsystem<UEcoSimSubsystem>())
	{
		AgentHandle = Simulation->AddAgent({ Needs, Goals, GoalSelection, Actions, ExclusiveFactGroups, StartingFacts });
	}
}

void UEcoAgentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The subsystem may already be gone when the world is torn down.
	if (UEcoSimSubsystem* const Simulation = GetWorld()->GetSubsystem<UEcoSimSubsystem>())
	{
		Simulation->RemoveAgent(AgentHandle);
	}

	AgentHandle = FEcoAgentHandle();

	Super::EndPlay(EndPlayReason);
}
