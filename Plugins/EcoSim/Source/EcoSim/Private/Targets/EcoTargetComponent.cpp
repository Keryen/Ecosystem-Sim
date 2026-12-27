// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Targets/EcoTargetComponent.h"
#include "EcoSimLog.h"
#include "EcoSimSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoTargetComponent)

UEcoTargetComponent::UEcoTargetComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

const FEcoTargetHandle& UEcoTargetComponent::GetTargetHandle() const
{
	return TargetHandle;
}

void UEcoTargetComponent::UpdateLocation()
{
	// There is no target to move: the actor has no Kind, the world has no EcoSim subsystem,
	// EndPlay removed the target, or BeginPlay has not run yet and will read the location itself.
	if (!TargetHandle.IsSet())
	{
		return;
	}

	if (UEcoSimSubsystem* const Simulation = GetWorld()->GetSubsystem<UEcoSimSubsystem>())
	{
		Simulation->SetTargetLocation(TargetHandle, GetOwner()->GetActorLocation());
	}
}

void UEcoTargetComponent::BeginPlay()
{
	Super::BeginPlay();

	// A mistake in designer data, not in code, so it warns without an ensure.
	if (!Kind.IsValid())
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: the target component on %s has no Kind, so it is not a target; pick a kind under Target."), *GetOwner()->GetActorNameOrLabel());
		return;
	}

	if (UEcoSimSubsystem* const Simulation = GetWorld()->GetSubsystem<UEcoSimSubsystem>())
	{
		TargetHandle = Simulation->AddTarget({ .Kind = Kind, .Location = GetOwner()->GetActorLocation(), .Actor = GetOwner() });
	}
}

void UEcoTargetComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The subsystem can be missing if the component is destroyed after a world that never began play was cleaned up.
	UWorld* const World = GetWorld();
	if (UEcoSimSubsystem* const Simulation = World ? World->GetSubsystem<UEcoSimSubsystem>() : nullptr)
	{
		Simulation->RemoveTarget(TargetHandle);
	}

	TargetHandle = FEcoTargetHandle();

	Super::EndPlay(EndPlayReason);
}
