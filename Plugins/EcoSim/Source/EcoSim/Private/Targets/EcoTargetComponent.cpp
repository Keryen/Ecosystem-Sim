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

void UEcoTargetComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!Kind.IsValid())
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: the target component on %s has no Kind, so it is not a target; pick a kind under Target."), *GetNameSafe(GetOwner()));
		return;
	}

	if (UEcoSimSubsystem* const Simulation = GetWorld()->GetSubsystem<UEcoSimSubsystem>())
	{
		TargetHandle = Simulation->AddTarget({ .Kind = Kind, .Location = GetOwner()->GetActorLocation(), .Value = Value, .Actor = GetOwner() });
	}
}

void UEcoTargetComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// As for the agent component: a late EndPlay, after the world was cleaned up without ending play, finds no subsystem.
	UWorld* const World = GetWorld();
	if (UEcoSimSubsystem* const Simulation = World ? World->GetSubsystem<UEcoSimSubsystem>() : nullptr)
	{
		Simulation->RemoveTarget(TargetHandle);
	}

	TargetHandle = FEcoTargetHandle();

	Super::EndPlay(EndPlayReason);
}
