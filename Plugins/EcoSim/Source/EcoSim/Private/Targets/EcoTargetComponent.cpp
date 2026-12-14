// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Targets/EcoTargetComponent.h"
#include "EcoSimLog.h"
#include "EcoSimSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayTagsManager.h"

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
	// Without a handle there is nothing to move: BeginPlay added no target (it warned for a missing or unknown kind; a
	// world without the EcoSim subsystem adds none, silently), has not run yet and will copy the location itself, or
	// EndPlay removed the target.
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

	// Designer data rather than a code error, so warnings without an ensure. A kind deleted from the project's tags still
	// loads with its old name, so a set Kind is also checked against the tags the project knows.
	if (!Kind.IsValid())
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: the target component on %s has no Kind, so it is not a target; pick a kind under Target."), *GetOwner()->GetActorNameOrLabel());
		return;
	}

	if (!UGameplayTagsManager::Get().RequestGameplayTag(Kind.GetTagName(), false).IsValid())
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: the target component on %s has the Kind %s, which is not in the project's gameplay tags, so it is not a target."), *GetOwner()->GetActorNameOrLabel(), *Kind.ToString());
		return;
	}

	if (UEcoSimSubsystem* const Simulation = GetWorld()->GetSubsystem<UEcoSimSubsystem>())
	{
		TargetHandle = Simulation->AddTarget({ .Kind = Kind, .Location = GetOwner()->GetActorLocation(), .Actor = GetOwner() });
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
