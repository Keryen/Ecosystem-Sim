// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAgentComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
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
		// Both looked for only here, as finding a component is too slow for every use of it.
		const AActor* const Owner = GetOwner();
		AgentHandle = Simulation->AddAgent({ Needs, Goals, GoalSelection, Actions, ExclusiveFactGroups, StartingFacts, SenseRange, FailureMemorySeconds }, Owner->FindComponentByInterface<IEcoLocomotion>(), UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner), Owner);
	}
}

void UEcoAgentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The world ends play for every actor before it deinitializes its subsystems, so the subsystem is normally here.
	// Only a late EndPlay, from the component's own destruction after the world was cleaned up without ending play
	// (a world that never fully began play), finds no world or no subsystem; the agent's action then gets no End.
	UWorld* const World = GetWorld();
	if (UEcoSimSubsystem* const Simulation = World ? World->GetSubsystem<UEcoSimSubsystem>() : nullptr)
	{
		Simulation->RemoveAgent(AgentHandle);
	}

	AgentHandle = FEcoAgentHandle();

	Super::EndPlay(EndPlayReason);
}
