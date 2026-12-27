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
		// Both are looked for only here, as finding a component is too slow to do at every use.
		const AActor* const Owner = GetOwner();
		AgentHandle = Simulation->AddAgent({ Needs, Goals, GoalSelection, Actions, ExclusiveFactGroups, StartingFacts, SenseRange, FailureMemorySeconds }, Owner->FindComponentByInterface<IEcoLocomotion>(), UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner), Owner);
	}
}

void UEcoAgentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// When a world ends, its actors end play before its subsystems go, so the subsystem is normally here.
	// It can be missing only if the component is destroyed after a world
	// that never fully began play was cleaned up. The agent's action then gets no End.
	UWorld* const World = GetWorld();
	if (UEcoSimSubsystem* const Simulation = World ? World->GetSubsystem<UEcoSimSubsystem>() : nullptr)
	{
		Simulation->RemoveAgent(AgentHandle);
	}

	AgentHandle = FEcoAgentHandle();

	Super::EndPlay(EndPlayReason);
}
